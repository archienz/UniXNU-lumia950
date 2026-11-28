// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   timer@f9020000 {
//       compatible = "arm,armv7-timer-mem";
//       reg = <0xf9020000 0x1000>;
//       clock-frequency = <19200000>;
//       frame@f9021000 {
//           frame-number = <0>;
//           reg = <0xf9021000 0x1000>, <0xf9022000 0x1000>;
//       };
//   };
//
// drivers/clocksource/arm_arch_timer.c, arch_timer_mem_init:
//   CNTTIDR is offset 0x08 of the control frame. The probe reads that
//   word and unmaps the control frame before it maps a timer frame.
//
// The control frame also has CNTCR at offset 0. Bit 0 of CNTCR enables
// the counter. This rung does not write CNTCR. It does not map frame 0
// at 0xf9021000 or the second view at 0xf9022000. It does not write the
// 19200000 Hz clock from the device tree.
//
// CNTTIDR holds eight frame nibbles. Bit 4n is "frame n implemented".
// Bit 4n+1 is "frame n has a virtual timer". Bits 4n+2 and 4n+3 are
// reserved and read as zero. A word with a reserved bit set is not an ID.
// All ones is that case. A zero word has every implemented bit clear.
#ifndef NATIVE_MEM_TIMER_BOARD_H
#define NATIVE_MEM_TIMER_BOARD_H

namespace memtimer {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xF9020000u;
constexpr u32 kCoreSize = 0x1000u;

constexpr u32 kFrame0Phys = 0xF9021000u;
constexpr u32 kFrame0View = 0xF9022000u;
constexpr u32 kFrameSize = 0x1000u;

constexpr u32 kRegCntcr = 0x0u;
constexpr u32 kRegCnttidr = 0x08u;
constexpr u32 kRegCntfid0 = 0x20u;

constexpr u32 kCntcrEnable = 0x1u;
constexpr u32 kFrameCount = 8u;
constexpr u32 kReservedMask = 0xCCCCCCCCu;
constexpr u32 kEmptyRegister = 0xffffffffu;
constexpr u32 kClockHz = 19200000u;

constexpr const char *kCompatible = "arm,armv7-timer-mem";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

// The ID read is the only rung this driver runs.
constexpr Rung kWrittenRung = Rung::Identity;
constexpr Rung kFinalRung = Rung::Identity;

constexpr const char *rungName(Rung rung)
{
    switch (rung) {
    case Rung::None:     return "none";
    case Rung::Identity: return "identity";
    }
    return "unknown";
}

} // namespace memtimer

#endif
