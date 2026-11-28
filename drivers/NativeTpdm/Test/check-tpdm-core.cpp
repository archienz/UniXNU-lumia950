// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeTpdm
//       drivers/NativeTpdm/Test/check-tpdm-core.cpp
//       drivers/NativeTpdm/TpdmCore.cpp -o build/check-tpdm-core
//   ./build/check-tpdm-core
#include <cstdio>
#include <cstring>

#include "TpdmCore.h"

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
    tpdm::u32 mask = 99u;
    bool present = true;

    expect(tpdm::registerInWindow(tpdm::kRegPidr0), "PIDR0 is inside the TPDM window");
    expect(tpdm::kRegPidr0 == 0xFE0u, "PIDR0 is offset 0xFE0");
    expect(tpdm::kRegPidr0 + 4u <= tpdm::kTpdmSize, "the window covers PIDR0");
    expect(tpdm::kRegPidr0 + 4u > 0xFE0u, "a 0xFE0-byte window stops on PIDR0");
    expect(!tpdm::registerInWindow(tpdm::kTpdmSize), "the end of the window is not a register");
    expect(!tpdm::registerInWindow(1u), "an unaligned offset is refused");
    expect(tpdm::registerInWindow(tpdm::kRegLar) && tpdm::kRegLar == 0xFB0u
               && tpdm::kRegLar != tpdm::kRegPidr0,
           "LAR is offset 0xFB0 and is not this read");
    expect(tpdm::registerInWindow(tpdm::kRegCmbCr) && tpdm::kRegCmbCr == 0xA00u
               && tpdm::kRegCmbCr != tpdm::kRegPidr0,
           "CMB_CR is offset 0xA00 and is not this read");
    expect(tpdm::registerInWindow(tpdm::kRegPidr1) && tpdm::kRegPidr1 == 0xFE4u
               && tpdm::kRegPidr1 != tpdm::kRegPidr0,
           "PIDR1 is offset 0xFE4 and is not this read");
    expect(tpdm::kUnlock == 0xC5ACCE55u,
           "the unlock key is 0xC5ACCE55 and this rung does not write it");

    expect(!tpdm::windowAnswers(tpdm::kEmptyRegister), "all ones is an empty window");
    expect(!tpdm::datasets(tpdm::kEmptyRegister, &mask), "all ones is not a dataset mask");
    expect(!tpdm::datasets(0u, 0), "a null mask pointer is refused");
    expect(!tpdm::datasetPresent(tpdm::kEmptyRegister, tpdm::kBitCmb, &present),
           "all ones does not report a dataset");
    expect(tpdm::windowAnswers(0u), "zero is a value the window returned");
    expect(tpdm::datasets(0u, &mask) && mask == 0u, "a zero word has no datasets");
    expect(tpdm::datasetPresent(0u, tpdm::kBitImpldef, &present) && !present,
           "bit 0 of a zero word is clear");

    expect(tpdm::datasets(1u << tpdm::kBitCmb, &mask) && mask == 4u, "bit 2 is the CMB flag");
    expect(tpdm::datasetPresent(4u, tpdm::kBitCmb, &present) && present && tpdm::datasetNamed(tpdm::kBitCmb),
           "bit 2 is present and named CMB");
    expect(tpdm::kBitImpldef == 0u && tpdm::kBitDsb == 1u && tpdm::kBitCmb == 2u
               && tpdm::kBitTc == 3u && tpdm::kBitBc == 4u && tpdm::kBitGpr == 5u
               && tpdm::datasetNamed(tpdm::kBitImpldef) && tpdm::datasetNamed(tpdm::kBitGpr),
           "the published names are bits 0 through 5");
    expect(tpdm::datasetPresent(1u << 6, 6u, &present) && present && !tpdm::datasetNamed(6u),
           "bit 6 is a flag with no name");
    expect(tpdm::datasetPresent(1u << 31, 31u, &present) && present && !tpdm::datasetNamed(31u),
           "bit 31 is a flag with no name");
    expect(!tpdm::datasetPresent(1u, 32u, &present), "bit 32 is refused");
    expect(!tpdm::datasetPresent(1u, 0u, 0), "a null present pointer is refused");
    expect(tpdm::kDatasetCount == 32u && tpdm::kNamedDatasets == 6u,
           "the probe walks 32 bits and names the first 6");

    expect(tpdm::kTpdmPhys == 0xFBB90000u && tpdm::kTpdmSize == 0x1000u,
           "the TPDM window is 0xfbb90000/0x1000");
    expect(tpdm::kTpdaPhys == 0xFBB91000u && tpdm::kTpdaPhys != tpdm::kTpdmPhys
               && tpdm::kTpdaSize == 0x1000u,
           "the TPDA window is a different address and is not mapped");
    expect(std::strcmp(tpdm::kMatch, "tpdm@fbb90000") == 0,
           "the match string is the node name");
    expect(std::strcmp(tpdm::kCompatible, "qcom,coresight-tpdm") == 0,
           "the compatible is qcom,coresight-tpdm");
    expect(std::strcmp(tpdm::kClockCore, "core_clk") == 0
               && std::strcmp(tpdm::kClockA, "core_a_clk") == 0,
           "the clock names are recorded and this rung does not enable them");
    expect(tpdm::kWrittenRung == tpdm::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
