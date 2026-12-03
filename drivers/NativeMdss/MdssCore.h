// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Host-testable part of the Lumia 950 display driver: the power-domain decode,
// the DSI link arithmetic and the DSI enable-bit decode. Nothing here touches
// hardware, IOKit or XNU, so it compiles and runs on the build host
// (drivers/NativeMdss/Test/check-mdss-core.cpp).
//
// What this file is not: a panel driver. The Duke panel's DCS init sequence
// and the DSI PHY's PLL table are sourced in the talkman kernel and are not
// written here. What is here is the arithmetic that decides whether a timing
// set can be driven at all, and the register decode for the command stream
// and the video-timing words that drivers/video/msm/mdss/mdss_dsi_host.c
// programs on this phone.
#ifndef NATIVE_MDSS_CORE_H
#define NATIVE_MDSS_CORE_H

#include "MdssTypes.h"

namespace mdss {

// ---------------------------------------------------------------------------
// The display's power domain
//
// gdsc_mdss is the same kind of gate as the GPU's two OxiLi domains, at 0x2304
// in the MMSS clock controller instead of 0x4024 and 0x4034. PWR_ON is bit 31
// and SW_COLLAPSE is bit 0, as drivers/clk/qcom/gdsc.c defines them; a domain
// under hardware control (bit 1) must not be written, because the power
// controller owns the transition.
// ---------------------------------------------------------------------------

enum class GdscState {
    On,         // PWR_ON is set: the block is powered
    Collapsed,  // it is not: register reads in the block can hang the interconnect
};

GdscState decodeGdscr(u32 gdscr);
bool gdscrCollapseRequested(u32 gdscr);
bool gdscrUnderHardwareControl(u32 gdscr);

// One pm8994 regulator the Duke DSI node names. `line` is the L number.
// `millivolts` is the voltage that node publishes. Recording the rail does
// not program it.
struct DukeSupply {
    u32 line;
    u32 millivolts;
};

// Index 0 is vdd, then vddio, vdda and vcca. A null output or an index past
// those four is refused. The PMIC is not programmed.
bool dukeSupply(u32 index, DukeSupply *out);

// One clock the Duke DSI0 node requires. Index 0 is byte, then pixel, then
// escape (clk_mdss_byte0_clk, clk_mdss_pclk0_clk, clk_mdss_esc0_clk). The
// node's clock-names call the escape clock core_clk. Recording the set does
// not program a clock register.
enum class Dsi0Clock : u32 {
    Byte,
    Pixel,
    Escape,
};

// A null output or an index past those three is refused.
bool dsi0Clock(u32 index, Dsi0Clock *out);

// One clock the Duke DSI1 node requires. Index 0 is byte, then pixel, then
// escape (clk_mdss_byte1_clk, clk_mdss_pclk1_clk, clk_mdss_esc1_clk). The
// node's clock-names call the escape clock core_clk, same as DSI0. This is
// DSI1's own set, not the DSI0 clocks again. Recording it does not program
// a clock register.
enum class Dsi1Clock : u32 {
    Byte,
    Pixel,
    Escape,
};

// A null output or an index past those three is refused.
bool dsi1Clock(u32 index, Dsi1Clock *out);

// clock-local2.c: true when CBCR bit 31 is set. Bit 0 is the enable write.
bool cbcrBranchOff(u32 cbcr);

// clock-local2.c: true when CMD_RCGR bit 31 is set. Bits 0 and 1 are writes.
bool rcgRootOff(u32 cmd);

// The value to write to bring the domain up: the current register with only
// SW_COLLAPSE cleared, because every other bit is the firmware's business.
u32 gdscrEnableValue(u32 current);

// ---------------------------------------------------------------------------
// DSI link arithmetic
//
// A video-mode DSI link is not "whatever the panel says": the controller has to
// put hactive pixels per line inside htotal pixel clocks, the PHY has to clock
// out the resulting byte stream across `lanes` lanes, and every one of those
// numbers has to agree with what the PLL was programmed to produce. The three
// functions below are that arithmetic, and nothing else.
//
// A timing set is in pixels and lines, as a panel's data sheet states it:
//
//   |<-- hsync -->|<-- hback -->|<---- hactive ---->|<-- hfront -->|
//   |<------------------------------ htotal ---------------------->|
//
// and the frame is vtotal lines of that at `refreshHz`.
// ---------------------------------------------------------------------------

struct PanelTiming {
    u32 hactive;
    u32 hSync;
    u32 hBackPorch;
    u32 hFrontPorch;
    u32 vactive;
    u32 vSync;
    u32 vBackPorch;
    u32 vFrontPorch;
};

u32 hTotal(const PanelTiming &timing);
u32 vTotal(const PanelTiming &timing);

// A timing is usable when every visible pixel is inside the totals and the
// totals are inside what a 16-bit DSI register could hold. This is a sanity
// gate, not a data sheet: it cannot know that 1440x2560 is this panel's.
bool timingWellFormed(const PanelTiming &timing);

// Pixels per second: htotal x vtotal x refresh.
u64 pixelClockHz(const PanelTiming &timing, u32 refreshHz);

// Bytes per second on the link: the pixel clock times the bits per pixel,
// divided by eight. DSI sends whole bytes; a format whose depth is not a whole
// number of bytes is refused rather than rounded.
bool byteClockFor(u32 pixelClock, u32 bitsPerPixel, u64 *byteClock);

// Bits per second on each lane: the byte clock's eight bits split across the
// lanes that carry them.
u64 bitClockHz(u64 byteClock, u32 lanes);

// Whether a clock the hardware reports is the clock this arithmetic asks for,
// within a tolerance in parts per million. The PLL cannot land on every
// frequency exactly, so the comparison has to be a band, and the caller states
// the band rather than inheriting a number from here.
bool clocksAgree(u64 programmedHz, u64 expectedHz, u32 tolerancePpm);

// ---------------------------------------------------------------------------
// DSI enable bits (dsi_host_v2.h): DSI_EN, DSI_VIDEO_MODE_EN, DSI_CMD_MODE_EN.
// A link with neither mode enabled is powered but idle; one with both is a
// configuration mistake, and reading it is how a driver notices.
// ---------------------------------------------------------------------------

enum class DsiMode {
    Off,
    Command,
    Video,
    Both,
};

DsiMode decodeDsiMode(u32 dsiCtrl);
const char *modeName(DsiMode mode);

// ---------------------------------------------------------------------------
// What mdss_dsi_mode_setup writes
//
// Video mode, at the host offsets in BoardConstants.h (not the v2 header):
//
//   activeH    = (hsync + hback) | ((hsync + hback + hactive) << 16)
//   activeV    = (vsync + vback) | ((vsync + vback + vactive) << 16)
//   total      = (htotal - 1)    | ((vtotal - 1) << 16)
//   hsync      = hsync << 16
//   vsync      = 0
//   vsyncVpos  = vsync << 16
//
// Command mode does not write those. It writes the same stream twice, once
// for stream 0 and once for stream 1:
//
//   ystride    = hactive * 3 + 1          // RGB888, plus the DCS header byte
//   streamCtrl = (ystride << 16) | (vc << 8) | 0x39
//   streamTotal= (vactive << 16) | hactive
//
// A word that does not match that encoding is refused. Decoding a near-miss
// into a timing the hardware did not program is the failure this exists to
// prevent.
// ---------------------------------------------------------------------------

struct VideoTimingWords {
    u32 activeH;
    u32 activeV;
    u32 total;
    u32 hsync;
    u32 vsync;
    u32 vsyncVpos;
};

struct CommandStreamWords {
    u32 streamCtrl;
    u32 streamTotal;
};

// The Duke link, one of the two 720-wide halves. Both links carry this timing.
PanelTiming dukeLinkTiming();

bool encodeVideoTiming(const PanelTiming &timing, VideoTimingWords *out);
bool decodeVideoTiming(const VideoTimingWords &words, PanelTiming *out);

// virtualChannel is the DSI VC placed at bits 15:8. Duke uses 0.
bool encodeCommandStream(u32 hactive, u32 vactive, u32 virtualChannel,
                         CommandStreamWords *out);
bool decodeCommandStream(const CommandStreamWords &words, u32 *hactive,
                         u32 *vactive, u32 *virtualChannel);

bool timingsEqual(const PanelTiming &a, const PanelTiming &b);

// A window that answers all ones has nothing behind it. The version registers
// are the first reads a warm-handoff driver makes, so this is the check that
// decides whether the ADT's address is worth believing.
bool windowAnswered(u32 value);

// ---------------------------------------------------------------------------
// The bring-up ladder
//
// The GPU's ladder ends at a Metal device; this one ends at a screen. `written`
// means the code exists; it does not mean it has run on a phone.
// ---------------------------------------------------------------------------

enum class Rung : u32 {
    Identity = 1,    // windows map, the mdss domain is on, versions and DSI state read
    Power = 2,       // PMIC rails, the mdss GDSC and the byte/pixel clocks
    Timings = 3,     // DSI video timing programmed and confirmed against the panel
    Scanout = 4,     // MDP source to mixer to DSI0, and the panel keeps scanning
    Framebuffer = 5, // an IOFramebuffer over that scanout, so iOS can draw
    Effects = 6,     // QuartzCore's filters over the scanout: blur is this rung
};

const char *rungName(Rung rung);

constexpr Rung kWrittenRung = Rung::Identity;
constexpr Rung kFinalRung = Rung::Effects;

// Cores, not wiring: the link arithmetic and the power-domain decode exist and
// are host-tested. Rung 2's rails and clocks, rung 3's PHY programming and the
// panel's init sequence are not written, so the ladder stops at rung 1.
constexpr Rung kCoreRung = Rung::Timings;

} // namespace mdss

#endif // NATIVE_MDSS_CORE_H
