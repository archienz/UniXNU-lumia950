// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Host decode of the MSM UART status word. No register is written.
#ifndef NATIVE_UART_CORE_H
#define NATIVE_UART_CORE_H

namespace uart {

typedef unsigned int u32;
static_assert(sizeof(u32) == 4, "u32 must be four bytes");

// The two cores named beside the BLSP windows. Each is outside that window.
constexpr u32 kBlsp1UartPhys = 0xf991e000u;
constexpr u32 kBlsp2UartPhys = 0xf995e000u;
constexpr u32 kUartSize = 0x1000u;

// UART_SR in the MSM driver. TX ready is bit 2. RX ready is bit 0.
constexpr u32 kRegStatus = 0x8u;
constexpr u32 kStatusTxEmpty = 1u << 3;
constexpr u32 kStatusTxReady = 1u << 2;
constexpr u32 kStatusRxReady = 1u << 0;

// UART_CR and UART_TF. The enable bit is not a status bit.
constexpr u32 kRegCommand = 0x10u;
constexpr u32 kRegTransmit = 0x0cu;
constexpr u32 kCmdTxEnable = 1u << 2;
constexpr u32 kCmdRxEnable = 1u << 0;

bool registerInWindow(u32 offset);
bool txReady(u32 status);
bool rxReady(u32 status);

// The command word that enables the transmitter. Nothing writes it.
u32 transmitEnable();

// The low eight bits are the byte that would be stored. Nothing stores it.
u32 holdingByte(u32 value);

// A transmit is allowed only when the status word says TX ready.
bool mayTransmit(u32 status);

// All ones is an empty window. An empty window is not written.
bool windowAnswers(u32 status);

// Store the transmitter-enable word at the command offset.
bool storeCommand(volatile u32 *base);

// Store the low eight bits at the holding offset when TX is ready.
bool storeByte(volatile u32 *base, u32 status, u32 value);

// Store the enable word, read the status word again, then store the byte
// only if that second read says TX is ready.
bool sendEnabledByte(volatile u32 *base, u32 value, u32 *statusOut);

} // namespace uart

#endif
