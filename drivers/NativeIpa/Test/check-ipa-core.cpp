// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeIpa
//       drivers/NativeIpa/Test/check-ipa-core.cpp
//       drivers/NativeIpa/IpaCore.cpp -o build/check-ipa-core
//   ./build/check-ipa-core
#include <cstdio>
#include <cstring>

#include "IpaCore.h"

using ipa::u32;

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
    expect(ipa::registerInWindow(ipa::kRegVersion), "the version is inside the ipa-base window");
    expect(ipa::kRegVersion == 0x20034u, "the version word is offset 0x20034");
    expect(ipa::kVersionOfst == 0x34u && ipa::kRegBaseV20 == 0x20000u,
           "v2.0 adds 0x20000 to offset 0x34");
    expect(ipa::kRegVersion == ipa::kRegBaseV20 + ipa::kVersionOfst,
           "the read address is the v2.0 base plus 0x34");
    expect(ipa::kRegVersion + 4u <= ipa::kCoreSize, "the window covers the version word");
    expect(!ipa::registerInWindow(ipa::kRegBaseV25 + ipa::kVersionOfst),
           "the v2.5 base puts the version outside this window");
    expect(!ipa::registerInWindow(ipa::kCoreSize), "the end of the window is not a register");
    expect(!ipa::registerInWindow(1u), "an unaligned offset is refused");
    expect(ipa::registerInWindow(ipa::kRegSwReset), "the soft reset is inside the window");
    expect(ipa::kRegSwReset == 0x2003cu && ipa::kRegSwReset != ipa::kRegVersion,
           "the soft reset is offset 0x2003c");
    expect(ipa::kSwResetAssert == 1u && ipa::kSwResetRelease == 0u,
           "Linux writes 1 then 0 and this rung writes neither");
    expect(ipa::registerInWindow(ipa::kRegCompCfg) && ipa::kRegCompCfg == 0x20038u
               && ipa::kRegCompCfg != ipa::kRegVersion,
           "COMP_CFG is offset 0x20038 and is not the version");
    expect(ipa::kCompCfgEnable == 1u, "Linux writes 1 to COMP_CFG and this rung does not");
    expect(ipa::registerInWindow(ipa::kRegHwVersion) && ipa::kRegHwVersion == 0x20030u
               && ipa::kRegHwVersion != ipa::kRegVersion,
           "COMP_HW_VERSION is offset 0x20030 and is not this read");

    expect(!ipa::windowAnswers(ipa::kEmptyRegister), "all ones is an empty window");
    expect(!ipa::registerAccess(ipa::kEmptyRegister), "all ones is not register access");
    expect(!ipa::registerAccess(0u), "zero is no register access");
    expect(ipa::windowAnswers(0u), "zero is a value the window returned");
    expect(ipa::registerAccess(1u),
           "a non-zero word is register access and is not a decoded generation");

    expect(ipa::kHwVerV20 == 3u, "the device tree hw-ver 3 selects IPA 2.0");
    expect(ipa::kHwVerV25 == 5u && ipa::kHwVerV25 != ipa::kHwVerV20,
           "hw-ver 5 is IPA 2.5 and is not this node");
    expect(ipa::kCorePhys == 0xFD4C0000u && ipa::kCoreSize == 0x29000u,
           "ipa-base is 0xfd4c0000/0x29000");
    expect(ipa::kBamPhys == 0xFD4C4000u && ipa::kBamSize == 0x15820u
               && ipa::kBamPhys != ipa::kCorePhys,
           "the BAM window is recorded and is not mapped");
    expect(ipa::kCoreIrq == 301u, "the IPA interrupt is SPI 301");
    expect(ipa::kBamIrq == 300u && ipa::kBamIrq != ipa::kCoreIrq,
           "the BAM interrupt is SPI 300 and is not claimed");
    expect(ipa::kExecutionEnvironment == 2u,
           "the recorded execution environment is 2 and this rung does not program it");
    expect(ipa::kHwModeNormal == 0u, "the recorded hardware mode is normal");
    expect(std::strcmp(ipa::kCompatible, "qcom,ipa") == 0, "the match string is qcom,ipa");
    expect(std::strcmp(ipa::kClockName, "core_clk") == 0,
           "the clock name is core_clk and this rung does not enable it");
    expect(ipa::kWrittenRung == ipa::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
