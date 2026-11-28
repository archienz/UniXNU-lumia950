// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Numbers from archienz/android_kernel_mmo_msm8994 branch lineage-18.1-talkman.
// arch/arm/boot/dts/qcom/msm8992.dtsi:
//
//   qcrypto@fd440000 {
//       compatible = "qcom,qcrypto";
//       reg = <0xfd440000 0x20000>,
//             <0xfd444000 0x9000>;
//       reg-names = "crypto-base", "crypto-bam-base";
//       interrupts = <0 236 0>;
//       qcom,bam-pipe-pair = <2>;
//       qcom,ce-hw-instance = <1>;
//   };
//
// qcedev@fd440000 uses the same two windows. This tree emits one node.
// qseecom names HLOS instance 1 and a QSEE instance 0. Instance 0 has no
// register window in this file, so it is not mapped.
//
// drivers/crypto/msm/qcryptohw_50.h puts CRYPTO_VERSION_REG at 0x1A000.
// The major revision is bits 31-24 and must be 5. The minor is bits 23-16.
// The step is bits 15-0. Those fields are a revision only when the major
// is 5. qce50.c _probe_ce_engine reads the version, then CRYPTO_ENGINES_AVAIL
// at 0x1A108. qce_open enables the clock before that read and, after it,
// calls qce_init_ce_cfg_val and qce_sps_init. CRYPTO_GOPROC_REG is 0x1A120.
// This rung reads the version and the engines word. It does not enable the
// clock, write GOPROC, or program the BAM.
#ifndef NATIVE_QCE_BOARD_H
#define NATIVE_QCE_BOARD_H

namespace qce {

// The kernel compile uses -nostdinc. A hosted <cstdint> is not on that path.
typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

constexpr u32 kCorePhys = 0xFD440000u;
constexpr u32 kCoreSize = 0x20000u;
constexpr u32 kBamPhys = 0xFD444000u;
constexpr u32 kBamSize = 0x9000u;
constexpr u32 kCoreIrq = 236u;

constexpr u32 kRegVersion = 0x1A000u;
constexpr u32 kRegEngines = 0x1A108u;
constexpr u32 kRegGoproc = 0x1A120u;

constexpr u32 kMajorMask = 0xFF000000u;
constexpr u32 kMajorShift = 24u;
constexpr u32 kMinorMask = 0x00FF0000u;
constexpr u32 kMinorShift = 16u;
constexpr u32 kStepMask = 0x0000FFFFu;
constexpr u32 kCrypto5Major = 5u;
constexpr u32 kEmptyRegister = 0xffffffffu;

constexpr u32 kCeInstance = 1u;
constexpr u32 kBamPipePair = 2u;
constexpr u32 kQseeInstance = 0u;
constexpr const char *kCompatible = "qcom,qcrypto";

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

} // namespace qce

#endif
