// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSpmi
//       drivers/NativeSpmi/Test/check-spmi-core.cpp
//       drivers/NativeSpmi/SpmiCore.cpp -o build/check-spmi-core
//   ./build/check-spmi-core
#include <cstdio>

#include "SpmiCore.h"

using spmi::u32;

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
    expect(spmi::registerInWindow(spmi::kRegVersion), "version is inside the core window");
    expect(!spmi::registerInWindow(spmi::kCoreSize), "the end of the window is not a register");
    expect(!spmi::registerInWindow(1u), "an unaligned offset is refused");

    expect(!spmi::windowAnswers(spmi::kEmptyRegister), "all ones is an empty window");
    expect(spmi::windowAnswers(0u), "zero is a value the window returned");
    expect(spmi::arbiterIsV2(spmi::kVersionV2Min), "the v2 minimum is v2");
    expect(!spmi::arbiterIsV2(spmi::kVersionV2Min - 1u), "one below the minimum is not v2");
    expect(!spmi::arbiterIsV2(spmi::kEmptyRegister), "all ones is not v2");

    expect(spmi::kCorePhys == 0xFC4CF000u && spmi::kCoreSize == 0x1000u, "core is 0xfc4cf000/0x1000");
    expect(spmi::kIntrPhys == 0xFC4CB000u && spmi::kIntrSize == 0x1000u, "intr is 0xfc4cb000/0x1000");
    expect(spmi::kCnfgPhys == 0xFC4CA000u && spmi::kCnfgSize == 0x1000u, "cnfg is 0xfc4ca000/0x1000");
    expect(spmi::kSpmiIrq == 190u, "the arbiter interrupt is SPI 190");
    expect(spmi::kPmiSid == 2u, "PMI8994 is SPMI slave 2");
    expect(spmi::kFgSocPeriph == 0x4000u && spmi::kFgSocPeriph >= spmi::kCoreSize,
           "the fuel-gauge peripheral is not an offset in the core window");
    expect(spmi::kBattProfileMah == 3000u, "the talkman profile is 3000 mAh");
    expect(spmi::kWrittenRung == spmi::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
