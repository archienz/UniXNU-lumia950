// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeBlspBam
//       drivers/NativeBlspBam/Test/check-bam-core.cpp
//       drivers/NativeBlspBam/BamCore.cpp -o build/check-bam-core
//   ./build/check-bam-core
#include <cstdio>
#include <cstring>

#include "BamCore.h"

using blspbam::u32;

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

int main()
{
    expect(blspbam::registerInWindow(blspbam::kRegRevision),
           "the revision is inside the window");
    expect(blspbam::kRegRevision == 0x4u, "the revision word is offset 0x4");
    expect(blspbam::kRegRevision + 4u <= blspbam::kCoreSize,
           "the window covers the revision word");
    expect(blspbam::kRegRevision + 4u > 4u,
           "a 4-byte window does not cover the revision word");
    expect(!blspbam::registerInWindow(blspbam::kCoreSize),
           "the end of the window is not a register");
    expect(!blspbam::registerInWindow(1u), "an unaligned offset is refused");
    expect(blspbam::registerInWindow(blspbam::kRegCtrl)
               && blspbam::kRegCtrl == 0u
               && blspbam::kRegCtrl != blspbam::kRegRevision,
           "CTRL is offset 0 and is not the revision");
    expect(blspbam::kSwRst == 1u && blspbam::kBamEn == 2u,
           "SW_RST is bit 0 and BAM_EN is bit 1 and this rung writes neither");
    expect(blspbam::registerInWindow(blspbam::kRegThreshold)
               && blspbam::kRegThreshold == 8u
               && blspbam::kRegThreshold != blspbam::kRegRevision,
           "the threshold is offset 0x8 and is not the revision");
    expect(blspbam::kSummingThreshold == 10u,
           "the summing threshold is 10 and this rung does not write it");
    expect(blspbam::registerInWindow(blspbam::kRegSwRevision)
               && blspbam::kRegSwRevision == 0x80u
               && blspbam::kRegSwRevision != blspbam::kRegRevision,
           "SW_REVISION is offset 0x80 and is not this read");

    expect(!blspbam::windowAnswers(blspbam::kEmptyRegister),
           "all ones is an empty window");
    expect(!blspbam::revisionAccepted(blspbam::kEmptyRegister),
           "all ones is not a revision");
    expect(blspbam::windowAnswers(0u), "zero is a value the window returned");
    expect(!blspbam::revisionAccepted(0u), "zero is not a revision");
    expect(!blspbam::revisionAccepted(1u), "revision 1 is below the minimum");
    expect(blspbam::revisionAccepted(2u), "revision 2 is accepted");
    expect(blspbam::revisionAccepted(0x2fu), "revision 0x2f is accepted");
    expect(!blspbam::revisionAccepted(0x30u), "revision 0x30 is above the maximum");
    expect(blspbam::revisionField(0x102u) == 2u && blspbam::revisionAccepted(0x102u),
           "the low 8 bits are the revision and the high bits are not");

    expect(blspbam::kCorePhys == 0xF9944000u && blspbam::kCoreSize == 0x19000u,
           "the BLSP2 window is 0xf9944000/0x19000");
    expect(blspbam::kBlsp1Phys == 0xF9904000u && blspbam::kBlsp1Phys != blspbam::kCorePhys,
           "BLSP1 is a different window");
    expect(blspbam::kCoreIrq == 239u && blspbam::kBlsp1Irq == 238u,
           "the BLSP2 interrupt is SPI 239");
    expect(std::strcmp(blspbam::kNodeName, "qcom,sps-dma@f9944000") == 0,
           "the match string is the node name");
    expect(std::strcmp(blspbam::kCompatible, "qcom,sps-dma") == 0,
           "the controller compatible is qcom,sps-dma");
    expect(std::strcmp(blspbam::kSpsCompatible, "qcom,msm_sps") == 0,
           "qcom,msm_sps selects the NDP map and has no window on this node");
    expect(blspbam::kUartCorePhys == 0xF995E000u
               && blspbam::kUartCorePhys != blspbam::kCorePhys,
           "the UART core is not this window");
    expect(blspbam::kWrittenRung == blspbam::Rung::Identity,
           "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
