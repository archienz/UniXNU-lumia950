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

} // namespace uart
