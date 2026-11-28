// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeUsbBam
//       drivers/NativeUsbBam/Test/check-usb-bam-core.cpp
//       drivers/NativeUsbBam/UsbBamCore.cpp -o build/check-usb-bam-core
//   ./build/check-usb-bam-core
#include <cstdio>
#include <cstring>

#include "UsbBamCore.h"

using usbbam::u32;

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
    expect(usbbam::registerInWindow(usbbam::kRegRevision),
           "the revision is inside the window");
    expect(usbbam::kRegRevision == 0x4u, "the NDP revision word is offset 0x4");
    expect(usbbam::kRegRevision + 4u <= usbbam::kCoreSize,
           "the window covers the revision word");
    expect(!usbbam::registerInSizedWindow(usbbam::kRegRevision, 4u),
           "a 4-byte window cannot cover the revision at offset 0x4");
    expect(usbbam::registerInSizedWindow(usbbam::kRegRevision, 8u),
           "an 8-byte window covers the revision at offset 0x4");
    expect(!usbbam::registerInWindow(usbbam::kCoreSize),
           "the end of the window is not a register");
    expect(!usbbam::registerInWindow(1u), "an unaligned offset is refused");
    expect(usbbam::registerInWindow(usbbam::kRegCtrl)
               && usbbam::kRegCtrl == 0u
               && usbbam::kRegCtrl != usbbam::kRegRevision,
           "CTRL is offset 0 and is not the revision");
    expect(usbbam::kSwRst == 1u && usbbam::kBamEn == 2u,
           "SW_RST is bit 0 and BAM_EN is bit 1 and this rung writes neither");
    expect(usbbam::registerInWindow(usbbam::kRegThreshold)
               && usbbam::kRegThreshold == 8u
               && usbbam::kRegThreshold != usbbam::kRegRevision,
           "the threshold is offset 0x8 and is not the revision");
    expect(usbbam::kOverrideThreshold == 0x4001u,
           "the override threshold is 0x4001 and this rung does not write it");
    expect(usbbam::registerInWindow(usbbam::kRegSwRevision)
               && usbbam::kRegSwRevision == 0x80u
               && usbbam::kRegSwRevision != usbbam::kRegRevision,
           "SW_REVISION is offset 0x80 and is not this read");
    expect(usbbam::kRegLegacyRevision == 0xF84u
               && usbbam::kRegLegacyRevision != usbbam::kRegRevision
               && usbbam::registerInWindow(usbbam::kRegLegacyRevision),
           "the legacy revision offset is 0xf84 and is not this read");

    expect(!usbbam::windowAnswers(usbbam::kEmptyRegister),
           "all ones is an empty window");
    expect(!usbbam::revisionAccepted(usbbam::kEmptyRegister),
           "all ones is not a revision");
    expect(usbbam::windowAnswers(0u), "zero is a value the window returned");
    expect(!usbbam::revisionAccepted(0u), "zero is not a revision");
    expect(!usbbam::revisionAccepted(1u), "revision 1 is below the minimum");
    expect(usbbam::revisionAccepted(2u), "revision 2 is accepted");
    expect(usbbam::revisionAccepted(0x2fu), "revision 0x2f is accepted");
    expect(!usbbam::revisionAccepted(0x30u), "revision 0x30 is above the maximum");
    expect(usbbam::revisionField(0x102u) == 2u && usbbam::revisionAccepted(0x102u),
           "the low 8 bits are the revision and the high bits are not");
    expect(usbbam::revisionField(0xffffff02u) == 2u
               && usbbam::revisionAccepted(0xffffff02u),
           "high bits do not make revision 2 empty");

    expect(usbbam::kCorePhys == 0xF9304000u && usbbam::kCoreSize == 0x9000u,
           "the USB BAM window is 0xf9304000/0x9000");
    expect(usbbam::kCorePhys + usbbam::kCoreSize == 0xF930D000u,
           "the window ends at 0xf930d000");
    expect(!usbbam::addressInWindow(usbbam::kDbmPhys),
           "the DBM at 0xf92f8000 is outside this window");
    expect(!usbbam::addressInWindow(usbbam::kDwc3Phys)
               && !usbbam::addressInWindow(usbbam::kDwc3Phys + usbbam::kDwc3Size - 1u),
           "the DWC3 window is outside this window");
    expect(usbbam::kBlsp1Phys == 0xF9904000u && !usbbam::addressInWindow(usbbam::kBlsp1Phys),
           "BLSP1 is a different window");
    expect(!usbbam::addressInWindow(usbbam::kHsusbPhys),
           "the HSUSB core at 0xf9a55000 is outside this window");
    expect(usbbam::kCoreIrq == 132u, "the USB BAM interrupt is SPI 132");
    expect(std::strcmp(usbbam::kNodeName, "qcom,usbbam@f9304000") == 0,
           "the match string is the node name");
    expect(std::strlen(usbbam::kNodeName) >= 1 && std::strlen(usbbam::kNodeName) <= 31,
           "the node name fits the device-tree field");
    expect(std::strcmp(usbbam::kCompatible, "qcom,usb-bam-msm") == 0,
           "the controller compatible is qcom,usb-bam-msm");
    expect(std::strcmp(usbbam::kSpsCompatible, "qcom,msm_sps") == 0,
           "qcom,msm_sps selects the NDP map and has no window on this node");
    expect(usbbam::kWrittenRung == usbbam::Rung::Identity,
           "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
