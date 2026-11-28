// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992-camera.dtsi:
//
//   qcom,csid@fda08000 {
//       cell-index = <0>;
//       compatible = "qcom,csid-v3.1", "qcom,csid";
//       reg = <0xfda08000 0x400>;
//       interrupts = <0 51 0>;
//   };
//
// CSID1 is 0xfda08400 / 0x400, SPI 52. CSID2 is 0xfda08800 / 0x400, SPI 53.
// CSID3 is 0xfda08c00 / 0x100, SPI 54. This tree emits CSID0 only.
//
// drivers/media/platform/msm/camera_v2/sensor/csid/include/msm_csid_3_1_hwreg.h
// puts the hardware version at offset 0. The reset command is offset 0xC
// and the reset value in that table is 0x7FFF. The table's csid_version
// for qcom,csid-v3.1 is 0x30010000. msm_csid.c names that constant
// CSID_VERSION_V31. msm_csid_init enables the regulator, the GDSC and the
// clocks, reads the version, then calls msm_csid_reset. This rung reads
// the version. It does not enable those supplies and it does not write
// the reset.
//
// arch/arm64/boot/dts/mmo/common/talkman-camera.dtsi camera@0 is
// status ok, sensor name mot_imx230, csiphy index 0, csid index 0.
// qcom,csi-lane-assign on that node and on CSID0 is 0x0423. This rung
// does not write that value and does not read the sensor.
#ifndef NATIVE_CSID_BOARD_H
#define NATIVE_CSID_BOARD_H

namespace csid {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xFDA08000u;
constexpr u32 kCoreSize = 0x400u;
constexpr u32 kCoreIrq = 51u;
constexpr u32 kCellIndex = 0u;

constexpr u32 kCsid1Phys = 0xFDA08400u;
constexpr u32 kCsid2Phys = 0xFDA08800u;
constexpr u32 kCsid3Phys = 0xFDA08C00u;

constexpr u32 kRegVersion = 0u;
constexpr u32 kRegCoreCtrl0 = 0x4u;
constexpr u32 kRegReset = 0xCu;
constexpr u32 kResetCommand = 0x7FFFu;
constexpr u32 kVersionV31 = 0x30010000u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr u32 kLaneAssign = 0x0423u;
constexpr u32 kCsiphyIndex = 0u;
constexpr const char *kCompatible = "qcom,csid-v3.1";
constexpr const char *kSensorName = "mot_imx230";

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

} // namespace csid

#endif
