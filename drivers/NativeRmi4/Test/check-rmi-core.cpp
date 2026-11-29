// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeRmi4
//       drivers/NativeRmi4/Test/check-rmi-core.cpp
//       drivers/NativeRmi4/RmiCore.cpp -o build/check-rmi-core
//   ./build/check-rmi-core
#include <cstdio>

#include "RmiCore.h"

using rmi::u32;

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
    expect(rmi::registerInWindow(rmi::kRegQupConfig), "config is inside the window");
    expect(rmi::registerInWindow(rmi::kRegQupState), "state is inside the window");
    expect(rmi::registerInWindow(rmi::kRegQupHwVersion), "version is inside the window");
    expect(rmi::registerInWindow(rmi::kRegQupI2cStatus), "I2C status is inside the window");
    expect(!rmi::registerInWindow(rmi::kQupSize), "the end of the window is not a register");
    expect(!rmi::registerInWindow(1u), "an unaligned offset is refused");
    expect(rmi::kRegQupI2cStatus + 4u <= rmi::kQupSize, "status plus one word fits");

    expect(!rmi::windowAnswers(rmi::kEmptyRegister), "all ones is an empty window");
    expect(rmi::windowAnswers(0u), "zero is a value the window returned");

    expect(rmi::miniCoreIsI2c(rmi::kQupMiniCoreI2c), "mini-core 2 is I2C");
    expect(rmi::miniCoreIsI2c(rmi::kQupMiniCoreI2c | 0x7u), "the low bits do not change the mini-core");
    expect(!rmi::miniCoreIsI2c(0x100u), "mini-core 1 is not I2C");
    expect(!rmi::miniCoreIsI2c(0u), "a clear config is not I2C");

    expect(rmi::qupState(rmi::kQupStateReset) == rmi::QupState::Reset, "state 0 is reset");
    expect(rmi::qupState(rmi::kQupStateRun) == rmi::QupState::Run, "state 1 is run");
    expect(rmi::qupState(rmi::kQupStatePause) == rmi::QupState::Pause, "state 3 is pause");
    expect(rmi::qupState(2u) == rmi::QupState::Other, "state 2 is other");
    expect(rmi::qupState(rmi::kQupStateRun | rmi::kQupStateValid) == rmi::QupState::Run,
           "the valid bit is not part of the state");
    expect(rmi::stateValid(rmi::kQupStateValid), "bit 2 set means the state is valid");
    expect(!rmi::stateValid(rmi::kQupStateRun), "a run state without bit 2 is not valid");

    expect(rmi::busActive(rmi::kQupBusActive), "bit 8 means the bus is active");
    expect(!rmi::busActive(rmi::kQupBusMaster), "the master bit is not the active bit");
    expect(rmi::busMaster(rmi::kQupBusMaster), "bit 9 means this controller is master");
    expect(!rmi::busMaster(0u), "a clear status is not master");
    expect(rmi::statusError(1u << 2), "bit 2 is a status error");
    expect(!rmi::statusError(0u), "a clear status has no error");
    expect(!rmi::statusError(rmi::kQupBusActive | rmi::kQupBusMaster),
           "the bus bits are not errors");

    expect(rmi::kTouchAddress == 0x4bu, "the RMI4 address is 0x4b");
    expect(rmi::kTouchResetGpio == 38u && rmi::kTouchIrqGpio == 77u, "reset is 38 and irq is 77");
    expect(rmi::kTouchX1 == 1439u && rmi::kTouchY1 == 2559u, "the coordinate pair is the dts pair");
    expect(rmi::kPointerXMax == 1440u && rmi::kPointerYMax == 2660u,
           "the UEFI pointer maximum is 1440 by 2660");
    expect(rmi::kPointerXMax == rmi::kTouchX1 + 1u, "the pointer width is the glass width");
    expect(rmi::kPointerYMax != rmi::kTouchY1 + 1u, "2660 is not the glass height");
    expect(rmi::kWrittenRung == rmi::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
