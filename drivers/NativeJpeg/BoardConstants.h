// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992-camera.dtsi:
//
//   qcom,jpeg@fda1c000 {
//       cell-index = <0>;
//       compatible = "qcom,jpeg";
//       reg = <0xfda1c000 0x400>,
//             <0xfda60000 0xc30>;
//       reg-names = "jpeg";
//       interrupts = <0 59 0>;
//   };
//
//   qcom,jpeg@fdaa0000 {
//       compatible = "qcom,jpeg_dma";
//       reg = <0xfdaa0000 0x400>,
//             <0xfda60000 0xc30>;
//   };
//
// drivers/media/platform/msm/camera_v2/jpeg_10/msm_jpeg_sync.h:
//   JPEG_8974_V1 is 0x10000000.
//   JPEG_8974_V2 is 0x10010000.
//   JPEG_8994    is 0x10020000.
//
// msm_jpeg_hw_reg.h defines JPEG_HW_VERSION as JPEG_REG_BASE + 0, and
// JPEG_REG_BASE is 0. JPEG_RESET_CMD_ADDR is offset 0x8.
//
// __msm_jpeg_probe does not touch a register. __msm_jpeg_open calls
// msm_jpeg_platform_init. That function enables the regulator and the
// clocks, then reads JPEG_HW_VERSION. set_vbif_params then writes the
// VBIF window at 0xfda60000. msm_jpeg_core_init runs after that and can
// reset the core.
//
// This rung maps 0xfda1c000/0x400 and reads offset 0. It does not enable
// the regulator or the clocks. It does not write JPEG_RESET. It does not
// map the VBIF window or the DMA core at 0xfdaa0000.
#ifndef NATIVE_JPEG_BOARD_H
#define NATIVE_JPEG_BOARD_H

namespace jpeg {

typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCodecPhys = 0xFDA1C000u;
constexpr u32 kCodecSize = 0x400u;
constexpr u32 kVbifPhys = 0xFDA60000u;
constexpr u32 kVbifSize = 0xC30u;
constexpr u32 kDmaPhys = 0xFDAA0000u;
constexpr u32 kDmaSize = 0x400u;

constexpr u32 kRegVersion = 0x0u;
constexpr u32 kRegReset = 0x8u;
constexpr u32 kJpeg8974V1 = 0x10000000u;
constexpr u32 kJpeg8974V2 = 0x10010000u;
constexpr u32 kJpeg8994 = 0x10020000u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kCompatible = "qcom,jpeg";
constexpr const char *kMatch = "qcom,jpeg@fda1c000";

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

} // namespace jpeg

#endif
