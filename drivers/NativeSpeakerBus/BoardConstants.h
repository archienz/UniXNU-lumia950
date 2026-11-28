// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   i2c_2: i2c@f9924000 { /* BLSP1 QUP2 */
//       compatible = "qcom,i2c-msm-v2";
//       reg = <0xf9924000 0x1000>;
//       interrupts = <0 96 0>;
//       qcom,clk-freq-out = <100000>;
//   };
//
// arch/arm64/boot/dts/mmo/common/audio.dtsi enables that node and adds:
//
//   tas2552@40 {
//       compatible = "ti,tas2552";
//       reg = <0x40>;
//       ti,enable-gpio = <&pm8994_gpios 12 0>;
//       ti,pga-gain = <0x16>;
//   };
//
// The same file says the schematic labels TLMM GPIO 144 as the speaker
// enable. Production hardware uses PM8994 GPIO 12, and that GPIO starts
// low. Register offsets are include/linux/i2c/i2c-msm-v2.h, the same
// block the touch QUP uses. QUP_I2C_STATUS is 0x404. This rung reads the
// controller. It does not start a transfer, raise the enable, or write
// the PGA.
#ifndef NATIVE_SPEAKER_BUS_BOARD_H
#define NATIVE_SPEAKER_BUS_BOARD_H

namespace speaker {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kQupPhys = 0xF9924000u;
constexpr u32 kQupSize = 0x1000u;
constexpr u32 kQupIrq = 96u;
constexpr u32 kQupClockHz = 100000u;

constexpr u32 kTouchQupPhys = 0xF9923000u;

constexpr u32 kSpeakerAddress = 0x40u;
constexpr u32 kSpeakerEnableGpio = 12u;
constexpr u32 kSchematicEnableGpio = 144u;
constexpr u32 kSpeakerPga = 0x16u;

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
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kCompatible = "qcom,i2c-msm-v2";
constexpr const char *kSpeakerCompatible = "ti,tas2552";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

constexpr Rung kWrittenRung = Rung::Identity;

constexpr const char *rungName(Rung rung)
{
    switch (rung) {
    case Rung::None:     return "none";
    case Rung::Identity: return "identity";
    }
    return "unknown";
}

} // namespace speaker

#endif
