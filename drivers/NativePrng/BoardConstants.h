// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   qcom,msm-rng@f9bff000 {
//       compatible = "qcom,msm-rng";
//       reg = <0xf9bff000 0x200>;
//       clock-names = "iface_clk";
//   };
//
// drivers/char/hw_random/msm_rng.c:
//   PRNG_DATA_OUT is offset 0x0000. PRNG_STATUS is offset 0x0004.
//   PRNG_LFSR_CFG is offset 0x0100. PRNG_CONFIG is offset 0x0104.
//   PRNG_HW_ENABLE is bit 1. PRNG_LFSR_CFG_CLOCKS is 0x0000DDDD.
//
// msm_rng_enable_hw enables the clock, then reads PRNG_CONFIG. When bit 1
// is clear it writes the LFSR clocks and then writes the enable bit.
// The data path reads PRNG_STATUS and then PRNG_DATA_OUT.
//
// This rung maps the window and reads offset 0x104. It does not enable
// the clock. It does not write the LFSR. It does not write PRNG_CONFIG.
// It does not read the data register.
#ifndef NATIVE_PRNG_BOARD_H
#define NATIVE_PRNG_BOARD_H

namespace prng {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xF9BFF000u;
constexpr u32 kCoreSize = 0x200u;

constexpr u32 kRegDataOut = 0x0u;
constexpr u32 kRegStatus = 0x4u;
constexpr u32 kRegLfsrCfg = 0x100u;
constexpr u32 kRegConfig = 0x104u;

constexpr u32 kHwEnable = 0x2u;
constexpr u32 kLfsrCfgMask = 0xFFFF0000u;
constexpr u32 kLfsrCfgClocks = 0x0000DDDDu;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kCompatible = "qcom,msm-rng";
constexpr const char *kClockName = "iface_clk";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

// The config read is the only rung this driver runs.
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

} // namespace prng

#endif
