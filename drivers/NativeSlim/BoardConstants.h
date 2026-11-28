// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   slim_msm: slim@fe12f000 {
//       cell-index = <1>;
//       compatible = "qcom,slim-ngd";
//       reg = <0xfe12f000 0x2C000>,
//             <0xfe104000 0x20000>;
//       reg-names = "slimbus_physical", "slimbus_bam_physical";
//       interrupts = <0 163 0>, <0 164 0>;
//       interrupt-names = "slimbus_irq", "slimbus_bam_irq";
//       qcom,apps-ch-pipes = <0x60000000>;
//       qcom,ea-pc = <0x110>;
//       tomtom_codec {
//           compatible = "qcom,tomtom-slim-pgd";
//           qcom,cdc-reset-gpio = <&msm_gpio 68 0>;
//           qcom,cdc-variant = "WCD9330";
//       };
//   };
//
// drivers/slimbus/slim-msm-ngd.c ngd_slim_power_up reads one word at the
// base of slimbus_physical. The comment there says the version is in the
// high 16 bits. COMP_CFG_V1 in slim-msm.h is offset 0. COMP_CFG_V2 is
// offset 4, and this read is not that register. A high half of 0 is not
// cached. A non-zero high half selects the V2 NGD block:
//   cell-index odd:  V1 0x800, V2 0x1000
//   cell-index even: V1 0xA00, V2 0x2000
// The same function then reads NGD_STATUS and writes NGD_CFG. This rung
// stops after the version word. It does not vote QMI power.
//
// common/audio.dtsi on the talkman branch says the loudspeaker is a
// TAS2553, register-compatible with ti,tas2552, at address 0x40 on
// i2c@f9924000. PM8994 GPIO 12 enables that amplifier. This driver does
// not open that bus and does not raise that GPIO.
#ifndef NATIVE_SLIM_BOARD_H
#define NATIVE_SLIM_BOARD_H

namespace slim {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xFE12F000u;
constexpr u32 kCoreSize = 0x2C000u;
constexpr u32 kBamPhys = 0xFE104000u;
constexpr u32 kBamSize = 0x20000u;
constexpr u32 kCoreIrq = 163u;
constexpr u32 kBamIrq = 164u;

constexpr u32 kRegVersion = 0u;
constexpr u32 kCompCfgV2 = 4u;
constexpr u32 kRegNgdStatus = 4u;
constexpr u32 kNgdCfgEnable = 1u;
constexpr u32 kGenerationShift = 16u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr u32 kNgdBaseV1Odd = 0x800u;
constexpr u32 kNgdBaseV2Odd = 0x1000u;
constexpr u32 kNgdBaseV1Even = 0xA00u;
constexpr u32 kNgdBaseV2Even = 0x2000u;

constexpr u32 kCellIndex = 1u;
constexpr u32 kAppsChannelPipes = 0x60000000u;
constexpr u32 kEnumerationProductCode = 0x110u;
constexpr u32 kCodecResetGpio = 68u;
constexpr const char *kCompatible = "qcom,slim-ngd";
constexpr const char *kCodecCompatible = "qcom,tomtom-slim-pgd";
constexpr const char *kCodecVariant = "WCD9330";

constexpr u32 kSpeakerBusPhys = 0xF9924000u;
constexpr u32 kSpeakerBusSize = 0x1000u;
constexpr u32 kSpeakerBusIrq = 96u;
constexpr u32 kSpeakerAddress = 0x40u;
constexpr u32 kSpeakerEnableGpio = 12u;
constexpr const char *kSpeakerCompatible = "ti,tas2552";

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

} // namespace slim

#endif
