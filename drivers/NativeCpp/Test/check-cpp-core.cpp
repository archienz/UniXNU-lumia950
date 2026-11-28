// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeCpp
//       drivers/NativeCpp/Test/check-cpp-core.cpp
//       drivers/NativeCpp/CppCore.cpp -o build/check-cpp-core
//   ./build/check-cpp-core
#include <cstdio>
#include <cstring>

#include "CppCore.h"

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
    cpp::u32 version = 99u;

    expect(cpp::registerInWindow(cpp::kRegVersion), "the version word is inside the hardware window");
    expect(cpp::kRegVersion == 0u, "the version word is offset 0");
    expect(cpp::kRegVersion + 4u <= cpp::kHwSize, "the hardware window covers the version word");
    expect(!cpp::registerInWindow(cpp::kHwSize), "the end of the hardware window is not a register");
    expect(!cpp::registerInWindow(1u), "an unaligned offset is refused");
    expect(cpp::registerInWindow(cpp::kRegCaps) && cpp::kRegCaps == 4u
               && cpp::kRegCaps != cpp::kRegVersion,
           "the caps word is offset 4 and is not this read");

    expect(!cpp::windowAnswers(cpp::kEmptyRegister), "all ones is an empty window");
    expect(!cpp::versionWord(cpp::kEmptyRegister, &version), "all ones is not a version");
    expect(!cpp::versionWord(0u, 0), "a null version pointer is refused");
    expect(cpp::windowAnswers(0u), "zero is a value the window returned");
    expect(cpp::versionWord(0u, &version) && version == 0u && !cpp::versionKnown(version),
           "a zero word is not a published version");

    expect(cpp::versionWord(cpp::kCpp110, &version) && version == 0x10010000u
               && cpp::versionKnown(version),
           "0x10010000 is CPP 1.1.0");
    expect(cpp::versionWord(cpp::kCpp111, &version) && version == 0x10010001u
               && cpp::versionKnown(version),
           "0x10010001 is CPP 1.1.1");
    expect(cpp::versionWord(cpp::kCpp200, &version) && version == 0x20000000u
               && cpp::versionKnown(version),
           "0x20000000 is CPP 2.0.0");
    expect(cpp::versionWord(cpp::kCpp400, &version) && version == 0x40000000u
               && cpp::versionKnown(version),
           "0x40000000 is CPP 4.0.0");
    expect(cpp::versionWord(cpp::kCpp410, &version) && version == 0x40010000u
               && cpp::versionKnown(version) && version != cpp::kCpp400,
           "0x40010000 stays CPP 4.1.0");
    expect(cpp::versionWord(cpp::kCpp500, &version) && version == 0x50000000u
               && cpp::versionKnown(version),
           "0x50000000 is CPP 5.0.0");
    expect(cpp::versionWord(cpp::kCpp510, &version) && version == 0x50010000u
               && cpp::versionKnown(version),
           "0x50010000 is CPP 5.1.0");
    expect(cpp::versionWord(0x10020000u, &version) && !cpp::versionKnown(version),
           "firmware id 0x10020000 is not a hardware version");
    expect(cpp::versionWord(cpp::kVbif230, &version) && version == 0x20030000u
               && !cpp::versionKnown(version),
           "VBIF 2.3.0 is not a hardware version");
    expect(!cpp::versionKnown(cpp::kEmptyRegister), "all ones is not a published version");

    expect(cpp::kHwPhys == 0xFDA18000u && cpp::kHwSize == 0x8u && cpp::kHwIndex == 2u,
           "the version window is index 2 at 0xfda18000/0x8");
    expect(cpp::kMicroPhys == 0xFDA04000u && cpp::kMicroSize == 0x100u
               && cpp::kMicroPhys != cpp::kHwPhys,
           "the micro window is 0xfda04000/0x100 and is not mapped");
    expect(cpp::kVbifPhys == 0xFDA80000u && cpp::kVbifSize == 0x200u
               && cpp::kVbifPhys != cpp::kHwPhys,
           "the VBIF window is 0xfda80000/0x200 and is not mapped");
    expect(cpp::kRegMicroIrqMask == 0xCu && cpp::kRegMicroIrqClear == 0x8u
               && cpp::kRegMicroTail == 0xF0u && cpp::kRegVbifWrite == 0x4u,
           "the micro writes and the VBIF write are not this read");
    expect(std::strcmp(cpp::kMatch, "qcom,cpp@fda04000") == 0,
           "the match string is the node name");
    expect(std::strcmp(cpp::kCompatible, "qcom,cpp") == 0,
           "the compatible is qcom,cpp");
    expect(cpp::kInterrupt == 49u && cpp::kCellIndex == 0u,
           "the node claims SPI 49 and cell 0");
    expect(cpp::kWrittenRung == cpp::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
