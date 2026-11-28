// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi names the arbiter qcom,spmi@fc4c0000.
// The reg list is the address. The unit address is not the core window.
//
//   spmi_bus: qcom,spmi@fc4c0000 {
//       compatible = "qcom,spmi-pmic-arb";
//       reg-names = "core", "intr", "cnfg";
//       reg = <0xfc4cf000 0x1000>,
//             <0xfc4cb000 0x1000>,
//             <0xfc4ca000 0x1000>;
//       interrupts = <0 190 0>;
//   };
//
// drivers/spmi/spmi-pmic-arb.c reads PMIC_ARB_VERSION at offset 0 of the
// core window. PMIC_ARB_V2_MIN is 0x20010000. That read does not write a
// command. This node does not declare the obsrvr or chnls windows a
// command would use, so this rung does not add them.
//
// msm-pmi8994.dtsi puts the fuel gauge on SPMI slave 2. qcom,fg-soc is
// peripheral 0x4000 and qcom,fg-batt is peripheral 0x4100. Those are SPMI
// addresses, not offsets in the core window. msm8992-chi.dtsi points
// pmi8994_fg at battery/microsoft_bvt5e_3000mah.dtsi. The 3340 mAh file in
// the same directory is not the profile that include selects.
#ifndef NATIVE_SPMI_BOARD_H
#define NATIVE_SPMI_BOARD_H

namespace spmi {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xFC4CF000u;
constexpr u32 kCoreSize = 0x1000u;
constexpr u32 kIntrPhys = 0xFC4CB000u;
constexpr u32 kIntrSize = 0x1000u;
constexpr u32 kCnfgPhys = 0xFC4CA000u;
constexpr u32 kCnfgSize = 0x1000u;
constexpr u32 kSpmiIrq = 190u;

constexpr u32 kRegVersion = 0x0u;
constexpr u32 kVersionV2Min = 0x20010000u;
constexpr u32 kEmptyRegister = 0xffffffffu;

// Named so a later rung can find them. This rung does not read them.
constexpr u32 kPmiSid = 2u;
constexpr u32 kFgSocPeriph = 0x4000u;
constexpr u32 kFgBattPeriph = 0x4100u;
constexpr u32 kBattProfileMah = 3000u;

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

} // namespace spmi

#endif
