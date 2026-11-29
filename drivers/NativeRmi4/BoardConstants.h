// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// msm8992-chi.dtsi includes common/touch.dtsi. That file is also included by
// the 950 XL chi dtsi. The node this 950 tree compiles is the one below.
//
//   i2c@f9923000 {
//       compatible = "qcom,i2c-msm-v2";
//       reg = <0xf9923000 0x1000>;
//       interrupts = <0 95 0>;
//       qcom,clk-freq-out = <400000>;
//       synaptics@4b {
//           compatible = "synaptics,rmi4";
//           reg = <0x4b>;
//           interrupts = <77 0x2008>;
//           synaptics,reset-gpio = <&msm_gpio 38 0x00>;
//           synaptics,irq-gpio = <&msm_gpio 77 0x2008>;
//           synaptics,pon-delay = <66>;
//           synaptics,display-coords = <0 0 1439 2559>;
//           synaptics,num-of-tx = <28>;
//           synaptics,num-of-rx = <16>;
//           synaptics,num-of-fingers = <10>;
//           vcc_i2c-supply = <&pm8994_lvs1>;
//           vdd-supply = <&pm8994_l22>;
//       };
//   };
//
// Register offsets and field masks are include/linux/i2c/i2c-msm-v2.h.
// QUP_I2C_STATUS is 0x404, inside the 0x1000 window. This rung only reads.
//
// The touch node's pinctrl is &ts_active. That label is not in the common
// pinctrl file read with the node, so no GPIO pair is named here.
#ifndef NATIVE_RMI4_BOARD_H
#define NATIVE_RMI4_BOARD_H

namespace rmi {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kQupPhys = 0xF9923000u;
constexpr u32 kQupSize = 0x1000u;
constexpr u32 kQupIrq = 95u;
constexpr u32 kQupClockHz = 400000u;

constexpr u32 kTouchAddress = 0x4bu;
constexpr u32 kTouchResetGpio = 38u;
constexpr u32 kTouchIrqGpio = 77u;
constexpr u32 kTouchPonDelayMs = 66u;
constexpr u32 kTouchTx = 28u;
constexpr u32 kTouchRx = 16u;
constexpr u32 kTouchFingers = 10u;
// display-coords is <x0 y0 x1 y1>, the last visible pixel of the Duke glass.
// The glass is 1440 by 2560. These two numbers are that last pixel.
constexpr u32 kTouchX0 = 0u;
constexpr u32 kTouchY0 = 0u;
constexpr u32 kTouchX1 = 1439u;
constexpr u32 kTouchY1 = 2559u;

// WOA-Project/Lumia950XLPkg Lumia950.dsc, the RM-1104 / MSM8992 build, stores
// SynapticsXMax 1440 and SynapticsYMax 2660. SynapticsTouchDevice.c copies
// those values into AbsoluteMaxX and AbsoluteMaxY. It does not read them from
// the controller. Lumia950XL.dsc stores the same pair for the 950 XL.
// Hapanero.dsc stores 1440 and 2560. 2660 is a pointer range past the glass,
// shared with the 950 XL build, and it is not this panel's height.
constexpr u32 kPointerXMax = 1440u;
constexpr u32 kPointerYMax = 2660u;

// RMI4 addresses from the public Synaptics register map, the same values
// WOA-Project/Nokia-SynapticsTouch uses. The page register is a write.
// This driver does not issue it. The first function descriptor sits at 0xE9.
constexpr u32 kRmiPageSelect = 0xFFu;
constexpr u32 kRmiFirstFunction = 0xE9u;
constexpr u32 kRmiFunctionF01 = 0x01u;
constexpr u32 kRmiFunctionF12 = 0x12u;
constexpr u32 kRmiDescriptorBytes = 6u;
// The Windows sample reads F01 query bytes up to, and not including, the
// tenth product character. That is 20 bytes. The manufacturer is byte 0.
// The product characters start at byte 11.
constexpr u32 kRmiF01QueryBytes = 20u;
constexpr u32 kRmiProductOffset = 11u;
constexpr u32 kRmiProductBytes = 9u;

constexpr u32 kRegQupConfig = 0x0u;
constexpr u32 kRegQupState = 0x4u;
constexpr u32 kRegQupHwVersion = 0x30u;
constexpr u32 kRegQupI2cStatus = 0x404u;

constexpr u32 kQupStateMask = 3u;
constexpr u32 kQupStateValid = 1u << 2;
constexpr u32 kQupStateReset = 0u;
constexpr u32 kQupStateRun = 1u;
constexpr u32 kQupStatePause = 3u;
constexpr u32 kQupMiniCoreMask = 0xF00u;
constexpr u32 kQupMiniCoreI2c = 0x200u;
constexpr u32 kQupBusActive = 1u << 8;
constexpr u32 kQupBusMaster = 1u << 9;
constexpr u32 kQupStatusErrMask = 0x380003Cu;

constexpr u32 kEmptyRegister = 0xffffffffu;

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

// The QUP read is the only rung this driver runs. A transfer is a later rung.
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

} // namespace rmi

#endif
