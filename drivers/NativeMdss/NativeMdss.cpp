// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// NativeMdss: the Lumia 950 (MSM8992) display driver, bring-up rung 1.
//
// After the firmware's ExitBootServices nothing owns the panel on this phone.
// The firmware did own it: it drew the Lumia logo and the UniXNU menu through
// the same MDSS block this driver maps. So the first thing worth knowing is not
// "can we drive a DSI link" but "what did the firmware leave running", and that
// is what this rung answers: the mdss power domain's state, the MDSS/MDP
// revisions, the DSI controller's revision and enable word, and the command
// stream the Duke panel's Linux driver programs. The video-timing words are
// decoded with that same driver's field layout and compared with the Duke
// link. They are not written back.
//
// It writes nothing and publishes nothing. That is deliberate: an IOFramebuffer
// that half-drives a panel is a black screen that looks like a kernel panic to
// everyone who is not reading this log, and this board has no serial console to
// read it on.
//
// What is not written, in the order the ladder adds it (MdssCore.h):
//   * rung 2, power: the pm8994 rails (L2, L12, L14, L28), the mdss GDSC write
//     and the byte/pixel/esc clocks. Without the clocks, nothing else matters.
//   * rung 3, timings: the DSI PHY's PLL programming and the panel's DCS init
//     sequence. Both live in the talkman kernel (the Duke panel file and
//     mdss_dsi_phy). Neither is sent from here.
//   * rung 4, scanout: MDP source, mixer, ping-pong and interface, so a frame
//     reaches DSI 0 by itself.
//   * rung 5, framebuffer: IOFramebuffer over that, which is when iOS can draw.
//   * rung 6, effects: the compositor's filters over that surface. Blur lives
//     here, not in a driver.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>

#include "NativeMdss.h"
#include "BoardConstants.h"
#include "MdssCore.h"

using namespace mdss;

OSDefineMetaClassAndStructors(NativeMdss, IOService)

// Published for the bring-up log and the kernel symbol table, as NativeSdhci
// and NativeAdreno418 do: a boot with no serial console still shows how far the
// display got.
extern "C" {
volatile uint32_t native_mdss_stage         = 0;   // last completed rung
volatile uint32_t native_mdss_gdscr         = 0;   // gdsc_mdss as read
volatile uint32_t native_mdss_version       = 0;   // MDSS top-level version
volatile uint32_t native_mdss_mdp_version   = 0;   // MDP register block version
volatile uint32_t native_mdss_dsi_version   = 0;   // DSI0 revision at offset 0
volatile uint32_t native_mdss_dsi_ctrl      = 0;   // DSI0 enable word at offset 4
volatile uint32_t native_mdss_stream_total  = 0;   // DSI0 command stream 0 total
volatile uint32_t native_mdss_dsi1_version  = 0;   // DSI1 revision at offset 0
volatile uint32_t native_mdss_dsi1_ctrl     = 0;   // DSI1 enable word at offset 4
volatile uint32_t native_mdss_dsi1_stream   = 0;   // DSI1 command stream 0 total
volatile uint32_t native_mdss_window_alive  = 0;   // the windows answered a read
}

// ---------------------------------------------------------------------------
// Windows
// ---------------------------------------------------------------------------

bool NativeMdss::mapWindows(IOService *provider)
{
    struct Window {
        IOMemoryMap **map;
        uint32_t expected;
        const char *name;
    };
    const Window windows[] = {
        { &mdpMap,  kMdpSize,       "mdp" },
        { &mmssMap, kMmssSize,      "mmss" },
        { &dsiMap,  kDsi0Size,      "dsi0" },
        { &phyMap,  kDsiPhy0Size,   "dsi0 phy" },
        { &miscMap, kMmssMiscSize,  "mmss misc" },
        { &dsi1Map, kDsi1Size,      "dsi1" },
        { &phy1Map, kDsiPhy1Size,   "dsi1 phy" },
    };

    for (unsigned index = 0; index < sizeof windows / sizeof windows[0]; index++) {
        // IOPlatformDevice publishes the ADT node's reg entries as device memory
        // in order, so the index is the order the node lists them in.
        *windows[index].map = provider->mapDeviceMemoryWithIndex(index, 0);
        if (!*windows[index].map) {
            IOLog("NativeMdss: provider has no %s window (index %u); the ADT node "
                  "needs all seven reg entries\n", windows[index].name, index);
            return false;
        }
        const IOByteCount length = (*windows[index].map)->getLength();
        if (length < windows[index].expected) {
            IOLog("NativeMdss: %s window is %llu bytes, expected at least 0x%x\n",
                  windows[index].name, static_cast<unsigned long long>(length),
                  windows[index].expected);
            return false;
        }
    }

    mdp  = reinterpret_cast<volatile uint8_t *>(mdpMap->getVirtualAddress());
    mmss = reinterpret_cast<volatile uint8_t *>(mmssMap->getVirtualAddress());
    dsi  = reinterpret_cast<volatile uint8_t *>(dsiMap->getVirtualAddress());
    phy  = reinterpret_cast<volatile uint8_t *>(phyMap->getVirtualAddress());
    misc = reinterpret_cast<volatile uint8_t *>(miscMap->getVirtualAddress());
    dsi1 = reinterpret_cast<volatile uint8_t *>(dsi1Map->getVirtualAddress());
    phy1 = reinterpret_cast<volatile uint8_t *>(phy1Map->getVirtualAddress());
    if (!mdp || !mmss || !dsi || !phy || !misc || !dsi1 || !phy1) {
        IOLog("NativeMdss: window mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeMdss::readWindow(volatile uint8_t *base, uint32_t offset) const
{
    if (!base) { return 0xffffffffu; }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(base) + offset, sizeof value);
    return value;
}

// ---------------------------------------------------------------------------
// One DSI controller. The register map is the MDSS host's, and it is the same
// on both Duke links. Nothing here is written back.
// ---------------------------------------------------------------------------

bool NativeMdss::observeDsi(const char *name, volatile uint8_t *base,
                             volatile uint32_t *versionSymbol,
                             volatile uint32_t *ctrlSymbol,
                             volatile uint32_t *streamSymbol)
{
    // The working MDSS host reads its revision at offset 0 and its enable word
    // at offset 4. Offset 0 all-ones means the window is not backed. The v2
    // header's VERSION at 0x1f0 is logged and is not that test: this SoC's
    // MDSS driver does not use it.
    const uint32_t revision = readWindow(base, kRegDsiHwRev);
    const uint32_t versionV2 = readWindow(base, kRegDsiVersion);
    if (versionSymbol) { *versionSymbol = revision; }
    if (!windowAnswered(revision)) {
        IOLog("NativeMdss: the %s window answered 0xffffffff at offset 0, "
              "so the link is not backed at this address\n", name);
        return false;
    }

    const uint32_t ctrl = readWindow(base, kRegDsiCtrlHost);
    const uint32_t clkCtrl = readWindow(base, kRegDsiClkCtrl);
    const uint32_t clkStatus = readWindow(base, kRegDsiClkStatus);
    if (ctrlSymbol) { *ctrlSymbol = ctrl; }

    const DsiMode mode = decodeDsiMode(ctrl);
    IOLog("NativeMdss: %s revision 0x%08x, DSI_CTRL(+4) 0x%08x (%s), "
          "v2 VERSION(+0x1f0) 0x%08x\n",
          name, revision, ctrl, modeName(mode), versionV2);

    const CommandStreamWords stream0 = {
        readWindow(base, kRegDsiCmdStream0Ctrl),
        readWindow(base, kRegDsiCmdStream0Total),
    };
    const CommandStreamWords stream1 = {
        readWindow(base, kRegDsiCmdStream1Ctrl),
        readWindow(base, kRegDsiCmdStream1Total),
    };
    if (streamSymbol) { *streamSymbol = stream0.streamTotal; }

    u32 streamWidth = 0;
    u32 streamHeight = 0;
    u32 streamVc = 0;
    const bool streamDecodes = decodeCommandStream(stream0, &streamWidth, &streamHeight, &streamVc);
    const PanelTiming duke = dukeLinkTiming();
    if (!streamDecodes) {
        IOLog("NativeMdss: %s command stream0 ctrl 0x%08x total 0x%08x does not "
              "decode as the RGB888 long-write the Duke link programs\n",
              name, stream0.streamCtrl, stream0.streamTotal);
    } else if (streamWidth == duke.hactive && streamHeight == duke.vactive && streamVc == 0) {
        IOLog("NativeMdss: %s command stream0 is %ux%u vc %u, the Duke link\n",
              name, streamWidth, streamHeight, streamVc);
    } else {
        IOLog("NativeMdss: %s command stream0 decodes to %ux%u vc %u; the Duke "
              "link is %ux%u vc 0\n",
              name, streamWidth, streamHeight, streamVc, duke.hactive, duke.vactive);
    }
    if (stream1.streamCtrl != stream0.streamCtrl || stream1.streamTotal != stream0.streamTotal) {
        IOLog("NativeMdss: %s command stream1 ctrl 0x%08x total 0x%08x differs "
              "from stream0; the host driver writes both the same\n",
              name, stream1.streamCtrl, stream1.streamTotal);
    }

    const VideoTimingWords video = {
        readWindow(base, kRegDsiHostActiveH),
        readWindow(base, kRegDsiHostActiveV),
        readWindow(base, kRegDsiHostTotal),
        readWindow(base, kRegDsiHostHsync),
        readWindow(base, kRegDsiHostVsync),
        readWindow(base, kRegDsiHostVsyncVpos),
    };
    PanelTiming programmed;
    IOLog("NativeMdss: %s host video words active_h 0x%08x active_v 0x%08x "
          "total 0x%08x hsync 0x%08x vsync 0x%08x vsync_vpos 0x%08x\n",
          name, video.activeH, video.activeV, video.total, video.hsync, video.vsync,
          video.vsyncVpos);
    if (!decodeVideoTiming(video, &programmed)) {
        // Command mode does not program these words. A refusal here is the
        // expected reading when the firmware left a command-mode link.
        IOLog("NativeMdss: %s video words do not decode; a command-mode "
              "link is not required to have programmed them\n", name);
    } else if (timingsEqual(programmed, duke)) {
        IOLog("NativeMdss: %s video timing decodes to the Duke link, "
              "%u x %u active, hfp %u hbp %u hsync %u, vfp %u vbp %u vsync %u\n",
              name, programmed.hactive, programmed.vactive,
              programmed.hFrontPorch, programmed.hBackPorch, programmed.hSync,
              programmed.vFrontPorch, programmed.vBackPorch, programmed.vSync);
    } else {
        IOLog("NativeMdss: %s video timing decodes to %ux%u, hfp %u hbp %u hsync %u, "
              "vfp %u vbp %u vsync %u, which is not the Duke link\n",
              name, programmed.hactive, programmed.vactive,
              programmed.hFrontPorch, programmed.hBackPorch, programmed.hSync,
              programmed.vFrontPorch, programmed.vBackPorch, programmed.vSync);
    }

    // On this host, +0x11c is CLK_CTRL (mdss_dsi_host.c writes 0x23f there)
    // and +0x118 is the soft-reset toggle. The v2 header swaps those names.
    IOLog("NativeMdss: %s +0x118 0x%08x, +0x11c 0x%08x (host CLK_CTRL); "
          "PHY window mapped and not read\n",
          name, clkCtrl, clkStatus);

    if (mode == DsiMode::Off) {
        IOLog("NativeMdss: %s is not enabled, so the firmware left that link "
              "dark or already off; nothing here claims to know which\n", name);
    } else if (mode == DsiMode::Both) {
        IOLog("NativeMdss: %s has both video and command mode enabled, which is not a "
              "configuration this driver would program; the read is reported as it is\n",
              name);
    } else if (mode == DsiMode::Video) {
        IOLog("NativeMdss: %s enable word says video mode; the Duke panel file "
              "is command mode\n", name);
    }
    return true;
}

// ---------------------------------------------------------------------------
// Rung 1: what the firmware left
// ---------------------------------------------------------------------------

bool NativeMdss::observe()
{
    gdscr = readWindow(mmss, kGdscrMdssOffset);
    native_mdss_gdscr = gdscr;

    const GdscState state = decodeGdscr(gdscr);
    IOLog("NativeMdss: gdsc_mdss 0x%08x (%s)%s%s\n", gdscr,
          state == GdscState::On ? "on" : "collapsed",
          gdscrCollapseRequested(gdscr) ? ", collapse requested" : "",
          gdscrUnderHardwareControl(gdscr) ? ", under hardware control" : "");

    // Clock-controller branches in the same MMSS window. Bit 31 is the
    // handoff's off bit. The enable bit is not written.
    static const struct {
        uint32_t offset;
        const char *name;
    } branches[] = {
        { kCbcrMdssAhb, "mdss_ahb" },
        { kCbcrMdssAxi, "mdss_axi" },
        { kCbcrMdssMdp, "mdss_mdp" },
        { kCbcrMdssVsync, "mdss_vsync" },
        { kCbcrMdssPclk0, "mdss_pclk0" },
        { kCbcrMdssPclk1, "mdss_pclk1" },
        { kCbcrMdssByte0, "mdss_byte0" },
        { kCbcrMdssByte1, "mdss_byte1" },
        { kCbcrMdssEsc0, "mdss_esc0" },
        { kCbcrMdssEsc1, "mdss_esc1" },
        { kCbcrMmssMiscAhb, "mmss_misc_ahb" },
    };
    for (unsigned index = 0; index < sizeof(branches) / sizeof(branches[0]); ++index) {
        const uint32_t value = readWindow(mmss, branches[index].offset);
        IOLog("NativeMdss: cbcr %s 0x%08x (%s)\n", branches[index].name, value,
              cbcrBranchOff(value) ? "off" : "not off");
    }
    static const struct {
        uint32_t offset;
        const char *name;
    } roots[] = {
        { kCmdRcgrMdp, "mdss_mdp" },
        { kCmdRcgrAxi, "mdss_axi" },
        { kCmdRcgrVsync, "mdss_vsync" },
        { kCmdRcgrPclk0, "mdss_pclk0" },
        { kCmdRcgrPclk1, "mdss_pclk1" },
        { kCmdRcgrByte0, "mdss_byte0" },
        { kCmdRcgrByte1, "mdss_byte1" },
        { kCmdRcgrEsc0, "mdss_esc0" },
        { kCmdRcgrEsc1, "mdss_esc1" },
    };
    for (unsigned index = 0; index < sizeof(roots) / sizeof(roots[0]); ++index) {
        const uint32_t value = readWindow(mmss, roots[index].offset);
        IOLog("NativeMdss: root %s 0x%08x (%s)\n", roots[index].name, value,
              rcgRootOff(value) ? "off" : "not off");
    }

    if (state != GdscState::On) {
        IOLog("NativeMdss: the display domain is collapsed, so no register in the MDSS "
              "window is read: a block that is off answers badly enough to hang the "
              "interconnect. Rung 2 (pm8994 rails, the GDSC write and the byte/pixel "
              "clocks) has not run and is what would bring it up.\n");
        return false;
    }
    if (gdscrCollapseRequested(gdscr)) {
        IOLog("NativeMdss: a collapse request is pending, so the domain is mid-transition "
              "and is not read\n");
        return false;
    }

    const uint32_t mdssVersion = readWindow(mdp, kRegMdssHwVersion);
    const uint32_t mdpVersion  = readWindow(mdp, kMdpRegisterOffset + kRegMdpHwVersion);
    const uint32_t intfSel     = readWindow(mdp, kMdpRegisterOffset + kRegMdpDispIntfSel);
    const uint32_t intrStatus  = readWindow(mdp, kMdpRegisterOffset + kRegMdpIntrStatus);
    native_mdss_version = mdssVersion;
    native_mdss_mdp_version = mdpVersion;

    if (!windowAnswered(mdssVersion) || !windowAnswered(mdpVersion)) {
        IOLog("NativeMdss: the MDSS window answered all ones (MDSS 0x%08x, MDP 0x%08x), "
              "so nothing is backing the address the ADT gives; check it against the "
              "firmware before blaming the driver\n", mdssVersion, mdpVersion);
        return false;
    }
    native_mdss_window_alive = 1;

    IOLog("NativeMdss: MDSS_HW_VERSION 0x%08x, MDP HW_VERSION 0x%08x, "
          "DISP_INTF_SEL 0x%08x, INTR_STATUS 0x%08x\n",
          mdssVersion, mdpVersion, intfSel, intrStatus);

    // DSI0 failing means the primary window is not backed, so the rung stops.
    // DSI1 failing is reported and does not erase DSI0's reading: the domain is
    // already on, and a dark second link is a fact, not a reason to pretend the
    // first read did not happen. Neither call writes a register.
    if (!observeDsi("DSI0", dsi, &native_mdss_dsi_version, &native_mdss_dsi_ctrl,
                    &native_mdss_stream_total)) {
        return false;
    }
    if (!observeDsi("DSI1", dsi1, &native_mdss_dsi1_version, &native_mdss_dsi1_ctrl,
                    &native_mdss_dsi1_stream)) {
        IOLog("NativeMdss: DSI1 did not answer; DSI0's reading stands and nothing is written\n");
    }

    IOLog("NativeMdss: Duke is %u links of %ux%u at %u Hz, %u bpp, %u lanes; "
          "both controllers are read and neither is written. The panel on the glass "
          "is %ux%u. MMSS misc is mapped; both PHY windows are mapped and not read\n",
          kPanelLinks, kPanelLinkWidth, kPanelHeight, kPanelRefreshHz,
          kPanelBitsPerPixel, kPanelLanes, kPanelWidth, kPanelHeight);

    native_mdss_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

// ---------------------------------------------------------------------------
// IOService
// ---------------------------------------------------------------------------

bool NativeMdss::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindows(provider)) { return false; }

    IOLog("NativeMdss: mdp at %p, mmss at %p, dsi0 at %p, dsi1 at %p\n",
          reinterpret_cast<void *>(const_cast<uint8_t *>(mdp)),
          reinterpret_cast<void *>(const_cast<uint8_t *>(mmss)),
          reinterpret_cast<void *>(const_cast<uint8_t *>(dsi)),
          reinterpret_cast<void *>(const_cast<uint8_t *>(dsi1)));

    if (!observe()) {
        IOLog("NativeMdss: rung 1 of %u (%s) did not complete; the display stays "
              "unowned and nothing is published\n",
              static_cast<unsigned>(kFinalRung), rungName(Rung::Identity));
        return false;
    }

    IOLog("NativeMdss: rung 1 of %u (%s) is the furthest this build has: power, "
          "timings, scanout, framebuffer and effects are not written. No framebuffer "
          "is published, so iOS draws nothing rather than drawing into a surface "
          "nothing scans out.\n",
          static_cast<unsigned>(kFinalRung), rungName(kWrittenRung));
    return true;
}

void NativeMdss::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeMdss::free()
{
    if (mdpMap)  { mdpMap->release();  mdpMap = nullptr;  mdp = nullptr; }
    if (mmssMap) { mmssMap->release(); mmssMap = nullptr; mmss = nullptr; }
    if (dsiMap)  { dsiMap->release();  dsiMap = nullptr;  dsi = nullptr; }
    if (phyMap)  { phyMap->release();  phyMap = nullptr;  phy = nullptr; }
    if (miscMap) { miscMap->release(); miscMap = nullptr; misc = nullptr; }
    if (dsi1Map) { dsi1Map->release(); dsi1Map = nullptr; dsi1 = nullptr; }
    if (phy1Map) { phy1Map->release(); phy1Map = nullptr; phy1 = nullptr; }
    IOService::free();
}
