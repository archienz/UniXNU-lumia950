// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   jtagfuse@fc4be024 {
//       compatible = "qcom,jtag-fuse";
//       reg = <0xfc4be024 0x8>;
//       reg-names = "fuse-base";
//   };
//
// drivers/soc/qcom/jtag-fuse.c, version qcom,jtag-fuse:
//   OEM_CONFIG0 is offset 0. OEM_CONFIG1 is offset 4.
//   ALL_DEBUG_DISABLE is bit 21 of OEM_CONFIG0.
//   APPS_DBGEN_DISABLE is bit 0 of OEM_CONFIG1.
//   APPS_NIDEN_DISABLE is bit 1. APPS_SPIDEN_DISABLE is bit 2.
//   APPS_SPNIDEN_DISABLE is bit 3. DAP_DEVICEEN_DISABLE is bit 8.
//
// msm_jtag_fuse_apps_access_disabled reads those two words. The file
// defines a write helper and does not call it. OEM_CONFIG2 is offset 8
// and is outside this 8-byte window. The v2 and v3 bit positions belong
// to other compatible strings.
//
// arm,coresight-fuse names the same address and is not this node.
//
// This rung maps the window and reads offsets 0 and 4. It does not
// write either word. It does not enable JTAG.
#ifndef NATIVE_JTAG_FUSE_BOARD_H
#define NATIVE_JTAG_FUSE_BOARD_H

namespace jtagfuse {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kFusePhys = 0xFC4BE024u;
constexpr u32 kFuseSize = 0x8u;

constexpr u32 kRegConfig0 = 0x0u;
constexpr u32 kRegConfig1 = 0x4u;
constexpr u32 kRegConfig2 = 0x8u;

constexpr u32 kAllDebugDisable = 1u << 21;
constexpr u32 kAppsDbgenDisable = 1u << 0;
constexpr u32 kAppsNidenDisable = 1u << 1;
constexpr u32 kAppsSpidenDisable = 1u << 2;
constexpr u32 kAppsSpnidenDisable = 1u << 3;
constexpr u32 kDapDeviceenDisable = 1u << 8;
constexpr u32 kConfig1DisableMask = kAppsDbgenDisable | kAppsNidenDisable
    | kAppsSpidenDisable | kAppsSpnidenDisable | kDapDeviceenDisable;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr const char *kCompatible = "qcom,jtag-fuse";

enum class Rung : u32 {
    None = 0,
    Identity = 1,
};

// The two config reads are the only rung this driver runs.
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

} // namespace jtagfuse

#endif
