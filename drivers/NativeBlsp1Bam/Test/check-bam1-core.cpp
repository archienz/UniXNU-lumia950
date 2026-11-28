// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeBlsp1Bam
//       drivers/NativeBlsp1Bam/Test/check-bam1-core.cpp
//       drivers/NativeBlsp1Bam/Bam1Core.cpp -o build/check-bam1-core
//   ./build/check-bam1-core
#include <cstdio>
#include <cstring>

#include "Bam1Core.h"

using blsp1bam::u32;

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
    expect(blsp1bam::registerInWindow(blsp1bam::kRegRevision),
           "the revision is inside the window");
    expect(blsp1bam::kRegRevision == 0x4u, "the NDP revision word is offset 0x4");
    expect(blsp1bam::kRegRevision + 4u <= blsp1bam::kCoreSize,
           "the window covers the revision word");
    expect(!blsp1bam::registerInSizedWindow(blsp1bam::kRegRevision, 4u),
           "a 4-byte window cannot cover the revision at offset 0x4");
    expect(blsp1bam::registerInSizedWindow(blsp1bam::kRegRevision, 8u),
           "an 8-byte window covers the revision at offset 0x4");
    expect(!blsp1bam::registerInWindow(blsp1bam::kCoreSize),
           "the end of the window is not a register");
    expect(!blsp1bam::registerInWindow(1u), "an unaligned offset is refused");
    expect(blsp1bam::registerInWindow(blsp1bam::kRegCtrl)
               && blsp1bam::kRegCtrl == 0u
               && blsp1bam::kRegCtrl != blsp1bam::kRegRevision,
           "CTRL is offset 0 and is not the revision");
    expect(blsp1bam::kSwRst == 1u && blsp1bam::kBamEn == 2u,
           "SW_RST is bit 0 and BAM_EN is bit 1 and this rung writes neither");
    expect(blsp1bam::registerInWindow(blsp1bam::kRegThreshold)
               && blsp1bam::kRegThreshold == 8u
               && blsp1bam::kRegThreshold != blsp1bam::kRegRevision,
           "the threshold is offset 0x8 and is not the revision");
    expect(blsp1bam::kSummingThreshold == 10u,
           "the summing threshold is 10 and this rung does not write it");
    expect(blsp1bam::registerInWindow(blsp1bam::kRegSwRevision)
               && blsp1bam::kRegSwRevision == 0x80u
               && blsp1bam::kRegSwRevision != blsp1bam::kRegRevision,
           "SW_REVISION is offset 0x80 and is not this read");
    expect(blsp1bam::kRegLegacyRevision == 0xF84u
               && blsp1bam::kRegLegacyRevision != blsp1bam::kRegRevision
               && blsp1bam::registerInWindow(blsp1bam::kRegLegacyRevision),
           "the legacy revision offset is 0xf84 and is not this read");

    expect(!blsp1bam::windowAnswers(blsp1bam::kEmptyRegister),
           "all ones is an empty window");
    expect(!blsp1bam::revisionAccepted(blsp1bam::kEmptyRegister),
           "all ones is not a revision");
    expect(blsp1bam::windowAnswers(0u), "zero is a value the window returned");
    expect(!blsp1bam::revisionAccepted(0u), "zero is not a revision");
    expect(!blsp1bam::revisionAccepted(1u), "revision 1 is below the minimum");
    expect(blsp1bam::revisionAccepted(2u), "revision 2 is accepted");
    expect(blsp1bam::revisionAccepted(0x2fu), "revision 0x2f is accepted");
    expect(!blsp1bam::revisionAccepted(0x30u), "revision 0x30 is above the maximum");
    expect(blsp1bam::revisionField(0x102u) == 2u && blsp1bam::revisionAccepted(0x102u),
           "the low 8 bits are the revision and the high bits are not");
    expect(blsp1bam::revisionField(0xffffff02u) == 2u
               && blsp1bam::revisionAccepted(0xffffff02u),
           "high bits do not make revision 2 empty");

    expect(blsp1bam::kCorePhys == 0xF9904000u && blsp1bam::kCoreSize == 0x19000u,
           "the BLSP1 window is 0xf9904000/0x19000");
    expect(blsp1bam::kCorePhys + blsp1bam::kCoreSize == 0xF991D000u,
           "the window ends at 0xf991d000");
    expect(blsp1bam::kBlsp2Phys == 0xF9944000u && blsp1bam::kBlsp2Phys != blsp1bam::kCorePhys
               && !blsp1bam::addressInWindow(blsp1bam::kBlsp2Phys),
           "BLSP2 is a different window");
    expect(blsp1bam::kCoreIrq == 238u && blsp1bam::kBlsp2Irq == 239u,
           "the BLSP1 interrupt is SPI 238");
    expect(!blsp1bam::addressInWindow(blsp1bam::kUartCorePhys),
           "the UART core at 0xf991e000 is outside this window");
    expect(!blsp1bam::addressInWindow(blsp1bam::kTouchQupPhys),
           "the touch QUP at 0xf9923000 is outside this window");
    expect(std::strcmp(blsp1bam::kNodeName, "qcom,sps-dma@f9904000") == 0,
           "the match string is the node name");
    expect(std::strlen(blsp1bam::kNodeName) >= 1 && std::strlen(blsp1bam::kNodeName) <= 31,
           "the node name fits the device-tree field");
    expect(std::strcmp(blsp1bam::kCompatible, "qcom,sps-dma") == 0,
           "the controller compatible is qcom,sps-dma");
    expect(std::strcmp(blsp1bam::kSpsCompatible, "qcom,msm_sps") == 0,
           "qcom,msm_sps selects the NDP map and has no window on this node");
    expect(blsp1bam::kWrittenRung == blsp1bam::Rung::Identity,
           "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
