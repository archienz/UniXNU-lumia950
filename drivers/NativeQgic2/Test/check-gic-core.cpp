// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeQgic2
//       drivers/NativeQgic2/Test/check-gic-core.cpp
//       drivers/NativeQgic2/GicCore.cpp -o build/check-gic-core
//   ./build/check-gic-core
#include <cstdio>
#include <cstring>

#include "GicCore.h"

using qgic2::u32;

static int checks = 0;
static int failures = 0;

static void expect(bool condition, const char *what)
{
    ++checks;
    if (condition) {
        std::printf("ok   %s\n", what);
    } else {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

static u32 linesOf(u32 word)
{
    u32 lines = 0;
    if (!qgic2::irqLines(word, &lines)) {
        return 0xffffffffu;
    }
    return lines;
}

int main()
{
    expect(qgic2::registerInWindow(qgic2::kRegTyper), "the type word is inside the distributor");
    expect(qgic2::kRegTyper == 0x4u, "GIC_DIST_CTR is offset 0x4");
    expect(qgic2::kRegTyper + 4u <= qgic2::kDistSize, "the window covers the type word");
    expect(4u < qgic2::kRegTyper + 4u, "a 4-byte window does not cover the type word");
    expect(!qgic2::registerInWindow(qgic2::kDistSize), "the end of the window is not a register");
    expect(!qgic2::registerInWindow(1u), "an unaligned offset is refused");
    expect(qgic2::registerInWindow(qgic2::kRegDistCtrl)
               && qgic2::kRegDistCtrl == 0u
               && qgic2::kRegDistCtrl != qgic2::kRegTyper,
           "GIC_DIST_CTRL is offset 0 and is not the type word");
    expect(qgic2::kDistCtrlDisable == 0u,
           "Linux writes 0 to GIC_DIST_CTRL and this rung does not");
    expect(qgic2::kGicdCtlrEnable == (1u << 0),
           "the distributor enables at bit 0 of GICD_CTLR when security extensions are absent");
    expect(qgic2::kGicdCtlrEnableGrp1 == (1u << 1),
           "the distributor enables Group 1 at bit 1 of GICD_CTLR");

    expect(!qgic2::windowAnswers(qgic2::kEmptyRegister), "all ones is an empty window");
    u32 ignored = 1u;
    expect(!qgic2::irqLines(qgic2::kEmptyRegister, &ignored) && ignored == 1u,
           "all ones does not publish a line count");
    expect(qgic2::windowAnswers(0u), "zero is a value the window returned");
    expect(linesOf(0u) == 32u, "a zero type word is 32 lines");
    expect(linesOf(1u) == 64u, "ITLinesNumber 1 is 64 lines");
    expect(qgic2::itLinesField(0x120u) == 0u && linesOf(0x120u) == 32u,
           "the low 5 bits are the field and the high bits are not");
    expect(linesOf(0x1fu) == 1020u, "ITLinesNumber 0x1f is capped at 1020 lines");

    expect(qgic2::kDistPhys == 0xF9000000u && qgic2::kDistSize == 0x1000u,
           "the distributor is 0xf9000000/0x1000");
    expect(qgic2::kCpuPhys == 0xF9002000u && qgic2::kCpuPhys != qgic2::kDistPhys,
           "the CPU interface is a different window");
    expect(qgic2::kRegCpuCtrl == 0u, "GIC_CPU_CTRL is offset 0 of the CPU interface");
    expect(qgic2::kGiccCtlrEnable == (1u << 0),
           "the secure CPU interface enables at bit 0 of GICC_CTLR");
    expect(qgic2::kGiccCtlrEnableGrp1 == (1u << 1),
           "the non-secure CPU interface enables Group 1 at bit 1 of GICC_CTLR");
    expect(qgic2::nonSecureCpuEnable() == qgic2::kGiccCtlrEnableGrp1
               && (qgic2::nonSecureCpuEnable() & qgic2::kGiccCtlrEnable) == 0u,
           "the non-secure CPU-interface enable word is Group 1 and does not include the secure enable");
    expect(qgic2::kRegGiccPmr == 0x4u,
           "GICC_PMR is offset 0x4 and is not written");
    expect(qgic2::kGiccPriorityMask == 0xffu,
           "the v2 priority mask is 0xff and is not written");
    expect(qgic2::kRegGiccBpr == 0x8u,
           "GICC_BPR is offset 0x8 and is not written");
    expect(qgic2::kGiccBinaryPoint == 0u,
           "the v2 binary point is 0 and is not written");
    expect(qgic2::kRegCpuIidr == 0xFCu && qgic2::registerInWindow(qgic2::kRegCpuIidr),
           "GICC_IIDR is offset 0xfc inside the CPU interface");
    expect(qgic2::cpuIidrIsV2(2u << 16), "architecture field 2 is a GICv2 CPU interface");
    expect(!qgic2::cpuIidrIsV2(1u << 16), "architecture field 1 is not a GICv2 CPU interface");
    expect(!qgic2::cpuIidrIsV2(qgic2::kEmptyRegister), "an empty CPU interface id is not v2");
    expect(std::strcmp(qgic2::kCompatible, "qcom,msm-qgic2") == 0,
           "the match string is qcom,msm-qgic2");
    expect(qgic2::kWrittenRung == qgic2::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
