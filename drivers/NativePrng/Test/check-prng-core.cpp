// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativePrng
//       drivers/NativePrng/Test/check-prng-core.cpp
//       drivers/NativePrng/PrngCore.cpp -o build/check-prng-core
//   ./build/check-prng-core
#include <cstdio>
#include <cstring>

#include "PrngCore.h"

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
    expect(prng::registerInWindow(prng::kRegConfig), "the config word is inside the window");
    expect(prng::kRegConfig == 0x104u, "PRNG_CONFIG is offset 0x104");
    expect(prng::kRegConfig + 4u <= prng::kCoreSize, "the window covers the config word");
    expect(prng::kRegConfig + 4u > 0x104u, "a 0x104-byte window stops on the config word");
    expect(!prng::registerInWindow(prng::kCoreSize), "the end of the window is not a register");
    expect(!prng::registerInWindow(1u), "an unaligned offset is refused");
    expect(prng::registerInWindow(prng::kRegLfsrCfg)
               && prng::kRegLfsrCfg == 0x100u
               && prng::kRegLfsrCfg != prng::kRegConfig,
           "the LFSR config is offset 0x100 and is not this read");
    expect(prng::kLfsrCfgClocks == 0xDDDDu,
           "the LFSR clock value is 0xDDDD and this rung does not write it");
    expect(prng::registerInWindow(prng::kRegDataOut) && prng::kRegDataOut == 0u,
           "the data register is offset 0 and is not this read");
    expect(prng::registerInWindow(prng::kRegStatus) && prng::kRegStatus == 4u
               && prng::kRegStatus != prng::kRegConfig,
           "the status register is offset 4 and is not this read");

    expect(!prng::windowAnswers(prng::kEmptyRegister), "all ones is an empty window");
    expect(!prng::hardwareEnabled(prng::kEmptyRegister), "all ones is not enabled");
    expect(prng::windowAnswers(0u), "zero is a value the window returned");
    expect(!prng::hardwareEnabled(0u), "a zero config word has the enable bit clear");
    expect(prng::hardwareEnabled(prng::kHwEnable), "bit 1 is the hardware enable");
    expect(!prng::hardwareEnabled(1u), "bit 0 is not the hardware enable");
    expect(prng::kHwEnable == 2u, "PRNG_HW_ENABLE is bit 1");

    expect(prng::kCorePhys == 0xF9BFF000u && prng::kCoreSize == 0x200u,
           "the window is 0xf9bff000/0x200");
    expect(std::strcmp(prng::kCompatible, "qcom,msm-rng") == 0,
           "the match string is qcom,msm-rng");
    expect(std::strcmp(prng::kClockName, "iface_clk") == 0,
           "the clock name is iface_clk and this rung does not enable it");
    expect(prng::kWrittenRung == prng::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
