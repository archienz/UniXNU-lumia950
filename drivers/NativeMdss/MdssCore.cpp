// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "MdssCore.h"

#include "BoardConstants.h"

namespace mdss {

// ---------------------------------------------------------------------------
// The display's power domain
// ---------------------------------------------------------------------------

GdscState decodeGdscr(u32 gdscr)
{
    return (gdscr & kGdscrPowerOn) ? GdscState::On : GdscState::Collapsed;
}

bool gdscrCollapseRequested(u32 gdscr)
{
    return (gdscr & kGdscrSwCollapse) != 0;
}

bool cbcrBranchOff(u32 cbcr)
{
    return (cbcr & kCbcrBranchOff) != 0;
}

bool rcgRootOff(u32 cmd)
{
    return (cmd & kCmdRcgrRootStatus) != 0;
}

bool gdscrUnderHardwareControl(u32 gdscr)
{
    return (gdscr & kGdscrHwControl) != 0;
}

u32 gdscrEnableValue(u32 current)
{
    return current & ~kGdscrSwCollapse;
}

bool dukeSupply(u32 index, DukeSupply *out)
{
    // vdd L14 1.8 V, vddio L12 1.8 V, vdda L2 1.2 V, vcca L28 2.85 V.
    static const DukeSupply supplies[] = {
        {14, 1800},
        {12, 1800},
        {2, 1200},
        {28, 2850},
    };
    if (out == nullptr || index >= 4) {
        return false;
    }
    *out = supplies[index];
    return true;
}

bool dsi0Clock(u32 index, Dsi0Clock *out)
{
    // byte, pixel, escape. The node lists the escape clock as core_clk.
    static const Dsi0Clock clocks[] = {
        Dsi0Clock::Byte,
        Dsi0Clock::Pixel,
        Dsi0Clock::Escape,
    };
    if (out == nullptr || index >= 3) {
        return false;
    }
    *out = clocks[index];
    return true;
}

bool dsi1Clock(u32 index, Dsi1Clock *out)
{
    // byte, pixel, escape. The node lists the escape clock as core_clk.
    static const Dsi1Clock clocks[] = {
        Dsi1Clock::Byte,
        Dsi1Clock::Pixel,
        Dsi1Clock::Escape,
    };
    if (out == nullptr || index >= 3) {
        return false;
    }
    *out = clocks[index];
    return true;
}

// ---------------------------------------------------------------------------
// DSI link arithmetic
// ---------------------------------------------------------------------------

u32 hTotal(const PanelTiming &timing)
{
    return timing.hactive + timing.hSync + timing.hBackPorch + timing.hFrontPorch;
}

u32 vTotal(const PanelTiming &timing)
{
    return timing.vactive + timing.vSync + timing.vBackPorch + timing.vFrontPorch;
}

bool timingWellFormed(const PanelTiming &timing)
{
    // The visible area has to exist, every blanking interval has to be smaller
    // than what a 16-bit total could hold, and the totals have to stay inside a
    // 16-bit register: the controller programs them as 16-bit counts, so a
    // larger timing is a number the hardware cannot be told.
    if (timing.hactive == 0 || timing.vactive == 0) { return false; }
    const u32 h = hTotal(timing);
    const u32 v = vTotal(timing);
    return h > timing.hactive && v > timing.vactive && h <= 0xffffu && v <= 0xffffu;
}

u64 pixelClockHz(const PanelTiming &timing, u32 refreshHz)
{
    if (refreshHz == 0) { return 0; }
    return static_cast<u64>(hTotal(timing)) * vTotal(timing) * refreshHz;
}

bool byteClockFor(u32 pixelClock, u32 bitsPerPixel, u64 *byteClock)
{
    if (!byteClock) { return false; }
    *byteClock = 0;
    // DSI carries whole bytes. RGB888 (24) and RGB565 (16) do; a 18-bit format
    // sent as 24 is a different number than one sent as 18, so the caller has to
    // say which it means rather than have this round it.
    if (bitsPerPixel == 0 || (bitsPerPixel % 8) != 0) { return false; }
    *byteClock = static_cast<u64>(pixelClock) * (bitsPerPixel / 8);
    return true;
}

u64 bitClockHz(u64 byteClock, u32 lanes)
{
    if (lanes == 0) { return 0; }
    return (byteClock * 8) / lanes;
}

bool clocksAgree(u64 programmedHz, u64 expectedHz, u32 tolerancePpm)
{
    if (expectedHz == 0) { return false; }
    const u64 difference = programmedHz > expectedHz ? programmedHz - expectedHz
                                                     : expectedHz - programmedHz;
    // ppm of the expected clock, with 64-bit maths: a 1.4 GHz lane clock times
    // 2000 ppm still fits, and the product is taken after the division so the
    // multiply cannot overflow.
    const u64 allowed = (expectedHz / 1000000ULL) * tolerancePpm;
    return difference <= allowed || difference * 1000000ULL <= expectedHz * tolerancePpm;
}

// ---------------------------------------------------------------------------
// DSI enable bits
// ---------------------------------------------------------------------------

DsiMode decodeDsiMode(u32 dsiCtrl)
{
    const bool enabled = (dsiCtrl & kDsiCtrlEnable) != 0;
    if (!enabled) { return DsiMode::Off; }
    const bool video = (dsiCtrl & kDsiCtrlVideoMode) != 0;
    const bool command = (dsiCtrl & kDsiCtrlCommandMode) != 0;
    if (video && command) { return DsiMode::Both; }
    if (video) { return DsiMode::Video; }
    if (command) { return DsiMode::Command; }
    return DsiMode::Off;
}

const char *modeName(DsiMode mode)
{
    switch (mode) {
    case DsiMode::Off:     return "off";
    case DsiMode::Command: return "command mode";
    case DsiMode::Video:   return "video mode";
    case DsiMode::Both:    return "both modes set";
    }
    return "unknown";
}

bool windowAnswered(u32 value)
{
    return value != 0xffffffffu;
}

// ---------------------------------------------------------------------------
// The words mdss_dsi_mode_setup writes
// ---------------------------------------------------------------------------

PanelTiming dukeLinkTiming()
{
    PanelTiming timing;
    timing.hactive = kPanelLinkWidth;
    timing.hSync = kLinkHSync;
    timing.hBackPorch = kLinkHBackPorch;
    timing.hFrontPorch = kLinkHFrontPorch;
    timing.vactive = kPanelHeight;
    timing.vSync = kLinkVSync;
    timing.vBackPorch = kLinkVBackPorch;
    timing.vFrontPorch = kLinkVFrontPorch;
    return timing;
}

namespace {

constexpr u32 kHalf = 0xffffu;

u32 lowHalf(u32 word)
{
    return word & kHalf;
}

u32 highHalf(u32 word)
{
    return word >> 16;
}

} // namespace

bool encodeVideoTiming(const PanelTiming &timing, VideoTimingWords *out)
{
    if (!out) { return false; }
    *out = VideoTimingWords{};
    if (!timingWellFormed(timing)) { return false; }

    const u32 hStart = timing.hSync + timing.hBackPorch;
    const u32 hEnd = hStart + timing.hactive;
    const u32 vStart = timing.vSync + timing.vBackPorch;
    const u32 vEnd = vStart + timing.vactive;
    // timingWellFormed already keeps the totals inside 16 bits, and both
    // ends are strictly inside those totals.
    if (hEnd > kHalf || vEnd > kHalf) { return false; }

    out->activeH = hStart | (hEnd << 16);
    out->activeV = vStart | (vEnd << 16);
    out->total = (hTotal(timing) - 1u) | ((vTotal(timing) - 1u) << 16);
    out->hsync = timing.hSync << 16;
    out->vsync = 0;
    out->vsyncVpos = timing.vSync << 16;
    return true;
}

bool decodeVideoTiming(const VideoTimingWords &words, PanelTiming *out)
{
    if (!out) { return false; }
    *out = PanelTiming{};

    // The writer leaves the low half of the sync words at 0 and writes a
    // zero to the vsync register. Anything else is not this encoding.
    if (lowHalf(words.hsync) != 0 || lowHalf(words.vsyncVpos) != 0) { return false; }
    if (words.vsync != 0) { return false; }

    const u32 hSync = highHalf(words.hsync);
    const u32 vSync = highHalf(words.vsyncVpos);
    const u32 hStart = lowHalf(words.activeH);
    const u32 hEnd = highHalf(words.activeH);
    const u32 vStart = lowHalf(words.activeV);
    const u32 vEnd = highHalf(words.activeV);
    const u32 hPeriod = lowHalf(words.total) + 1u;
    const u32 vPeriod = highHalf(words.total) + 1u;

    if (hStart < hSync || hEnd < hStart || hPeriod < hEnd) { return false; }
    if (vStart < vSync || vEnd < vStart || vPeriod < vEnd) { return false; }
    // A 16-bit total stored as total-1 cannot represent 0, and the +1 above
    // wrapped if the field was 0xffff and we were not careful. low+1 of
    // 0xffff is 0x10000, which is a legal total only if the visible area
    // still fits; timingWellFormed accepts it. A wrapped 0 from 0xffffffff
    // cannot happen because the field is 16 bits.

    PanelTiming timing;
    timing.hSync = hSync;
    timing.hBackPorch = hStart - hSync;
    timing.hactive = hEnd - hStart;
    timing.hFrontPorch = hPeriod - hEnd;
    timing.vSync = vSync;
    timing.vBackPorch = vStart - vSync;
    timing.vactive = vEnd - vStart;
    timing.vFrontPorch = vPeriod - vEnd;
    if (!timingWellFormed(timing)) { return false; }
    *out = timing;
    return true;
}

bool encodeCommandStream(u32 hactive, u32 vactive, u32 virtualChannel,
                         CommandStreamWords *out)
{
    if (!out) { return false; }
    *out = CommandStreamWords{};
    if (hactive == 0 || vactive == 0 || hactive > kHalf || vactive > kHalf) {
        return false;
    }
    if (virtualChannel > 0xffu) { return false; }
    const u32 ystride = hactive * kDsiRgb888Bytes + 1u;
    if (ystride > kHalf) { return false; }

    out->streamCtrl = (ystride << 16) | (virtualChannel << 8) | kDsiLongWrite;
    out->streamTotal = (vactive << 16) | hactive;
    return true;
}

bool decodeCommandStream(const CommandStreamWords &words, u32 *hactive,
                         u32 *vactive, u32 *virtualChannel)
{
    if (!hactive || !vactive || !virtualChannel) { return false; }
    *hactive = 0;
    *vactive = 0;
    *virtualChannel = 0;

    const u32 width = lowHalf(words.streamTotal);
    const u32 height = highHalf(words.streamTotal);
    const u32 ystride = highHalf(words.streamCtrl);
    const u32 vc = (words.streamCtrl >> 8) & 0xffu;
    const u32 dtype = words.streamCtrl & 0xffu;

    if (dtype != kDsiLongWrite) { return false; }
    if (width == 0 || height == 0) { return false; }
    // Only the RGB888 formula is stated by mdss_dsi_mode_setup for this
    // panel. A different stride is a different format, and it is not decoded
    // into a width.
    if (ystride != width * kDsiRgb888Bytes + 1u) { return false; }

    *hactive = width;
    *vactive = height;
    *virtualChannel = vc;
    return true;
}

bool timingsEqual(const PanelTiming &a, const PanelTiming &b)
{
    return a.hactive == b.hactive && a.hSync == b.hSync &&
           a.hBackPorch == b.hBackPorch && a.hFrontPorch == b.hFrontPorch &&
           a.vactive == b.vactive && a.vSync == b.vSync &&
           a.vBackPorch == b.vBackPorch && a.vFrontPorch == b.vFrontPorch;
}

// ---------------------------------------------------------------------------
// The ladder
// ---------------------------------------------------------------------------

const char *rungName(Rung rung)
{
    switch (rung) {
    case Rung::Identity:    return "identity";
    case Rung::Power:       return "power";
    case Rung::Timings:     return "timings";
    case Rung::Scanout:     return "scanout";
    case Rung::Framebuffer: return "framebuffer";
    case Rung::Effects:     return "effects";
    }
    return "unknown";
}

} // namespace mdss
