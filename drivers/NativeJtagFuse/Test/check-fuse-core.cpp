// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeJtagFuse
//       drivers/NativeJtagFuse/Test/check-fuse-core.cpp
//       drivers/NativeJtagFuse/FuseCore.cpp -o build/check-fuse-core
//   ./build/check-fuse-core
#include <cstdio>
#include <cstring>

#include "FuseCore.h"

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
    bool disabled = true;

    expect(jtagfuse::registerInWindow(jtagfuse::kRegConfig0), "config 0 is inside the window");
    expect(jtagfuse::kRegConfig0 == 0u, "OEM_CONFIG0 is offset 0");
    expect(jtagfuse::registerInWindow(jtagfuse::kRegConfig1) && jtagfuse::kRegConfig1 == 4u,
           "OEM_CONFIG1 is offset 4");
    expect(jtagfuse::kRegConfig1 + 4u <= jtagfuse::kFuseSize, "the window covers config 1");
    expect(jtagfuse::kRegConfig1 + 4u > 4u, "a 4-byte window stops on config 1");
    expect(!jtagfuse::registerInWindow(jtagfuse::kFuseSize), "the end of the window is not a register");
    expect(!jtagfuse::registerInWindow(1u), "an unaligned offset is refused");
    expect(!jtagfuse::registerInWindow(jtagfuse::kRegConfig2) && jtagfuse::kRegConfig2 == 8u,
           "OEM_CONFIG2 is offset 8 and is outside this window");

    expect(!jtagfuse::windowAnswers(jtagfuse::kEmptyRegister), "all ones is an empty window");
    expect(!jtagfuse::appsDebugDisabled(jtagfuse::kEmptyRegister, 0u, &disabled),
           "all ones in config 0 is not decoded");
    expect(!jtagfuse::appsDebugDisabled(0u, jtagfuse::kEmptyRegister, &disabled),
           "all ones in config 1 is not decoded");
    expect(!jtagfuse::appsDebugDisabled(0u, 0u, 0), "a null result pointer is refused");
    expect(jtagfuse::windowAnswers(0u), "zero is a value the window returned");
    expect(jtagfuse::appsDebugDisabled(0u, 0u, &disabled) && !disabled,
           "a zero pair has the v1 disable bits clear");

    expect(jtagfuse::kAllDebugDisable == (1u << 21), "ALL_DEBUG_DISABLE is bit 21 of config 0");
    expect(jtagfuse::appsDebugDisabled(jtagfuse::kAllDebugDisable, 0u, &disabled) && disabled,
           "bit 21 of config 0 reports debug disabled");
    expect(jtagfuse::appsDebugDisabled(1u, 0u, &disabled) && !disabled,
           "bit 0 of config 0 is not the v1 all-debug bit");
    expect(jtagfuse::appsDebugDisabled(0u, jtagfuse::kAppsDbgenDisable, &disabled) && disabled,
           "bit 0 of config 1 is APPS_DBGEN_DISABLE");
    expect(jtagfuse::appsDebugDisabled(0u, jtagfuse::kAppsNidenDisable, &disabled) && disabled,
           "bit 1 of config 1 is APPS_NIDEN_DISABLE");
    expect(jtagfuse::appsDebugDisabled(0u, jtagfuse::kAppsSpidenDisable, &disabled) && disabled,
           "bit 2 of config 1 is APPS_SPIDEN_DISABLE");
    expect(jtagfuse::appsDebugDisabled(0u, jtagfuse::kAppsSpnidenDisable, &disabled) && disabled,
           "bit 3 of config 1 is APPS_SPNIDEN_DISABLE");
    expect(jtagfuse::appsDebugDisabled(0u, jtagfuse::kDapDeviceenDisable, &disabled) && disabled,
           "bit 8 of config 1 is DAP_DEVICEEN_DISABLE");
    expect(jtagfuse::appsDebugDisabled(0u, 1u << 4, &disabled) && !disabled,
           "bit 4 of config 1 is not a v1 apps disable bit");

    expect(jtagfuse::kFusePhys == 0xFC4BE024u && jtagfuse::kFuseSize == 8u,
           "the window is 0xfc4be024/0x8");
    expect(std::strcmp(jtagfuse::kCompatible, "qcom,jtag-fuse") == 0,
           "the match string is qcom,jtag-fuse");
    expect(jtagfuse::kWrittenRung == jtagfuse::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
