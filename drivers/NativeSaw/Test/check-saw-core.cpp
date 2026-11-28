// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSaw
//       drivers/NativeSaw/Test/check-saw-core.cpp
//       drivers/NativeSaw/SawCore.cpp -o build/check-saw-core
//   ./build/check-saw-core
#include <cstdio>
#include <cstring>

#include "SawCore.h"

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
    saw::u32 major = 99u;
    saw::u32 minor = 99u;

    expect(saw::registerInWindow(saw::kRegVersion), "the version word is inside the CCI window");
    expect(saw::kRegVersion == 0xFD0u, "the version word is offset 0xFD0");
    expect(saw::kRegVersion + 4u <= saw::kCciSize, "the window covers the version word");
    expect(!saw::registerInWindow(saw::kCciSize), "the end of the window is not a register");
    expect(!saw::registerInWindow(1u), "an unaligned offset is refused");
    expect(saw::registerInWindow(saw::kRegSpmCtl) && saw::kRegSpmCtl == 0x30u
               && saw::kRegSpmCtl != saw::kRegVersion,
           "SPM_CTL is offset 0x30 and is not this read");

    expect(!saw::windowAnswers(saw::kEmptyRegister), "all ones is an empty window");
    expect(!saw::versionFields(saw::kEmptyRegister, &major, &minor),
           "all ones is not a version");
    expect(!saw::versionFields(0u, 0, &minor), "a null major pointer is refused");
    expect(!saw::versionFields(0u, &major, 0), "a null minor pointer is refused");
    expect(saw::windowAnswers(0u), "zero is a value the window returned");
    expect(saw::versionFields(0u, &major, &minor) && major == 0u && minor == 0u
               && !saw::versionKnown(major, minor),
           "a zero word is not a published version");
    expect(saw::versionFields(0x20010000u, &major, &minor)
               && major == saw::kMajorV2 && minor == saw::kMinorV2
               && saw::versionKnown(major, minor),
           "major 2 minor 1 is SAW 2.1");
    expect(saw::versionFields(0x30000000u, &major, &minor)
               && major == saw::kMajorV3 && minor == 0u
               && saw::versionKnown(major, minor),
           "major 3 minor 0 is SAW 3.0");
    expect(saw::versionFields(0x30010000u, &major, &minor)
               && major == 3u && minor == 1u && !saw::versionKnown(major, minor),
           "major 3 minor 1 is not a published pair");
    expect(saw::versionFields(0x10000000u, &major, &minor) && !saw::versionKnown(major, minor),
           "major 1 is not a published pair");
    expect(!saw::versionKnown(0u, 0u), "major 0 minor 0 is not a published pair");
    expect(saw::kMajorV2 == 2u && saw::kMinorV2 == 1u
               && saw::kMajorV3 == 3u && saw::kMinorV3 == 0u,
           "the published pairs are 2.1 and 3.0");

    expect(saw::kCciPhys == 0xF9065000u && saw::kCciSize == 0x1000u,
           "the CCI window is 0xf9065000/0x1000");
    expect(saw::kClusterPhys == 0xF9012000u && saw::kClusterPhys != saw::kCciPhys,
           "the cluster window is a different address and is not mapped");
    expect(saw::kQ2sPhys == 0xF900D210u && saw::kQ2sSize == 0x8u,
           "the Q2S register is 0xf900d210/0x8 and is not mapped");
    expect(std::strcmp(saw::kMatch, "qcom,spm@f9065000") == 0,
           "the match string is the CCI node name");
    expect(std::strcmp(saw::kCompatible, "qcom,spm-v2") == 0,
           "the compatible is qcom,spm-v2");
    expect(std::strcmp(saw::kName, "system-cci") == 0,
           "the block name is system-cci");
    expect(saw::kWrittenRung == saw::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
