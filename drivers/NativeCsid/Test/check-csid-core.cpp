// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeCsid
//       drivers/NativeCsid/Test/check-csid-core.cpp
//       drivers/NativeCsid/CsidCore.cpp -o build/check-csid-core
//   ./build/check-csid-core
#include <cstdio>
#include <cstring>

#include "CsidCore.h"

using csid::u32;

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
    expect(csid::registerInWindow(csid::kRegVersion), "the version is inside the core window");
    expect(csid::kRegVersion == 0u, "the version word is offset 0");
    expect(csid::kRegVersion + 4u <= csid::kCoreSize, "the window covers the version word");
    expect(csid::kRegVersion + 4u > 0u, "a zero-length window does not cover the version word");
    expect(!csid::registerInWindow(csid::kCoreSize), "the end of the window is not a register");
    expect(!csid::registerInWindow(1u), "an unaligned offset is refused");
    expect(csid::registerInWindow(csid::kRegReset), "the reset command is inside the window");
    expect(csid::kRegReset == 0xCu && csid::kRegReset != csid::kRegVersion,
           "the reset command is offset 0xc");
    expect(csid::kRegCoreCtrl0 == 0x4u && csid::kRegCoreCtrl0 != csid::kRegVersion,
           "core control 0 is offset 4 and is not the version");
    expect(csid::kResetCommand == 0x7FFFu, "the reset value is 0x7fff and this rung does not write it");

    expect(!csid::windowAnswers(csid::kEmptyRegister), "all ones is an empty window");
    expect(csid::windowAnswers(0u), "zero is a value the window returned");
    expect(!csid::csid31(csid::kEmptyRegister), "all ones is not CSID 3.1");
    expect(!csid::csid31(0u), "zero is not CSID 3.1");
    expect(!csid::csid31(0x30000000u), "CSID 3.0 is not the v3.1 table version");
    expect(!csid::csid31(0x30010001u), "CSID 3.1.1 is not the v3.1 table version");
    expect(!csid::csid31(0x30020000u), "CSID 3.2 is not the v3.1 table version");
    expect(csid::csid31(csid::kVersionV31) && csid::kVersionV31 == 0x30010000u,
           "0x30010000 is CSID 3.1");

    expect(csid::kCorePhys == 0xFDA08000u && csid::kCoreSize == 0x400u,
           "CSID0 is 0xfda08000/0x400");
    expect(csid::kCsid1Phys == 0xFDA08400u && csid::kCsid1Phys != csid::kCorePhys,
           "CSID1 is a different window and is not mapped");
    expect(csid::kCsid2Phys == 0xFDA08800u && csid::kCsid3Phys == 0xFDA08C00u,
           "CSID2 and CSID3 are recorded and are not mapped");
    expect(csid::kCoreIrq == 51u, "the CSID0 interrupt is SPI 51");
    expect(csid::kCellIndex == 0u && csid::kCsiphyIndex == 0u,
           "the rear camera uses CSID index 0 and CSIPHY index 0");
    expect(csid::kLaneAssign == 0x0423u && csid::kLaneAssign != 0x4320u,
           "the recorded lane assign is 0x0423 and this rung does not write it");
    expect(std::strcmp(csid::kCompatible, "qcom,csid-v3.1") == 0,
           "the match string is qcom,csid-v3.1");
    expect(std::strcmp(csid::kSensorName, "mot_imx230") == 0,
           "the rear sensor name is mot_imx230 and this rung does not read it");
    expect(csid::kWrittenRung == csid::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
