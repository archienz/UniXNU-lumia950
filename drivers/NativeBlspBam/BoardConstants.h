// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   qcom,sps {
//       compatible = "qcom,msm_sps";
//       qcom,pipe-attr-ee;
//   };
//
//   dma_blsp2: qcom,sps-dma@f9944000 {
//       compatible = "qcom,sps-dma";
//       reg = <0xf9944000 0x19000>;
//       interrupts = <0 239 0>;
//       qcom,summing-threshold = <10>;
//   };
//
// qcom,msm_sps has no register window. drivers/platform/msm/sps/sps.c
// matches that compatible to SPS_BAM_NDP. drivers/platform/msm/sps/bam.c
// puts the NDP REVISION at offset 0x4 and CTRL at offset 0.
// DESC_CNT_TRSHLD is offset 0x8. SW_REVISION is offset 0x80.
// BAM_REVISION is the low 8 bits. BAM_MIN_VERSION is 2.
// BAM_MAX_VERSION is 0x2f. BAM_SW_RST is bit 0. BAM_EN is bit 1.
//
// bam_init reads REVISION first. It then writes CTRL SW_RST 1, SW_RST 0
// and BAM_EN 1, and writes the summing threshold to DESC_CNT_TRSHLD.
// drivers/dma/qcom-sps-dma.c copies qcom,summing-threshold into that path.
//
// This rung maps the BLSP2 window and reads offset 0x4. It does not write
// CTRL. It does not write offset 0x8. It does not read offset 0x80.
// dma_blsp1 at 0xf9904000 is the same compatible and is not this node.
// The UART core at 0xf995e000 is not this window.
#ifndef NATIVE_BLSP_BAM_BOARD_H
#define NATIVE_BLSP_BAM_BOARD_H

namespace blspbam {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xF9944000u;
constexpr u32 kCoreSize = 0x19000u;
constexpr u32 kCoreIrq = 239u;

constexpr u32 kBlsp1Phys = 0xF9904000u;
constexpr u32 kBlsp1Size = 0x19000u;
constexpr u32 kBlsp1Irq = 238u;

constexpr u32 kUartCorePhys = 0xF995E000u;
constexpr u32 kUartCoreSize = 0x1000u;

constexpr u32 kRegCtrl = 0x0u;
constexpr u32 kRegRevision = 0x4u;
constexpr u32 kRegThreshold = 0x8u;
constexpr u32 kRegSwRevision = 0x80u;

constexpr u32 kRevisionMask = 0xffu;
constexpr u32 kRevisionMin = 2u;
constexpr u32 kRevisionMax = 0x2fu;
constexpr u32 kSwRst = 0x1u;
constexpr u32 kBamEn = 0x2u;
constexpr u32 kSummingThreshold = 10u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kNodeName = "qcom,sps-dma@f9944000";
constexpr const char *kCompatible = "qcom,sps-dma";
constexpr const char *kSpsCompatible = "qcom,msm_sps";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

// The revision read is the only rung this driver runs.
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

} // namespace blspbam

#endif
