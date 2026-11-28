// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeCci
//       drivers/NativeCci/Test/check-cci-core.cpp
//       drivers/NativeCci/CciCore.cpp -o build/check-cci-core
//   ./build/check-cci-core
#include <cstdio>
#include <cstring>

#include "CciCore.h"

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
    cci::u32 version = 99u;

    expect(cci::registerInWindow(cci::kRegVersion), "the version word is inside the window");
    expect(cci::kRegVersion == 0u, "the version word is offset 0");
    expect(cci::kRegVersion + 4u <= cci::kCciSize, "the window covers the version word");
    expect(!cci::registerInWindow(cci::kCciSize), "the end of the window is not a register");
    expect(!cci::registerInWindow(1u), "an unaligned offset is refused");
    expect(cci::registerInWindow(cci::kRegReset) && cci::kRegReset == 4u
               && cci::kRegReset != cci::kRegVersion,
           "CCI_RESET_CMD is offset 4 and is not this read");

    expect(!cci::windowAnswers(cci::kEmptyRegister), "all ones is an empty window");
    expect(!cci::versionWord(cci::kEmptyRegister, &version), "all ones is not a generation");
    expect(!cci::newerGeneration(cci::kEmptyRegister),
           "all ones is not the newer generation");
    expect(!cci::versionWord(0u, 0), "a null version pointer is refused");
    expect(cci::windowAnswers(0u), "zero is a value the window returned");
    expect(cci::versionWord(0u, &version) && version == 0u && !cci::newerGeneration(version),
           "a zero word is the older generation");

    expect(cci::versionWord(cci::kNewerThreshold - 1u, &version)
               && version == 0x1001FFFFu && !cci::newerGeneration(version),
           "a word below the threshold is the older generation");
    expect(cci::versionWord(cci::kNewerThreshold, &version)
               && version == 0x10020000u && cci::newerGeneration(version),
           "the threshold is the newer generation");
    expect(cci::versionWord(cci::kNewerThreshold + 1u, &version)
               && version == 0x10020001u && cci::newerGeneration(version),
           "a word above the threshold is also the newer generation");
    expect(cci::kNewerThreshold == 0x10020000u
               && cci::newerGeneration(cci::kNewerThreshold)
               && cci::newerGeneration(cci::kNewerThreshold + 1u),
           "the threshold is a split and not an exact chip id");

    expect(cci::kCciPhys == 0xFDA0C000u && cci::kCciSize == 0x1000u,
           "the window is 0xfda0c000/0x1000");
    expect(cci::kGpioData0 == 17u && cci::kGpioClk0 == 18u
               && cci::kGpioData1 == 19u && cci::kGpioClk1 == 20u,
           "GPIO 17, 18, 19, and 20 are not toggled");
    expect(std::strcmp(cci::kMatch, "qcom,cci@fda0c000") == 0,
           "the match string is the node name");
    expect(std::strcmp(cci::kCompatible, "qcom,cci") == 0,
           "the compatible is qcom,cci");
    expect(std::strcmp(cci::kMatch, cci::kDevfreqName) != 0,
           "the cache devfreq name is not this match");
    expect(cci::kInterrupt == 50u && cci::kCellIndex == 0u,
           "the node claims SPI 50 and cell 0");
    expect(cci::kWrittenRung == cci::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
