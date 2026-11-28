// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992-coresight.dtsi:
//
//   tmc_etf: tmc@fc325000 {
//       compatible = "arm,coresight-tmc";
//       reg = <0xfc325000 0x1000>;
//       reg-names = "tmc-base";
//       clock-names = "core_clk", "core_a_clk";
//   };
//
//   tmc_etr: tmc@fc326000 {
//       compatible = "arm,coresight-tmc";
//       reg = <0xfc326000 0x1000>, <0xfc37c000 0x3000>;
//       reg-names = "tmc-base", "bam-base";
//       interrupts = <0 270 0>;
//   };
//
// drivers/coresight/coresight-tmc.c:
//   TMC_RSZ is offset 0x004. TMC_CTL is offset 0x020.
//   CORESIGHT_LAR is offset 0xFB0. CORESIGHT_DEVID is offset 0xFC8.
//   The unlock key written to LAR is 0xC5ACCE55.
//   Bits 6-7 of DEVID are the config type: 0 ETB, 1 ETR, 2 ETF.
//
// tmc_probe enables core_clk, then reads DEVID. A later enable path
// writes LAR and then writes TMC_CTL. The ETR node is a second window
// and owns the BAM and SPI 270.
//
// This rung maps the ETF window and reads offset 0xFC8. It does not
// enable the clock. It does not write LAR. It does not write TMC_CTL.
// It does not read TMC_RSZ. It does not map the ETR or the BAM.
#ifndef NATIVE_TMC_BOARD_H
#define NATIVE_TMC_BOARD_H

namespace tmc {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kEtfPhys = 0xFC325000u;
constexpr u32 kEtfSize = 0x1000u;
constexpr u32 kEtrPhys = 0xFC326000u;
constexpr u32 kEtrSize = 0x1000u;
constexpr u32 kEtrBamPhys = 0xFC37C000u;
constexpr u32 kEtrBamSize = 0x3000u;
constexpr u32 kEtrIrq = 270u;

constexpr u32 kRegRsz = 0x004u;
constexpr u32 kRegCtl = 0x020u;
constexpr u32 kRegLar = 0xFB0u;
constexpr u32 kRegDevid = 0xFC8u;
constexpr u32 kUnlock = 0xC5ACCE55u;

constexpr u32 kConfigShift = 6u;
constexpr u32 kConfigMask = 3u;
constexpr u32 kTypeEtb = 0u;
constexpr u32 kTypeEtr = 1u;
constexpr u32 kTypeEtf = 2u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kCompatible = "arm,coresight-tmc";
constexpr const char *kMatch = "tmc@fc325000";
constexpr const char *kClockCore = "core_clk";
constexpr const char *kClockA = "core_a_clk";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

// The DEVID read is the only rung this driver runs.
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

} // namespace tmc

#endif
