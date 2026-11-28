// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSlim
//       drivers/NativeSlim/Test/check-slim-core.cpp
//       drivers/NativeSlim/SlimCore.cpp -o build/check-slim-core
//   ./build/check-slim-core
#include <cstdio>
#include <cstring>

#include "SlimCore.h"

using slim::u32;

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
    expect(slim::registerInWindow(slim::kRegVersion), "the version is inside the core window");
    expect(slim::kRegVersion == 0u, "the version word is offset 0");
    expect(slim::kRegVersion + 4u <= slim::kCoreSize, "the window covers the version word");
    expect(slim::kRegVersion + 4u > 0u, "a zero-length window does not cover the version word");
    expect(!slim::registerInWindow(slim::kCoreSize), "the end of the window is not a register");
    expect(!slim::registerInWindow(1u), "an unaligned offset is refused");
    expect(slim::kCompCfgV2 == 4u && slim::kCompCfgV2 != slim::kRegVersion,
           "COMP_CFG_V2 is offset 4 and is not the version word");
    expect(slim::kRegNgdStatus == 4u && slim::kRegNgdStatus != slim::kRegVersion,
           "NGD_STATUS is offset 4 of the NGD block and is not this read");
    expect(slim::kNgdCfgEnable == 1u, "the NGD enable value is 1 and this rung does not write it");

    expect(!slim::windowAnswers(slim::kEmptyRegister), "all ones is an empty window");
    expect(slim::windowAnswers(0u), "zero is a value the window returned");

    u32 generation = 7u;
    expect(!slim::generationOf(slim::kEmptyRegister, generation), "all ones is not a generation");
    expect(generation == 7u, "a refused word does not publish a generation");
    expect(!slim::generationOf(0u, generation), "a zero word is not a generation");
    expect(!slim::generationOf(0x0000FFFFu, generation), "a zero high half is not a generation");
    expect(slim::generationOf(0x00010000u, generation) && generation == 1u,
           "high half 1 is generation 1");
    expect(slim::generationOf(0x00020003u, generation) && generation == 2u,
           "the low 16 bits are not part of the generation");
    expect(!slim::selectsV2(slim::kEmptyRegister), "all ones does not select the V2 block");
    expect(!slim::selectsV2(0u), "a zero high half does not select the V2 block");
    expect(slim::selectsV2(0x00010000u), "generation 1 selects the V2 block");

    expect(slim::ngdBlock(1u, false) == slim::kNgdBaseV1Odd && slim::kNgdBaseV1Odd == 0x800u,
           "cell 1 uses the V1 block at 0x800");
    expect(slim::ngdBlock(1u, true) == slim::kNgdBaseV2Odd && slim::kNgdBaseV2Odd == 0x1000u,
           "cell 1 uses the V2 block at 0x1000");
    expect(slim::ngdBlock(0u, false) == slim::kNgdBaseV1Even && slim::kNgdBaseV1Even == 0xA00u,
           "an even cell uses the V1 block at 0xa00");
    expect(slim::ngdBlock(0u, true) == slim::kNgdBaseV2Even && slim::kNgdBaseV2Even == 0x2000u,
           "an even cell uses the V2 block at 0x2000");
    expect(slim::kCellIndex == 1u, "this controller is cell-index 1");
    expect(slim::ngdBlock(slim::kCellIndex, true) + slim::kRegNgdStatus != slim::kRegVersion,
           "the cell-1 status address is not the version word");

    expect(slim::kCorePhys == 0xFE12F000u && slim::kCoreSize == 0x2C000u,
           "the core window is 0xfe12f000/0x2c000");
    expect(slim::kBamPhys == 0xFE104000u && slim::kBamSize == 0x20000u &&
               slim::kBamPhys != slim::kCorePhys,
           "the BAM window is 0xfe104000/0x20000");
    expect(slim::kCoreIrq == 163u && slim::kBamIrq == 164u && slim::kCoreIrq != slim::kBamIrq,
           "the core interrupt is SPI 163 and the BAM interrupt is SPI 164");
    expect(slim::kAppsChannelPipes == 0x60000000u, "the recorded pipe mask is 0x60000000");
    expect(slim::kEnumerationProductCode == 0x110u, "the recorded product code is 0x110");
    expect(std::strcmp(slim::kCompatible, "qcom,slim-ngd") == 0,
           "the match string is qcom,slim-ngd");
    expect(std::strcmp(slim::kCodecCompatible, "qcom,tomtom-slim-pgd") == 0 &&
               std::strcmp(slim::kCodecVariant, "WCD9330") == 0 &&
               std::strcmp(slim::kCodecVariant, slim::kCompatible) != 0,
           "the codec child is a WCD9330 and is not the match string");
    expect(slim::kCodecResetGpio == 68u, "the codec reset GPIO is 68 and this rung does not toggle it");
    expect(slim::kSpeakerBusPhys == 0xF9924000u && slim::kSpeakerBusSize == 0x1000u &&
               slim::kSpeakerBusPhys != slim::kCorePhys,
           "the loudspeaker bus is i2c@f9924000");
    expect(slim::kSpeakerAddress == 0x40u && slim::kSpeakerBusIrq == 96u &&
               slim::kSpeakerEnableGpio == 12u &&
               std::strcmp(slim::kSpeakerCompatible, "ti,tas2552") == 0,
           "the loudspeaker is ti,tas2552 at address 0x40");
    expect(slim::kWrittenRung == slim::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
