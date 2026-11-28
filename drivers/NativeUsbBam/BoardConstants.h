// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   qcom,usbbam@f9304000 {
//       compatible = "qcom,usb-bam-msm";
//       reg = <0xf9304000 0x9000>;
//       reg-names = "ssusb";
//       interrupts = <0 132 0>;
//       qcom,disable-clk-gating;
//       qcom,usb-bam-override-threshold = <0x4001>;
//   };
//
// qcom,msm_sps has no register window. drivers/platform/msm/sps/sps.c
// matches that compatible to SPS_BAM_NDP. drivers/platform/msm/sps/bam.c
// NDP map: CTRL is offset 0, REVISION is offset 0x4, DESC_CNT_TRSHLD is
// offset 0x8, SW_REVISION is offset 0x80. The legacy map puts REVISION
// at 0xf84 and is not this read. BAM_REVISION is the low 8 bits.
// BAM_MIN_VERSION is 2. BAM_MAX_VERSION is 0x2f.
//
// usb_bam_probe registers the BAM and does not set
// SPS_BAM_OPT_ENABLE_AT_BOOT, so probe itself does not touch the window.
// The pipes set qcom,reset-bam-on-connect. The first connect calls
// sps_device_reset. The BAM is not enabled yet, so that reset calls
// sps_bam_enable, and bam_init reads REVISION first. It then writes CTRL
// and writes the override threshold 0x4001 to DESC_CNT_TRSHLD.
// qcom,disable-clk-gating sets SPS_BAM_NO_LOCAL_CLK_GATING, which is a
// CTRL field write after that read. reg-names "ssusb" is DWC3_CTRL, so
// qcom,ignore-core-reset-ack is not applied on this node.
//
// This rung maps 0xf9304000/0x9000 and reads offset 0x4. It does not
// write CTRL. It does not write offset 0x8. It does not read offset 0x80
// or the legacy offset 0xf84. The DBM at 0xf92f8000, the DWC3 window at
// 0xf9200000, and BLSP1 at 0xf9904000 are not this node.
#ifndef NATIVE_USB_BAM_BOARD_H
#define NATIVE_USB_BAM_BOARD_H

namespace usbbam {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xF9304000u;
constexpr u32 kCoreSize = 0x9000u;
constexpr u32 kCoreIrq = 132u;

constexpr u32 kDbmPhys = 0xF92F8000u;
constexpr u32 kDwc3Phys = 0xF9200000u;
constexpr u32 kDwc3Size = 0xFC000u;
constexpr u32 kBlsp1Phys = 0xF9904000u;
constexpr u32 kHsusbPhys = 0xF9A55000u;

constexpr u32 kRegCtrl = 0x0u;
constexpr u32 kRegRevision = 0x4u;
constexpr u32 kRegThreshold = 0x8u;
constexpr u32 kRegSwRevision = 0x80u;
constexpr u32 kRegLegacyRevision = 0xF84u;

constexpr u32 kRevisionMask = 0xffu;
constexpr u32 kRevisionMin = 2u;
constexpr u32 kRevisionMax = 0x2fu;
constexpr u32 kSwRst = 0x1u;
constexpr u32 kBamEn = 0x2u;
constexpr u32 kOverrideThreshold = 0x4001u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kNodeName = "qcom,usbbam@f9304000";
constexpr const char *kCompatible = "qcom,usb-bam-msm";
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

} // namespace usbbam

#endif
