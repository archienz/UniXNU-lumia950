// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   usb3: ssusb@f9200000 {
//       compatible = "qcom,dwc-usb3-msm";
//       reg = <0xf9200000 0xfc000>,
//             <0xfd4ab000 0x4>;
//       interrupts = <0 133 0>, <0 180 0>;
//       dwc3@f9200000 {
//           compatible = "synopsys,dwc3";
//           reg = <0xf9200000 0xfc000>;
//           interrupt-parent = <&intc>;
//           interrupts = <0 131 0>;
//       };
//   };
//
// The parent is status = "disabled" in that file. msm8992-chi.dtsi sets
// &usb3 status = "ok", and the child maximum-speed = "high-speed" with
// no-set-vbus-power. The same file sets qcom,hsphy-init-host to
// 0x00D191A4 and qcom,hsphy-init to 0x00D1D9A4. Those words program the
// PHY. This rung does not write them, and it does not set VBUS.
//
// drivers/usb/dwc3/core.h puts GSNPSID at 0xc120, counted from the xHCI
// space at the start of the device-tree window. The high half must be
// 0x55330000 ("U3"). The low half is the revision only when that matches.
// dwc3_core_init reads that word and then calls dwc3_core_reset and writes
// DCTL soft reset. This rung stops after the read.
//
// drivers/usb/dwc3/io.h dwc3_readl subtracts DWC3_GLOBALS_REGS_START
// (0xc100). dwc3_probe ioremaps from the device-tree base plus 0xc100, so
// the Linux helper's addend for GSNPSID is 0x20. This driver maps the
// device-tree window, so the read offset stays 0xc120.
//
// The 4-byte parent window at 0xfd4ab000 is not mapped. The wrapper
// interrupts 133 and 180 are not this node's interrupt.
#ifndef NATIVE_DWC3_BOARD_H
#define NATIVE_DWC3_BOARD_H

namespace dwc3 {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xF9200000u;
constexpr u32 kCoreSize = 0xFC000u;
constexpr u32 kCoreIrq = 131u;

constexpr u32 kScratchPhys = 0xFD4AB000u;
constexpr u32 kScratchSize = 4u;
constexpr u32 kWrapperIrq0 = 133u;
constexpr u32 kWrapperIrq1 = 180u;

constexpr u32 kRegGsnpsid = 0xC120u;
constexpr u32 kGlobalsStart = 0xC100u;
constexpr u32 kSnpsIdMask = 0xFFFF0000u;
constexpr u32 kSnpsIdValue = 0x55330000u;
constexpr u32 kRevisionMask = 0x0000FFFFu;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr u32 kHsphyInitHost = 0x00D191A4u;
constexpr u32 kHsphyInit = 0x00D1D9A4u;
constexpr bool kNoSetVbusPower = true;
constexpr const char *kMaximumSpeed = "high-speed";
constexpr const char *kCompatible = "synopsys,dwc3";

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

} // namespace dwc3

#endif
