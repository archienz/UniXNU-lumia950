// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "UartCore.h"

namespace uart {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kUartSize - 4u;
}

bool txReady(u32 status)
{
    return (status & kStatusTxReady) != 0u;
}

bool rxReady(u32 status)
{
    return (status & kStatusRxReady) != 0u;
}

u32 transmitEnable()
{
    return kCmdTxEnable;
}

u32 holdingByte(u32 value)
{
    return value & 0xffu;
}

bool mayTransmit(u32 status)
{
    return txReady(status);
}

bool windowAnswers(u32 status)
{
    return status != 0xffffffffu;
}

bool storeCommand(volatile u32 *base)
{
    if (base == nullptr) {
        return false;
    }
    base[kRegCommand / 4u] = transmitEnable();
    return true;
}

bool storeByte(volatile u32 *base, u32 status, u32 value)
{
    if (base == nullptr || !windowAnswers(status) || !mayTransmit(status)) {
        return false;
    }
    base[kRegTransmit / 4u] = holdingByte(value);
    return true;
}

bool sendEnabledByte(volatile u32 *base, u32 value, u32 *statusOut)
{
    if (base == nullptr) {
        return false;
    }
    const u32 first = base[kRegStatus / 4u];
    if (!windowAnswers(first) || !storeCommand(base)) {
        return false;
    }
    const u32 status = base[kRegStatus / 4u];
    if (statusOut != nullptr) {
        *statusOut = status;
    }
    return storeByte(base, status, value);
}

} // namespace uart
