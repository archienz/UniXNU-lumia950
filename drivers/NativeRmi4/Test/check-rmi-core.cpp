// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeRmi4
//       drivers/NativeRmi4/Test/check-rmi-core.cpp
//       drivers/NativeRmi4/RmiCore.cpp drivers/NativeRmi4/RmiQuery.cpp
//       -o build/check-rmi-core
//   ./build/check-rmi-core
#include <cstdio>
#include <cstring>

#include "RmiCore.h"
#include "RmiQuery.h"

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

    expect(rmi::kRmiPageSelect == 0xFFu, "the RMI page register is 0xFF");
    expect(rmi::kRmiFirstFunction == 0xE9u, "the first function descriptor is at 0xE9");
    const rmi::u8 f12[6] = {0x30, 0x31, 0x32, 0x33, static_cast<rmi::u8>(2u << 5) | 3u, 0x12};
    rmi::FunctionRecord record{};
    expect(rmi::functionRecord(f12, &record), "function 0x12 is present");
    expect(record.number == rmi::kRmiFunctionF12 && record.queryBase == 0x30u
               && record.irqCount == 3u && record.functionVersion == 2u,
           "the descriptor keeps the query base, the irq count and the version");
    const rmi::u8 emptyNumber[6] = {1, 2, 3, 4, 0, 0};
    expect(!rmi::functionRecord(emptyNumber, &record), "function number 0 is absent");
    const rmi::u8 allOnes[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    expect(!rmi::functionRecord(allOnes, &record), "function number 0xFF is absent");

    rmi::u8 query[20] = {};
    query[0] = 0x01;
    std::memcpy(query + rmi::kRmiProductOffset, "S3708", 5);
    rmi::ProductQuery product{};
    expect(rmi::productQuery(query, 20, &product), "a printable product id is present");
    expect(product.manufacturer == 1u && std::strcmp(product.id, "S3708") == 0,
           "the product characters start at byte 11");
    query[0] = 0xFF;
    expect(!rmi::productQuery(query, 20, &product), "manufacturer 0xFF is an empty query");
    expect(!rmi::productQuery(query, 19, &product), "a short query is not a product id");
    rmi::u8 cutBytes[20] = {};
    cutBytes[0] = 0x02;
    cutBytes[rmi::kRmiProductOffset] = 'S';
    cutBytes[rmi::kRmiProductOffset + 1] = '3';
    cutBytes[rmi::kRmiProductOffset + 2] = 0x7f;
    cutBytes[rmi::kRmiProductOffset + 3] = 'A';
    rmi::u8 blankBytes[20] = {};
    blankBytes[0] = 0x02;
    blankBytes[rmi::kRmiProductOffset] = 0x1f;
    rmi::ProductQuery cut{};
    rmi::ProductQuery blank{};
    expect(rmi::productQuery(cutBytes, 20, &cut)
               && std::strcmp(cut.id, "S3") == 0
               && cut.present
               && !rmi::productQuery(blankBytes, 20, &blank)
               && blank.id[0] == 0
               && !blank.present,
           "a product id stops at the first non-printable byte");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
