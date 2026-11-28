// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   ipa_hw: qcom,ipa@fd4c0000 {
//       compatible = "qcom,ipa";
//       reg = <0xfd4c0000 0x29000>,
//             <0xfd4c4000 0x15820>;
//       reg-names = "ipa-base", "bam-base";
//       interrupts = <0 301 0>,
//                    <0 300 0>;
//       interrupt-names = "ipa-irq", "bam-irq";
//       qcom,ipa-hw-ver = <3>; /* IPA core version = IPAv2.0 */
//       qcom,ipa-hw-mode = <0>; /* IPA hw type = Normal */
//       qcom,ee = <2>;
//       clock-names = "core_clk";
//   };
//
// include/uapi/linux/msm_ipa.h: IPA_HW_v2_0 is 3 and IPA_HW_v2_5 is 5.
// drivers/platform/msm/ipa/ipa_reg.h:
//   IPA_REG_BASE_OFST_v2_0 is 0x20000. IPA_REG_BASE_OFST_v2_5 is 0x40000.
//   IPA_VERSION_OFST is 0x34. IPA_COMP_HW_VERSION_OFST is 0x30.
//   IPA_COMP_CFG_OFST is 0x38. IPA_COMP_SW_RESET_OFST is 0x3c.
// ipa_controller_static_bind selects 0x20000 for IPA_HW_v2_0.
// ipa_init maps mmio at ipa-base plus that offset, then ipa_init_hw writes
// the soft reset (1, then 0) and writes 1 to COMP_CFG before it reads
// IPA_VERSION. A version word of 0 makes ipa_init_hw return -EFAULT.
// The header does not publish a bit layout for that word.
//
// This rung maps the ipa-base window and reads offset 0x20034. It does
// not map from base plus 0x20000, because that map extends past 0x29000.
// It does not map bam-base. It does not enable core_clk. It does not
// write the soft reset or COMP_CFG. The device-tree value 3 selects the
// register base. It is not the value of the version word.
#ifndef NATIVE_IPA_BOARD_H
#define NATIVE_IPA_BOARD_H

namespace ipa {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xFD4C0000u;
constexpr u32 kCoreSize = 0x29000u;
constexpr u32 kCoreIrq = 301u;

constexpr u32 kBamPhys = 0xFD4C4000u;
constexpr u32 kBamSize = 0x15820u;
constexpr u32 kBamIrq = 300u;

constexpr u32 kRegBaseV20 = 0x20000u;
constexpr u32 kRegBaseV25 = 0x40000u;
constexpr u32 kVersionOfst = 0x34u;
constexpr u32 kHwVersionOfst = 0x30u;
constexpr u32 kCompCfgOfst = 0x38u;
constexpr u32 kSwResetOfst = 0x3cu;

constexpr u32 kRegVersion = kRegBaseV20 + kVersionOfst;
constexpr u32 kRegHwVersion = kRegBaseV20 + kHwVersionOfst;
constexpr u32 kRegCompCfg = kRegBaseV20 + kCompCfgOfst;
constexpr u32 kRegSwReset = kRegBaseV20 + kSwResetOfst;

constexpr u32 kSwResetAssert = 1u;
constexpr u32 kSwResetRelease = 0u;
constexpr u32 kCompCfgEnable = 1u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr u32 kHwVerV20 = 3u;
constexpr u32 kHwVerV25 = 5u;
constexpr u32 kHwModeNormal = 0u;
constexpr u32 kExecutionEnvironment = 2u;

constexpr const char *kCompatible = "qcom,ipa";
constexpr const char *kClockName = "core_clk";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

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

} // namespace ipa

#endif
