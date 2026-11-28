// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992-coresight.dtsi:
//
//   tpdm_lmh: tpdm@fbb90000 {
//       compatible = "qcom,coresight-tpdm";
//       reg = <0xfbb90000 0x1000>;
//       reg-names = "tpdm-base";
//       clock-names = "core_clk", "core_a_clk";
//   };
//
//   tpda_lmh: tpda@fbb91000 {
//       compatible = "qcom,coresight-tpda";
//       reg = <0xfbb91000 0x1000>;
//   };
//
// include/linux/coresight.h: CORESIGHT_PERIPHIDR0 is offset 0xFE0.
// drivers/coresight/coresight-priv.h: CORESIGHT_LAR is offset 0xFB0.
// The unlock key written to LAR is 0xC5ACCE55.
// drivers/coresight/coresight-tpdm.c: TPDM_CMB_CR is offset 0xA00.
// TPDM_DATASETS is 32. Bits 0 through 5 are named IMPLDEF, DSB, CMB,
// TC, BC and GPR. tpdm_probe enables core_clk, then reads PIDR0.
// The enable path writes LAR and then writes the CMB registers.
//
// This rung maps the TPDM window and reads offset 0xFE0. It does not
// enable the clock. It does not write LAR. It does not write TPDM_CMB_CR.
// It does not map the TPDA window.
#ifndef NATIVE_TPDM_BOARD_H
#define NATIVE_TPDM_BOARD_H

namespace tpdm {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kTpdmPhys = 0xFBB90000u;
constexpr u32 kTpdmSize = 0x1000u;
constexpr u32 kTpdaPhys = 0xFBB91000u;
constexpr u32 kTpdaSize = 0x1000u;

constexpr u32 kRegCmbCr = 0xA00u;
constexpr u32 kRegLar = 0xFB0u;
constexpr u32 kRegPidr0 = 0xFE0u;
constexpr u32 kRegPidr1 = 0xFE4u;
constexpr u32 kUnlock = 0xC5ACCE55u;

constexpr u32 kDatasetCount = 32u;
constexpr u32 kNamedDatasets = 6u;
constexpr u32 kBitImpldef = 0u;
constexpr u32 kBitDsb = 1u;
constexpr u32 kBitCmb = 2u;
constexpr u32 kBitTc = 3u;
constexpr u32 kBitBc = 4u;
constexpr u32 kBitGpr = 5u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kCompatible = "qcom,coresight-tpdm";
constexpr const char *kMatch = "tpdm@fbb90000";
constexpr const char *kClockCore = "core_clk";
constexpr const char *kClockA = "core_a_clk";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

// The PIDR0 read is the only rung this driver runs.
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

} // namespace tpdm

#endif
