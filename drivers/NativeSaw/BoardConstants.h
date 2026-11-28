// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992-pm.dtsi:
//
//   qcom,spm@f9065000 {
//       compatible = "qcom,spm-v2";
//       reg = <0xf9065000 0x1000>;
//       qcom,name = "system-cci";
//       qcom,saw2-ver-reg = <0xfd0>;
//   };
//
//   cluster0_spm: qcom,spm@f9012000 {
//       reg = <0xf9012000 0x1000>, <0xf900d210 0x8>;
//   };
//
// drivers/soc/qcom/spm_devices.c msm_spm_dev_probe reads qcom,saw2-ver-reg,
// maps the first window, and calls msm_spm_config_q2s. That write runs only
// when a second window exists. The CCI node has one window, so the write
// returns without a store. msm_spm_drv_init then reads the version word.
// The same function writes the sequencer afterwards.
//
// drivers/soc/qcom/spm.c msm_spm_drv_get_saw2_ver:
//   major is bits 31-28. minor is bits 27-16.
//   The published pairs are 2.1 and 3.0. Any other pair stops the init.
//   SAW2_VERSION in both offset tables is 0xFD0, which matches the DT.
//
// This rung maps 0xf9065000/0x1000 and reads offset 0xFD0. It does not
// write SPM_CTL. It does not write the sequence. It does not map the
// cluster window or the Q2S register at 0xf900d210.
#ifndef NATIVE_SAW_BOARD_H
#define NATIVE_SAW_BOARD_H

namespace saw {

typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCciPhys = 0xF9065000u;
constexpr u32 kCciSize = 0x1000u;
constexpr u32 kClusterPhys = 0xF9012000u;
constexpr u32 kQ2sPhys = 0xF900D210u;
constexpr u32 kQ2sSize = 0x8u;

constexpr u32 kRegVersion = 0xFD0u;
constexpr u32 kRegSpmCtl = 0x30u;
constexpr u32 kMajorShift = 28u;
constexpr u32 kMajorMask = 0xFu;
constexpr u32 kMinorShift = 16u;
constexpr u32 kMinorMask = 0xFFFu;
constexpr u32 kMajorV2 = 2u;
constexpr u32 kMinorV2 = 1u;
constexpr u32 kMajorV3 = 3u;
constexpr u32 kMinorV3 = 0u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kCompatible = "qcom,spm-v2";
constexpr const char *kMatch = "qcom,spm@f9065000";
constexpr const char *kName = "system-cci";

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

} // namespace saw

#endif
