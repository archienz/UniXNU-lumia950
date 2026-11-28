// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992-camera.dtsi:
//
//   qcom,cpp@fda04000 {
//       cell-index = <0>;
//       compatible = "qcom,cpp";
//       reg = <0xfda04000 0x100>,
//             <0xfda80000 0x200>,
//             <0xfda18000 0x008>;
//       reg-names = "cpp", "cpp_vbif", "cpp_hw";
//       interrupts = <0 49 0>;
//   };
//
// drivers/media/platform/msm/camera_v2/pproc/cpp/msm_cpp.h:
//   CPP_HW_VERSION_1_1_0 is 0x10010000.
//   CPP_HW_VERSION_1_1_1 is 0x10010001.
//   CPP_HW_VERSION_2_0_0 is 0x20000000.
//   CPP_HW_VERSION_4_0_0 is 0x40000000.
//   CPP_HW_VERSION_4_1_0 is 0x40010000.
//   CPP_HW_VERSION_5_0_0 is 0x50000000.
//   CPP_HW_VERSION_5_1_0 is 0x50010000.
//   VBIF_VERSION_2_3_0   is 0x20030000.
//
// cpp_probe calls cpp_init_hardware. That function enables the regulator,
// resets the micro clock, and enables the clocks. The first read of this
// block is cpp_hw at offset 0. When that word is 0x40010000 the same
// function reads the VBIF window and may store 0x40000000 instead. It
// then reads the caps word at offset 4 and writes 0x1 at VBIF offset 4.
// cpp_probe then writes the micro IRQ mask at offset 0xC, the clear at
// offset 0x8, and 0x80000000 at offset 0xF0.
//
// This rung maps provider index 2, the cpp_hw window 0xfda18000/0x8, and
// reads offset 0. It does not enable the regulator or the clocks. It does
// not read the caps word. It does not read the VBIF window, so a 4.1.0
// word stays 4.1.0. It does not write the VBIF window or the micro window.
#ifndef NATIVE_CPP_BOARD_H
#define NATIVE_CPP_BOARD_H

namespace cpp {

typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kMicroPhys = 0xFDA04000u;
constexpr u32 kMicroSize = 0x100u;
constexpr u32 kVbifPhys = 0xFDA80000u;
constexpr u32 kVbifSize = 0x200u;
constexpr u32 kHwPhys = 0xFDA18000u;
constexpr u32 kHwSize = 0x8u;
constexpr u32 kHwIndex = 2u;

constexpr u32 kRegVersion = 0x0u;
constexpr u32 kRegCaps = 0x4u;
constexpr u32 kRegMicroIrqClear = 0x8u;
constexpr u32 kRegMicroIrqMask = 0xCu;
constexpr u32 kRegMicroTail = 0xF0u;
constexpr u32 kRegVbifWrite = 0x4u;

constexpr u32 kCpp110 = 0x10010000u;
constexpr u32 kCpp111 = 0x10010001u;
constexpr u32 kCpp200 = 0x20000000u;
constexpr u32 kCpp400 = 0x40000000u;
constexpr u32 kCpp410 = 0x40010000u;
constexpr u32 kCpp500 = 0x50000000u;
constexpr u32 kCpp510 = 0x50010000u;
constexpr u32 kVbif230 = 0x20030000u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr u32 kInterrupt = 49u;
constexpr u32 kCellIndex = 0u;

constexpr const char *kCompatible = "qcom,cpp";
constexpr const char *kMatch = "qcom,cpp@fda04000";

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

} // namespace cpp

#endif
