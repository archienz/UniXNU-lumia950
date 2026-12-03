// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   intc: interrupt-controller@f9000000 {
//       compatible = "qcom,msm-qgic2";
//       reg = <0xf9000000 0x1000>,
//             <0xf9002000 0x1000>;
//   };
//
// include/linux/irqchip/arm-gic.h:
//   GIC_DIST_CTRL is 0x000. GIC_DIST_CTR is 0x004.
//   GIC_CPU_CTRL is 0x00 in the CPU-interface window.
//
// drivers/irqchip/irq-gic.c gic_init_bases reads GIC_DIST_CTR and keeps
// the low 5 bits. The line count is (field + 1) * 32, and a count above
// 1020 becomes 1020. gic_dist_init then writes 0 to GIC_DIST_CTRL.
// A zero type word is 32 lines. It is not an empty window.
//
// This rung maps the distributor and reads offset 0x4. It also maps the
// CPU interface and reads GICC_IIDR. It does not write GIC_DIST_CTRL.
// It does not write GIC_CPU_CTRL. The secure CPU-interface enable is bit 0
// of GICC_CTLR. That bit is recorded and not written. The non-secure Group 1
// enable is bit 1 of GICC_CTLR. That bit is recorded and not written. The
// non-secure CPU-interface enable word is that Group 1 bit and does not
// include the secure enable. That word is not written. The distributor
// enable when security extensions are absent is bit 0 of
// GICD_CTLR. That bit is recorded and not written. The distributor Group 1
// enable is bit 1 of GICD_CTLR. That bit is recorded and not written.
// The v2 init stores 0xff at GICC_PMR, offset 0x4. The offset and the
// value are recorded and not written. The v2 init stores 0 at GICC_BPR,
// offset 0x8. The offset and the value are recorded and not written.
#ifndef NATIVE_QGIC2_BOARD_H
#define NATIVE_QGIC2_BOARD_H

namespace qgic2 {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kDistPhys = 0xF9000000u;
constexpr u32 kDistSize = 0x1000u;
constexpr u32 kCpuPhys = 0xF9002000u;
constexpr u32 kCpuSize = 0x1000u;

constexpr u32 kRegDistCtrl = 0x0u;
// GICD_CTLR enable when security extensions are absent. Bit 0. Not written.
constexpr u32 kGicdCtlrEnable = 1u << 0;
// GICD_CTLR enable of Group 1. Distributor, not the CPU interface. Not written.
constexpr u32 kGicdCtlrEnableGrp1 = 1u << 1;
constexpr u32 kRegTyper = 0x4u;
constexpr u32 kRegCpuCtrl = 0x0u;
// GICC_CTLR secure CPU-interface enable. Bit 0. Not written.
constexpr u32 kGiccCtlrEnable = 1u << 0;
// GICC_CTLR enable of Group 1. Non-secure CPU interface. Not written.
constexpr u32 kGiccCtlrEnableGrp1 = 1u << 1;
// GICC_PMR. Offset 0x4 of the CPU interface. Not written.
constexpr u32 kRegGiccPmr = 0x4u;
// The value the v2 init stores at GICC_PMR. Not written.
constexpr u32 kGiccPriorityMask = 0xffu;
// GICC_BPR. Offset 0x8 of the CPU interface. Not written.
constexpr u32 kRegGiccBpr = 0x8u;
// The value the v2 init stores at GICC_BPR. Not written.
constexpr u32 kGiccBinaryPoint = 0u;
// GICC_IIDR. The architecture field is bits 19:16. 2 is GICv2.
constexpr u32 kRegCpuIidr = 0xFCu;
constexpr u32 kCpuArchShift = 16u;
constexpr u32 kCpuArchMask = 0xFu;
constexpr u32 kCpuArchV2 = 2u;

constexpr u32 kItLinesMask = 0x1fu;
constexpr u32 kLinesPerField = 32u;
constexpr u32 kMaxIrqs = 1020u;
constexpr u32 kDistCtrlDisable = 0u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kCompatible = "qcom,msm-qgic2";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

// The type read is the only rung this driver runs.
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

} // namespace qgic2

#endif
