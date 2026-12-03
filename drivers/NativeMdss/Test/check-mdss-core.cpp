// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Host test for MdssCore. Build and run on the development machine:
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeMdss
//       drivers/NativeMdss/Test/check-mdss-core.cpp
//       drivers/NativeMdss/MdssCore.cpp -o build/check-mdss-core
//   ./build/check-mdss-core
//
// What this pins is the arithmetic and the refusals, not any hardware. The
// timing below is a fixture: 1440x2560 with blanking chosen so the sums are
// easy to check by hand. It is not the Lumia 950's panel. That panel is the
// Duke link further down, taken from the talkman device tree.
#include <cstdio>

#include "MdssCore.h"
#include "BoardConstants.h"

using mdss::u32;
using mdss::u64;

static int failures = 0;

static void expect(bool condition, const char *what)
{
    if (condition) {
        std::printf("ok   %s\n", what);
    } else {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

static void expectEq(u64 actual, u64 expected, const char *what)
{
    if (actual == expected) {
        std::printf("ok   %s (%llu)\n", what, static_cast<unsigned long long>(actual));
    } else {
        std::printf("FAIL %s: got %llu, expected %llu\n", what,
                    static_cast<unsigned long long>(actual),
                    static_cast<unsigned long long>(expected));
        ++failures;
    }
}

// A fixture, not a data sheet: see the note at the top of the file.
static const mdss::PanelTiming kPanel = {
    1440,   // hactive
    8,      // hSync
    32,     // hBackPorch
    20,     // hFrontPorch
    2560,   // vactive
    4,      // vSync
    8,      // vBackPorch
    16,     // vFrontPorch
};

int main()
{
    // --- the domain -------------------------------------------------------
    expect(mdss::decodeGdscr(0x80000000u) == mdss::GdscState::On,
           "PWR_ON is the domain being on");
    expect(mdss::decodeGdscr(0x00000000u) == mdss::GdscState::Collapsed,
           "a register without it is a collapsed domain");
    expect(mdss::decodeGdscr(0x80000001u) == mdss::GdscState::On,
           "a pending collapse still reads as on until it happens");
    expect(mdss::gdscrCollapseRequested(0x80000001u), "bit 0 is a collapse request");
    expect(!mdss::gdscrCollapseRequested(0x80000000u), "and absent when it is clear");
    expect(mdss::gdscrUnderHardwareControl(0x80000002u), "bit 1 is hardware control");
    expectEq(mdss::gdscrEnableValue(0x80000001u), 0x80000000u,
             "enabling clears the collapse request and nothing else");
    expectEq(mdss::gdscrEnableValue(0x00000001u), 0x00000000u,
             "and leaves a collapsed domain's state to the hardware");
    expectEq(mdss::gdscrEnableValue(0xffffffffu), 0xfffffffeu,
             "even an all-ones read keeps its PWR_ON bit");

    // --- the link arithmetic ----------------------------------------------
    expectEq(mdss::hTotal(kPanel), 1500, "h total is the four horizontal intervals");
    expectEq(mdss::vTotal(kPanel), 2588, "v total is the four vertical intervals");
    expect(mdss::timingWellFormed(kPanel), "the fixture timing is well formed");

    mdss::PanelTiming blank = kPanel;
    blank.hactive = 0;
    expect(!mdss::timingWellFormed(blank), "no visible pixels is not a timing");
    blank = kPanel;
    blank.vactive = 0;
    expect(!mdss::timingWellFormed(blank), "no visible lines is not a timing");
    blank = kPanel;
    blank.hFrontPorch = 0;
    blank.hBackPorch = 0;
    blank.hSync = 0;
    expect(!mdss::timingWellFormed(blank),
           "a total equal to the visible width leaves no blanking, and is refused");
    blank = kPanel;
    blank.hFrontPorch = 0x10000;
    expect(!mdss::timingWellFormed(blank),
           "a total past 16 bits is refused: the controller programs 16-bit counts");

    // 1500 x 2588 x 60
    expectEq(mdss::pixelClockHz(kPanel, 60), 232920000ull, "the pixel clock at 60 Hz");
    expectEq(mdss::pixelClockHz(kPanel, 0), 0, "no refresh rate is no clock");

    u64 bytes = 1;
    expect(mdss::byteClockFor(232920000, 24, &bytes), "RGB888 is a whole number of bytes");
    expectEq(bytes, 698760000ull, "the byte clock for RGB888");
    expect(!mdss::byteClockFor(232920000, 18, &bytes), "an 18-bit format is not whole bytes");
    expectEq(bytes, 0, "a refused format leaves no byte clock behind");
    expect(!mdss::byteClockFor(232920000, 0, &bytes), "no depth is no link");
    expect(!mdss::byteClockFor(232920000, 24, nullptr), "no destination is a failure");

    expectEq(mdss::bitClockHz(698760000ull, 4), 1397520000ull,
             "four lanes carry the byte clock's eight bits each");
    expectEq(mdss::bitClockHz(698760000ull, 0), 0, "no lanes is no link");

    expect(mdss::clocksAgree(1397520000ull, 1397520000ull, 1000),
           "an exact clock agrees with itself");
    expect(mdss::clocksAgree(1397520000ull + 1397520ull, 1397520000ull, 2000),
           "a clock 1000 ppm high is inside a 2000 ppm band");
    expect(!mdss::clocksAgree(1397520000ull + 13975200ull, 1397520000ull, 2000),
           "a clock 10000 ppm high is not");
    expect(!mdss::clocksAgree(1397520000ull, 0, 2000), "no expected clock agrees with nothing");

    // --- the DSI enable bits ----------------------------------------------
    expect(mdss::decodeDsiMode(0) == mdss::DsiMode::Off, "no enable bit is off");
    expect(mdss::decodeDsiMode(1) == mdss::DsiMode::Off,
           "enabled without a mode is not a mode");
    expect(mdss::decodeDsiMode(1 | 2) == mdss::DsiMode::Video, "video mode");
    expect(mdss::decodeDsiMode(1 | 4) == mdss::DsiMode::Command, "command mode");
    expect(mdss::decodeDsiMode(1 | 2 | 4) == mdss::DsiMode::Both,
           "both mode bits is a configuration mistake, reported as such");
    expect(mdss::decodeDsiMode(2) == mdss::DsiMode::Off,
           "a mode bit with no enable is not enabled");

    expectEq(static_cast<u64>(mdss::modeName(mdss::DsiMode::Off)[0]), 'o',
             "the off mode has a name");
    expect(mdss::windowAnswered(0x00010000u), "a version that is not all ones answered");
    expect(!mdss::windowAnswered(0xffffffffu), "all ones is nothing behind the window");

    // --- the Duke link, and the words the MDSS host writes for it ---------
    const mdss::PanelTiming duke = mdss::dukeLinkTiming();
    expectEq(mdss::hTotal(duke), 844, "Duke h total is 16+32+720+76");
    expectEq(mdss::vTotal(duke), 2568, "Duke v total is 2+2+2560+4");
    expect(mdss::timingWellFormed(duke), "the Duke link timing is well formed");
    expectEq(mdss::pixelClockHz(duke, mdss::kPanelRefreshHz), 130043520ull,
             "the Duke link pixel clock at 60 Hz");
    u64 dukeBytes = 0;
    expect(mdss::byteClockFor(130043520u, mdss::kPanelBitsPerPixel, &dukeBytes),
           "the Duke link is RGB888");
    expectEq(dukeBytes, 390130560ull, "the Duke link byte clock");
    expectEq(mdss::bitClockHz(dukeBytes, mdss::kPanelLanes), 780261120ull,
             "four lanes carry the Duke link");
    expect(mdss::kPanelLinks == 2 && mdss::kPanelLinkWidth == 720 &&
           mdss::kPanelWidth == mdss::kPanelLinks * mdss::kPanelLinkWidth,
           "the glass is two Duke links side by side");

    mdss::VideoTimingWords video;
    expect(mdss::encodeVideoTiming(duke, &video), "the Duke link encodes");
    expectEq(video.activeH, 0x03000030u, "active H is start 48, end 768");
    expectEq(video.activeV, 0x0A040004u, "active V is start 4, end 2564");
    expectEq(video.total, 0x0A07034Bu, "total is htotal-1 and vtotal-1");
    expectEq(video.hsync, 0x00100000u, "hsync is the pulse in the high half");
    expectEq(video.vsync, 0u, "the host writes zero to the vsync register");
    expectEq(video.vsyncVpos, 0x00020000u, "vsync pulse is 2 lines");
    mdss::PanelTiming decoded;
    expect(mdss::decodeVideoTiming(video, &decoded), "the words decode");
    expect(mdss::timingsEqual(decoded, duke), "the round trip is the Duke link");
    video.vsync = 1;
    expect(!mdss::decodeVideoTiming(video, &decoded),
           "a nonzero vsync word is not this encoding");
    expect(!mdss::encodeVideoTiming(duke, nullptr), "no video destination is a failure");

    mdss::CommandStreamWords stream;
    expect(mdss::encodeCommandStream(720, 2560, 0, &stream),
           "the Duke command stream encodes");
    expectEq(stream.streamCtrl, 0x08710039u,
             "stride 2161, vc 0, DCS long write 0x39");
    expectEq(stream.streamTotal, 0x0A0002D0u, "total is 2560 lines of 720");
    u32 width = 0;
    u32 height = 0;
    u32 vc = 1;
    expect(mdss::decodeCommandStream(stream, &width, &height, &vc),
           "the command stream decodes");
    expectEq(width, 720, "decoded command width");
    expectEq(height, 2560, "decoded command height");
    expectEq(vc, 0, "decoded virtual channel");
    stream.streamCtrl = (stream.streamCtrl & ~0xffu) | 0x15u;
    expect(!mdss::decodeCommandStream(stream, &width, &height, &vc),
           "a short write is not the RGB888 stream");
    expectEq(width, 0, "a refused stream leaves no width");
    expect(!mdss::encodeCommandStream(0, 2560, 0, &stream), "no columns is no stream");
    expect(!mdss::decodeCommandStream(stream, nullptr, &height, &vc),
           "no width destination is a failure");

    expect(mdss::kRegDsiCmdStream1Total + 4 <= mdss::kDsi0Size,
           "command stream 1 total is inside the DSI window");
    expect(mdss::kRegDsiHostVsyncVpos + 4 <= mdss::kDsi0Size,
           "the host vsync word is inside the DSI window");
    expect(mdss::kDsi1Phys == 0xfd996000ULL && mdss::kDsi1Size == 0x260,
           "DSI1 ctrl is mdss_dsi1@fd996000");
    expect(mdss::kDsiPhy1Phys == 0xfd996500ULL && mdss::kDsiPhy1Size == 0x280,
           "DSI1 phy is the second reg of that node");
    expect(mdss::kRegDsiCmdStream1Total + 4 <= mdss::kDsi1Size,
           "command stream 1 total is inside the DSI1 window");
    expect(mdss::kRegDsiClkStatus + 4 <= mdss::kDsi1Size,
           "the host clock word is inside the DSI1 window");
    expect(mdss::kDsi0Phys + mdss::kDsi0Size <= mdss::kDsiPhy0Phys,
           "DSI0 ctrl ends before its PHY");
    expect(mdss::kDsiPhy0Phys + mdss::kDsiPhy0Size <= mdss::kDsi1Phys,
           "DSI0 phy ends before DSI1 ctrl");
    expect(mdss::kDsi1Phys + mdss::kDsi1Size <= mdss::kDsiPhy1Phys,
           "DSI1 ctrl ends before its PHY");
    expect(mdss::kRegDsiCtrlHost == 0x4 && mdss::kRegDsiHwRev == 0x0,
           "the MDSS host keeps the revision at 0 and the enable word at 4");

    // --- the ladder -------------------------------------------------------
    expect(mdss::kWrittenRung == mdss::Rung::Identity,
           "only rung 1 is written, and the driver says so");
    expect(mdss::kCoreRung == mdss::Rung::Timings,
           "cores exist through rung 3: the link arithmetic, not the PHY table");
    expect(mdss::kFinalRung == mdss::Rung::Effects, "the ladder ends at effects, not at pixels");
    expectEq(static_cast<u64>(mdss::rungName(mdss::Rung::Identity)[0]), 'i',
             "rung 1 is named identity");
    expectEq(static_cast<u64>(mdss::rungName(mdss::Rung::Effects)[0]), 'e',
             "rung 6 is named effects");

    // --- the constants hold together --------------------------------------
    // A window has to contain the registers the driver reads through it; the
    // GPU's MMSS window did not, until this test existed.
    expect(mdss::kGdscrMdssOffset + 4 <= mdss::kMmssSize,
           "gdsc_mdss is inside the MMSS window the ADT gives");
    expect(mdss::cbcrBranchOff(0x80000000u), "CBCR bit 31 is the branch-off handoff");
    expect(mdss::cbcrBranchOff(0x80000001u), "the enable bit does not clear branch-off");
    expect(!mdss::cbcrBranchOff(0x00000001u), "bit 0 alone is not branch-off");
    expect(mdss::rcgRootOff(0x80000000u), "CMD_RCGR bit 31 is the root-off status");
    expect(!mdss::rcgRootOff(0x00000003u), "update and root-enable are not root-off");
    expect(mdss::kCbcrMdssAhb + 4 <= mdss::kMmssSize, "mdss_ahb CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssAxi + 4 <= mdss::kMmssSize, "mdss_axi CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssMdp + 4 <= mdss::kMmssSize, "mdss_mdp CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssVsync + 4 <= mdss::kMmssSize, "mdss_vsync CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssPclk0 + 4 <= mdss::kMmssSize, "mdss_pclk0 CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssPclk1 + 4 <= mdss::kMmssSize, "mdss_pclk1 CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssByte0 + 4 <= mdss::kMmssSize, "mdss_byte0 CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssByte1 + 4 <= mdss::kMmssSize, "mdss_byte1 CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssEsc0 + 4 <= mdss::kMmssSize, "mdss_esc0 CBCR is inside the MMSS window");
    expect(mdss::kCbcrMdssEsc1 + 4 <= mdss::kMmssSize, "mdss_esc1 CBCR is inside the MMSS window");
    expect(mdss::kCbcrMmssMiscAhb + 4 <= mdss::kMmssSize, "mmss_misc_ahb CBCR is inside the MMSS window");
    expect(mdss::kCmdRcgrMdp + 4 <= mdss::kMmssSize, "mdp CMD_RCGR is inside the MMSS window");
    expect(mdss::kCmdRcgrAxi + 4 <= mdss::kMmssSize, "axi CMD_RCGR is inside the MMSS window");
    expect(mdss::kCmdRcgrVsync + 4 <= mdss::kMmssSize, "vsync CMD_RCGR is inside the MMSS window");
    expect(mdss::kCmdRcgrPclk0 + 4 <= mdss::kMmssSize, "pclk0 CMD_RCGR is inside the MMSS window");
    expect(mdss::kCmdRcgrPclk1 + 4 <= mdss::kMmssSize, "pclk1 CMD_RCGR is inside the MMSS window");
    expect(mdss::kCmdRcgrByte0 + 4 <= mdss::kMmssSize, "byte0 CMD_RCGR is inside the MMSS window");
    expect(mdss::kCmdRcgrByte1 + 4 <= mdss::kMmssSize, "byte1 CMD_RCGR is inside the MMSS window");
    expect(mdss::kCmdRcgrEsc0 + 4 <= mdss::kMmssSize, "esc0 CMD_RCGR is inside the MMSS window");
    expect(mdss::kCmdRcgrEsc1 + 4 <= mdss::kMmssSize, "esc1 CMD_RCGR is inside the MMSS window");
    expect(mdss::kMdpRegisterOffset + mdss::kRegMdpDispIntfSel + 4 <= mdss::kMdpSize,
           "the MDP register block is inside the MDP window");
    expect(mdss::kRegDsiVersion + 4 <= mdss::kDsi0Size,
           "DSI_VERSION is inside the DSI window");
    expect(mdss::kRegDsiClkCtrl + 4 <= mdss::kDsi0Size,
           "DSI_CLK_CTRL is inside the DSI window");
    expect(mdss::kRegDsiClkStatus + 4 <= mdss::kDsi0Size,
           "DSI_CLK_STATUS is inside the DSI window");
    expect(mdss::kMdssIrq == 83,
           "the MDSS interrupt is GIC SPI 83 and is not enabled");
    expect(mdss::kPanelWidth == 1440 && mdss::kPanelHeight == 2560,
           "the panel is the firmware's GOP mode");
    expect(mdss::kLinkHSync == 16,
           "the Duke link horizontal sync pulse is 16 and is not programmed");
    expect(mdss::kLinkHBackPorch == 32,
           "the Duke link horizontal back porch is 32 and is not programmed");
    expect(mdss::kLinkHFrontPorch == 76,
           "the Duke link horizontal front porch is 76 and is not programmed");
    expect(mdss::kLinkVSync == 2,
           "the Duke link vertical sync pulse is 2 and is not programmed");
    expect(mdss::kLinkVBackPorch == 2,
           "the Duke link vertical back porch is 2 and is not programmed");
    expect(mdss::kLinkVFrontPorch == 4,
           "the Duke link vertical front porch is 4 and is not programmed");
    expect(mdss::kRegMdssHwVersion == 0x0000,
           "the MDSS hardware-version register offset is 0 and is not read");
    expect(mdss::kRegMdpHwVersion == 0x0000,
           "the MDP hardware-version register offset is 0 and is not read");
    expect(mdss::kRegMdpIntrStatus == 0x0014,
           "the MDP interrupt-status register offset is 0x0014 and is not read");
    expect(mdss::kRegDsiCtrl == 0x0000,
           "the MDP3 DSI_CTRL register offset is 0 and is not read");
    expect(mdss::kRegDsiStatus == 0x0004,
           "the DSI status register offset is 0x0004 and is not read");
    expect(mdss::kRegDsiVideoModeCtrl == 0x000c,
           "the DSI video-mode control register offset is 0x000c and is not read");
    expect(mdss::kRegDsiVideoModeActiveH == 0x0020,
           "the DSI video-mode active-width register offset is 0x0020 and is not read");
    expect(mdss::kRegDsiVideoModeActiveV == 0x0024,
           "the DSI video-mode active-height register offset is 0x0024 and is not read");
    expect(mdss::kRegDsiVideoModeTotal == 0x0028,
           "the DSI video-mode total register offset is 0x0028 and is not read");
    expect(mdss::kRegDsiVideoModeHsync == 0x002c,
           "the DSI video-mode horizontal-sync register offset is 0x002c and is not read");
    expect(mdss::kMdpPhys == 0xfd900000ULL,
           "the MDP physical base is 0xfd900000 and is not mapped");
    expect(mdss::kVbifPhys == 0xfd9b0000ULL,
           "the VBIF physical base is 0xfd9b0000 and is not mapped");
    expect(mdss::kVbifSize == 0x4d4,
           "the VBIF block size is 0x4d4 and is not mapped");
    expect(mdss::kMmssMiscPhys == 0xfd828000ULL,
           "the MMSS misc physical base is 0xfd828000 and is not mapped");
    expect(mdss::kMmssMiscSize == 0x108,
           "the MMSS misc block size is 0x108 and is not mapped");
    expect(mdss::kMmssPhys == 0xfd8c0000ULL,
           "the MMSS clock-controller physical base is 0xfd8c0000 and is not mapped");
    expect(mdss::kCbcrBranchOff == 1u << 31,
           "the CBCR branch-off bit is bit 31 and is not written");
    expect(mdss::kCmdRcgrRootStatus == 1u << 31,
           "the CMD RCGR root-status bit is bit 31 and is not written");
    expect(mdss::kGdscrPowerOn == 1u << 31,
           "the GDSC power-on bit is bit 31 and is not written");
    expect(mdss::kGdscrSwCollapse == 1u << 0,
           "the GDSC software-collapse bit is bit 0 and is not written");
    expect(mdss::kGdscrHwControl == 1u << 1,
           "the GDSC hardware-control bit is bit 1 and is not written");

    mdss::DukeSupply supply;
    expect(mdss::dukeSupply(0, &supply) && supply.line == 14 && supply.millivolts == 1800,
           "Duke vdd is L14 at 1.8 V");
    expect(mdss::dukeSupply(1, &supply) && supply.line == 12 && supply.millivolts == 1800,
           "Duke vddio is L12 at 1.8 V");
    expect(mdss::dukeSupply(2, &supply) && supply.line == 2 && supply.millivolts == 1200,
           "Duke vdda is L2 at 1.2 V");
    expect(mdss::dukeSupply(3, &supply) && supply.line == 28 && supply.millivolts == 2850,
           "Duke vcca is L28 at 2.85 V");
    expect(!mdss::dukeSupply(4, &supply), "there is no fifth Duke rail");
    expect(!mdss::dukeSupply(0, nullptr), "a missing Duke rail record is refused");

    mdss::Dsi0Clock dsiClock = mdss::Dsi0Clock::Escape;
    expect(mdss::dsi0Clock(0, &dsiClock) && dsiClock == mdss::Dsi0Clock::Byte &&
           mdss::dsi0Clock(1, &dsiClock) && dsiClock == mdss::Dsi0Clock::Pixel &&
           mdss::dsi0Clock(2, &dsiClock) && dsiClock == mdss::Dsi0Clock::Escape &&
           !mdss::dsi0Clock(3, &dsiClock) && !mdss::dsi0Clock(0, nullptr),
           "the Duke DSI0 clock set is byte, pixel, and escape");

    mdss::Dsi1Clock dsi1Clock = mdss::Dsi1Clock::Escape;
    expect(mdss::dsi1Clock(0, &dsi1Clock) && dsi1Clock == mdss::Dsi1Clock::Byte &&
           mdss::dsi1Clock(1, &dsi1Clock) && dsi1Clock == mdss::Dsi1Clock::Pixel &&
           mdss::dsi1Clock(2, &dsi1Clock) && dsi1Clock == mdss::Dsi1Clock::Escape &&
           !mdss::dsi1Clock(3, &dsi1Clock) && !mdss::dsi1Clock(0, nullptr),
           "the Duke DSI1 clock set is its own byte, pixel, and escape");

    if (failures) {
        std::printf("%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
