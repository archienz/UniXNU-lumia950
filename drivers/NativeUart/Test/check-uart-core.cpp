// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeUart
//       drivers/NativeUart/Test/check-uart-core.cpp
//       drivers/NativeUart/UartCore.cpp -o build/check-uart-core
#include <cstdio>

#include "UartCore.h"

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
    expect(uart::kBlsp1UartPhys == 0xf991e000u, "BLSP1 UART is 0xf991e000");
    expect(uart::kBlsp2UartPhys == 0xf995e000u
               && uart::kBlsp2UartPhys != uart::kBlsp1UartPhys,
           "BLSP2 UART is a different core");
    expect(uart::kRegStatus == 0x8u && uart::registerInWindow(uart::kRegStatus),
           "the status word is inside the UART window");
    expect(!uart::registerInWindow(uart::kUartSize),
           "the end of the window is not a register");
    expect(uart::txReady(uart::kStatusTxReady)
               && !uart::txReady(uart::kStatusTxEmpty)
               && !uart::txReady(0u),
           "TX ready is its own status bit");
    expect(uart::rxReady(uart::kStatusRxReady) && !uart::rxReady(uart::kStatusTxReady),
           "RX ready is its own status bit");
    expect(uart::kRegCommand == 0x10u && uart::registerInWindow(uart::kRegCommand),
           "the command word is inside the UART window");
    expect(uart::kRegTransmit == 0x0cu && uart::kRegTransmit != uart::kRegStatus,
           "the transmit holding word is not the status word");
    expect(uart::transmitEnable() == uart::kCmdTxEnable
               && uart::transmitEnable() != uart::kCmdRxEnable
               && (uart::transmitEnable() & uart::kCmdRxEnable) == 0u,
           "transmitter enable does not enable the receiver");
    expect(uart::holdingByte(0x141u) == 0x41u && uart::holdingByte(0xffu) == 0xffu,
           "a transmit byte keeps its low eight bits");
    expect(uart::mayTransmit(uart::kStatusTxReady)
               && !uart::mayTransmit(0u)
               && !uart::mayTransmit(uart::kStatusTxEmpty),
           "a transmit waits until TX ready");
    uart::u32 window[8] = {};
    expect(!uart::storeByte(window, 0xffffffffu, 0x4cu) && window[uart::kRegTransmit / 4u] == 0u,
           "an empty status does not store a byte");
    expect(uart::storeCommand(window) && window[uart::kRegCommand / 4u] == uart::kCmdTxEnable,
           "the command word is stored");
    expect(uart::storeByte(window, uart::kStatusTxReady, 0x141u)
               && window[uart::kRegTransmit / 4u] == 0x41u,
           "a ready status stores the low eight bits");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
