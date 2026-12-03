// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Lumia 950 (MSM8992) board constants for the display path.
//
// Mainline Linux does not describe this SoC's display either: msm8994.dtsi has
// no mdss node, no dsi node and no mdp node. The values below come from
// Qualcomm's msm-3.10 device tree and register headers for the same SoC,
// published for the LG G4 (which carries an MSM8992 and this generation of
// MDSS):
//
//   LineageOS/android_kernel_lge_msm8992, branch lineage-15.1
//     arch/arm/boot/dts/qcom/msm8992-mdss.dtsi
//     arch/arm/boot/dts/qcom/msm-gdsc.dtsi
//     drivers/video/msm/mdss/dsi_host_v2.h
//     drivers/video/msm/mdss/mdss_mdp_hwio.h
//
//   mdss_mdp: qcom,mdss_mdp@fd900000 {
//       compatible = "qcom,mdss_mdp";
//       reg = <0xfd900000 0x90000>,          // mdp_phys
//             <0xfd9b0000 0x004d4>;          // vbif_phys
//       interrupts = <0 83 0>;               // GIC SPI 83
//       vdd-supply = <&gdsc_mdss>;
//       qcom,mdss-mdp-reg-offset = <0x00001000>;
//   };
//
//   mdss_dsi0: qcom,mdss_dsi@fd994000 {
//       reg = <0xfd994000 0x260>,            // dsi_ctrl
//             <0xfd994500 0x280>,            // dsi_phy
//             <0xfd994780 0x030>,            // dsi_phy_regulator
//             <0xfd828000 0x108>;            // mmss_misc_phys
//       gdsc-supply = <&gdsc_mdss>;
//       vdd-supply    = <&pm8994_l14>;       // 1.8 V
//       vddio-supply  = <&pm8994_l12>;       // 1.8 V
//       vdda-supply   = <&pm8994_l2>;        // 1.2 V
//       vcca-supply   = <&pm8994_l28>;       // 2.85 V
//       clocks = ... clk_mdss_byte0_clk, clk_mdss_pclk0_clk, clk_mdss_esc0_clk ...
//   };
//
//   gdsc_mdss: qcom,gdsc@fd8c2304 { reg = <0xfd8c2304 0x4>; };
//
// The GDSC's one readable state bit is PWR_ON (bit 31), the same bit the GPU's
// two OxiLi domains report, and the same bit drivers/clk/qcom/gdsc.c polls.
//
// What is deliberately NOT here:
//
//   * The DSI PHY's PLL register values. The PHY is a 28 nm block whose
//     programming (VCO, post-dividers, LDO, calibration) is a table of magic
//     numbers per link rate in Qualcomm's mdss_dsi_phy code. The Duke panel
//     file does carry a 12-byte qcom,mdss-dsi-panel-timings blob; that blob is
//     the lane-timing bytes, not the PLL table, and it is not copied here
//     until a rung exists that can program the PHY.
//   * The panel's DCS init sequence. It is short and it is in the same Duke
//     file (exit sleep, the unlock page, display on). Nothing in this driver
//     sends it. Copying it into a writer before the rails and the PHY exist
//     is how a panel gets a command it cannot clock in.
//
// Rung 1 only reads: the windows below are mapped, the domain is checked, and
// the version, enable and stream registers are logged. Nothing is written.
#ifndef NATIVE_MDSS_BOARD_CONSTANTS_H
#define NATIVE_MDSS_BOARD_CONSTANTS_H

#include "MdssTypes.h"

namespace mdss {

// MDP window, "mdp_phys" in the device tree node.
constexpr u64 kMdpPhys = 0xfd900000ULL;
constexpr u32 kMdpSize = 0x90000;

// The register block inside that window: qcom,mdss-mdp-reg-offset.
constexpr u32 kMdpRegisterOffset = 0x1000;

// VBIF, "vbif_phys": the bus interface the MDP fetches through.
constexpr u64 kVbifPhys = 0xfd9b0000ULL;
constexpr u32 kVbifSize = 0x4d4;

// DSI controller 0, one half of the Duke dual-DSI link.
constexpr u64 kDsi0Phys = 0xfd994000ULL;
constexpr u32 kDsi0Size = 0x260;

// DSI PHY for link 0. Rung 1 maps it and reads nothing: its registers are
// addressed by an encoding this repository does not have, and a wrong read in a
// PHY window is a wrong answer, not a harmless one.
constexpr u64 kDsiPhy0Phys = 0xfd994500ULL;
constexpr u32 kDsiPhy0Size = 0x280;

// DSI controller 1. msm8992-mdss.dtsi, mdss_dsi1@fd996000, and msm8992-chi.dtsi
// points that controller at dsi_duke_wqhd_dsi1_cmd. The phy regulator
// (0xfd994780) and mmss_misc (0xfd828000) in its reg list are the same blocks
// DSI0 names, so they are not mapped a second time. Its own byte, pixel, and
// escape clocks are clk_mdss_byte1_clk, clk_mdss_pclk1_clk, and
// clk_mdss_esc1_clk. clock-names calls the escape clock core_clk. Those
// clocks are recorded and not programmed.
constexpr u64 kDsi1Phys = 0xfd996000ULL;
constexpr u32 kDsi1Size = 0x260;

// DSI PHY for link 1. Mapped and not read, same as link 0. msm8992-mdss-pll.dtsi
// describes a PLL at 0xfd996300 whose window overlaps this one; that table is
// not copied here.
constexpr u64 kDsiPhy1Phys = 0xfd996500ULL;
constexpr u32 kDsiPhy1Size = 0x280;

// MMSS misc block, "mmss_misc_phys": the ULP clamp and PHY reset controls.
constexpr u64 kMmssMiscPhys = 0xfd828000ULL;
constexpr u32 kMmssMiscSize = 0x108;

// MMSS clock controller. The GPU's constants file already maps it for the OxiLi
// domains; the display's own domain lives in the same 64 KiB block, and the
// window is sized to reach it.
constexpr u64 kMmssPhys = 0xfd8c0000ULL;
constexpr u32 kMmssSize = 0x10000;
constexpr u32 kGdscrMdssOffset = 0x2304;   // gdsc_mdss

// drivers/clk/qcom/clock-mmss-8992.c (lineage-18.1-talkman). The branches the
// DSI nodes name, all inside this MMSS window. clock-local2.c treats bit 31 as
// the branch being off. This rung reads that bit and does not write bit 0.
constexpr u32 kCbcrMdssAhb = 0x2308;
constexpr u32 kCbcrMdssAxi = 0x2310;
constexpr u32 kCbcrMdssPclk0 = 0x2314;
constexpr u32 kCbcrMdssPclk1 = 0x2318;
constexpr u32 kCbcrMdssMdp = 0x231C;
constexpr u32 kCbcrMdssVsync = 0x2328;
constexpr u32 kCbcrMdssByte0 = 0x233C;
constexpr u32 kCbcrMdssByte1 = 0x2340;
constexpr u32 kCbcrMdssEsc0 = 0x2344;
constexpr u32 kCbcrMdssEsc1 = 0x2348;
constexpr u32 kCbcrMmssMiscAhb = 0x502C;
constexpr u32 kCbcrBranchOff = 1u << 31;

// clock-mmss-8992.c command roots for the same display clocks. clock-local2.c
// CMD_RCGR_ROOT_STATUS_BIT is bit 31 and means the root is off. AHB has no
// command root in that file. Bit 0 and bit 1 are writes. This rung only reads.
constexpr u32 kCmdRcgrMdp = 0x2040;
constexpr u32 kCmdRcgrPclk0 = 0x2000;
constexpr u32 kCmdRcgrPclk1 = 0x2020;
constexpr u32 kCmdRcgrVsync = 0x2080;
constexpr u32 kCmdRcgrByte0 = 0x2120;
constexpr u32 kCmdRcgrByte1 = 0x2140;
constexpr u32 kCmdRcgrEsc0 = 0x2160;
constexpr u32 kCmdRcgrEsc1 = 0x2180;
constexpr u32 kCmdRcgrAxi = 0x5040;
constexpr u32 kCmdRcgrRootStatus = 1u << 31;

// drivers/clk/qcom/gdsc.c: the domain is on when this bit reads 1.
constexpr u32 kGdscrPowerOn = 1u << 31;
constexpr u32 kGdscrSwCollapse = 1u << 0;
constexpr u32 kGdscrHwControl = 1u << 1;

// GIC SPI 83, the mdss_mdp interrupt of the device tree node. Nothing enables
// it in this rung; the number is here so the ADT node and the driver agree.
constexpr u32 kMdssIrq = 83;

// The panel this board has. The framebuffer geometry is the firmware's GOP
// mode, 1440x2560 (README.md, "Resolution and screenshots", and
// scripts/panel.py). The link geometry is one half of that, because the
// panel is dual-DSI: each controller scans 720x2560.
//
// Source, the tree that boots this phone's display:
//   archienz/android_kernel_mmo_msm8994, branch lineage-18.1-talkman
//     arch/arm64/boot/dts/mmo/msm8992-mmo-talkman.dts
//       model = "Microsoft Lumia 950"
//     arch/arm64/boot/dts/mmo/msm8992-chi.dtsi
//       &mdss_dsi0 pref panel = &dsi_duke_wqhd_dsi0_cmd
//       &mdss_dsi1 pref panel = &dsi_duke_wqhd_dsi1_cmd
//     arch/arm64/boot/dts/mmo/panels/dsi-panel-duke-wqhd-dualdsi-cmd.dtsi
//       both links: dsi_cmd_mode, 60 Hz, 720 x 2560, 24 bpp, 4 lanes,
//       h porch 76 / 32 / pulse 16, v porch 4 / 2 / pulse 2
//
// The same numbers are on DSI0 and DSI1. Sergej is the 950 XL's panel file
// and is not used by msm8992-mmo-talkman.dts.
constexpr u32 kPanelWidth = 1440;
constexpr u32 kPanelHeight = 2560;
constexpr u32 kPanelLinks = 2;
constexpr u32 kPanelLinkWidth = 720;
constexpr u32 kPanelRefreshHz = 60;
constexpr u32 kPanelBitsPerPixel = 24;
constexpr u32 kPanelLanes = 4;
constexpr u32 kLinkHSync = 16;
constexpr u32 kLinkHBackPorch = 32;
constexpr u32 kLinkHFrontPorch = 76;
constexpr u32 kLinkVSync = 2;
constexpr u32 kLinkVBackPorch = 2;
constexpr u32 kLinkVFrontPorch = 4;

// MDSS top-level and MDP registers (mdss_mdp_hwio.h). The first is relative to
// the MDSS base, the second to the MDSS base plus kMdpRegisterOffset.
constexpr u32 kRegMdssHwVersion = 0x0000;
constexpr u32 kRegMdpHwVersion = 0x0000;
constexpr u32 kRegMdpDispIntfSel = 0x0004;
constexpr u32 kRegMdpIntrStatus = 0x0014;

// Two DSI register maps exist in the msm8992 kernel, four bytes apart.
//
// dsi_host_v2.h is the MDP3 object (dsi-v2.o). CONFIG_FB_MSM_MDSS does not
// link it. Its DSI_CTRL is 0x0 and its DSI_VERSION is 0x1f0. Those names are
// kept below so a reader can see the header this file used to cite.
//
// The driver that lights this panel is drivers/video/msm/mdss/mdss_dsi_host.c,
// the mdss-dsi object. mdss_dsi_get_hw_revision reads the revision at offset
// 0. mdss_dsi_op_mode_config reads and writes the enable word at offset 4.
// mdss_dsi_mode_setup writes video timing at 0x24..0x38 and, for a command
// panel, the stream words at 0x58/0x5c and again at 0x60/0x64. The enable
// bits inside the word at offset 4 are the same three bits dsi_host_v2.h
// names at offset 0: DSI_EN, VIDEO, CMD. Command mode sets 0x05 (enable and
// CMD). Video mode sets 0x03 (enable and VIDEO).
constexpr u32 kRegDsiCtrl = 0x0000;
constexpr u32 kRegDsiStatus = 0x0004;
constexpr u32 kRegDsiVideoModeCtrl = 0x000c;
constexpr u32 kRegDsiVideoModeActiveH = 0x0020;
constexpr u32 kRegDsiVideoModeActiveV = 0x0024;
constexpr u32 kRegDsiVideoModeTotal = 0x0028;
constexpr u32 kRegDsiVideoModeHsync = 0x002c;
constexpr u32 kRegDsiVideoModeVsync = 0x0030;
constexpr u32 kRegDsiClkCtrl = 0x0118;
constexpr u32 kRegDsiClkStatus = 0x011c;
constexpr u32 kRegDsiVersion = 0x01f0;

// The map mdss_dsi_host.c programs. This is the one NativeMdss decodes.
constexpr u32 kRegDsiHwRev = 0x0000;
constexpr u32 kRegDsiCtrlHost = 0x0004;
constexpr u32 kRegDsiHostActiveH = 0x0024;
constexpr u32 kRegDsiHostActiveV = 0x0028;
constexpr u32 kRegDsiHostTotal = 0x002c;
constexpr u32 kRegDsiHostHsync = 0x0030;
constexpr u32 kRegDsiHostVsync = 0x0034;
constexpr u32 kRegDsiHostVsyncVpos = 0x0038;
constexpr u32 kRegDsiCmdStream0Ctrl = 0x0058;
constexpr u32 kRegDsiCmdStream0Total = 0x005c;
constexpr u32 kRegDsiCmdStream1Ctrl = 0x0060;
constexpr u32 kRegDsiCmdStream1Total = 0x0064;

// mdss_dsi_cmd.h: the long DCS write the command-mode stream sends, and the
// byte count mdss_dsi_mode_setup uses for DSI_CMD_DST_FORMAT_RGB888.
constexpr u32 kDsiLongWrite = 0x39;
constexpr u32 kDsiRgb888Bytes = 3;

// dsi_host_v2.h, and mdss_dsi_op_mode_config's word at offset 4: the three
// enable bits. The address differs between the two maps. The bits do not.
constexpr u32 kDsiCtrlEnable = 1u << 0;
constexpr u32 kDsiCtrlVideoMode = 1u << 1;
constexpr u32 kDsiCtrlCommandMode = 1u << 2;

} // namespace mdss

#endif // NATIVE_MDSS_BOARD_CONSTANTS_H
