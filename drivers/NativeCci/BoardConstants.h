// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992-camera.dtsi:
//
//   qcom,cci@fda0c000 {
//       cell-index = <0>;
//       compatible = "qcom,cci";
//       reg = <0xfda0c000 0x1000>;
//       reg-names = "cci";
//       interrupts = <0 50 0>;
//       interrupt-names = "cci";
//       gpios = <&msm_gpio 17 0>,
//               <&msm_gpio 18 0>,
//               <&msm_gpio 19 0>,
//               <&msm_gpio 20 0>;
//   };
//
// The SoC node named qcom,cci with compatible devfreq-simple-dev is the
// cache frequency voter. It is not this block.
//
// drivers/media/platform/msm/camera_v2/sensor/cci/msm_cam_cci_hwreg.h:
//   CCI_HW_VERSION_ADDR is offset 0.
//   CCI_RESET_CMD_ADDR  is offset 4.
//
// msm_cci_probe maps the window and does not read or write a register.
// The first msm_cci_init enables the regulator and the clocks, then reads
// the version word. A value at or above 0x10020000 selects the larger
// write payload. The function then writes the reset command. That
// threshold is a split, not an exact chip id. A zero word takes the older
// path. All ones also compares as above the threshold, so this reader
// stops on all ones before the comparison.
//
// This rung maps 0xfda0c000/0x1000 and reads offset 0. It does not enable
// the regulator or the clocks. It does not write CCI_RESET_CMD. It does
// not toggle GPIO 17, 18, 19, or 20.
#ifndef NATIVE_CCI_BOARD_H
#define NATIVE_CCI_BOARD_H

namespace cci {

typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCciPhys = 0xFDA0C000u;
constexpr u32 kCciSize = 0x1000u;
constexpr u32 kRegVersion = 0x0u;
constexpr u32 kRegReset = 0x4u;
constexpr u32 kNewerThreshold = 0x10020000u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr u32 kGpioData0 = 17u;
constexpr u32 kGpioClk0 = 18u;
constexpr u32 kGpioData1 = 19u;
constexpr u32 kGpioClk1 = 20u;
constexpr u32 kInterrupt = 50u;
constexpr u32 kCellIndex = 0u;

constexpr const char *kCompatible = "qcom,cci";
constexpr const char *kMatch = "qcom,cci@fda0c000";
constexpr const char *kDevfreqName = "qcom,cci";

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

} // namespace cci

#endif
