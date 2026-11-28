// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeTmc
//       drivers/NativeTmc/Test/check-tmc-core.cpp
//       drivers/NativeTmc/TmcCore.cpp -o build/check-tmc-core
//   ./build/check-tmc-core
#include <cstdio>
#include <cstring>

#include "TmcCore.h"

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
    tmc::u32 type = 99u;

    expect(tmc::registerInWindow(tmc::kRegDevid), "DEVID is inside the ETF window");
    expect(tmc::kRegDevid == 0xFC8u, "DEVID is offset 0xFC8");
    expect(tmc::kRegDevid + 4u <= tmc::kEtfSize, "the window covers DEVID");
    expect(tmc::kRegDevid + 4u > 0xFC8u, "a 0xFC8-byte window stops on DEVID");
    expect(!tmc::registerInWindow(tmc::kEtfSize), "the end of the window is not a register");
    expect(!tmc::registerInWindow(1u), "an unaligned offset is refused");
    expect(tmc::registerInWindow(tmc::kRegRsz) && tmc::kRegRsz == 4u
               && tmc::kRegRsz != tmc::kRegDevid,
           "RSZ is offset 4 and is not this read");
    expect(tmc::registerInWindow(tmc::kRegCtl) && tmc::kRegCtl == 0x20u
               && tmc::kRegCtl != tmc::kRegDevid,
           "CTL is offset 0x20 and is not this read");
    expect(tmc::registerInWindow(tmc::kRegLar) && tmc::kRegLar == 0xFB0u
               && tmc::kRegLar != tmc::kRegDevid,
           "LAR is offset 0xFB0 and is not this read");
    expect(tmc::kUnlock == 0xC5ACCE55u,
           "the unlock key is 0xC5ACCE55 and this rung does not write it");

    expect(!tmc::windowAnswers(tmc::kEmptyRegister), "all ones is an empty window");
    expect(!tmc::configType(tmc::kEmptyRegister, &type), "all ones is not a config type");
    expect(!tmc::configType(0u, 0), "a null type pointer is refused");
    expect(tmc::windowAnswers(0u), "zero is a value the window returned");
    expect(tmc::configType(0u, &type) && type == tmc::kTypeEtb && tmc::configTypeNamed(type),
           "a zero word is ETB");
    expect(tmc::configType(1u << 6, &type) && type == tmc::kTypeEtr,
           "bits 6-7 equal to 1 are ETR");
    expect(tmc::configType(2u << 6, &type) && type == tmc::kTypeEtf,
           "bits 6-7 equal to 2 are ETF");
    expect(tmc::configType(3u << 6, &type) && type == 3u && !tmc::configTypeNamed(type),
           "bits 6-7 equal to 3 are not a named type");
    expect(tmc::configType(1u << 8, &type) && type == tmc::kTypeEtb,
           "bit 8 is not the config type");
    expect(tmc::kTypeEtb == 0u && tmc::kTypeEtr == 1u && tmc::kTypeEtf == 2u,
           "the published type numbers are 0, 1 and 2");

    expect(tmc::kEtfPhys == 0xFC325000u && tmc::kEtfSize == 0x1000u,
           "the ETF window is 0xfc325000/0x1000");
    expect(tmc::kEtrPhys == 0xFC326000u && tmc::kEtrPhys != tmc::kEtfPhys,
           "the ETR window is a different address and is not mapped");
    expect(tmc::kEtrBamPhys == 0xFC37C000u && tmc::kEtrBamSize == 0x3000u,
           "the ETR BAM is 0xfc37c000/0x3000 and is not mapped");
    expect(tmc::kEtrIrq == 270u, "SPI 270 belongs to the ETR and this node has no interrupt");
    expect(std::strcmp(tmc::kMatch, "tmc@fc325000") == 0,
           "the match string is the node name");
    expect(std::strcmp(tmc::kCompatible, "arm,coresight-tmc") == 0,
           "the compatible is shared with the ETR");
    expect(std::strcmp(tmc::kClockCore, "core_clk") == 0
               && std::strcmp(tmc::kClockA, "core_a_clk") == 0,
           "the clock names are recorded and this rung does not enable them");
    expect(tmc::kWrittenRung == tmc::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
