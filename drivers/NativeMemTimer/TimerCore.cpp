// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "TimerCore.h"

namespace memtimer {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kCoreSize - 4u;
}

bool windowAnswers(u32 value)
{
    return (value & kReservedMask) == 0u;
}

bool frameImplemented(u32 value, u32 frame)
{
    if (!windowAnswers(value) || frame >= kFrameCount) {
        return false;
    }
    return (value & (1u << (frame * 4u))) != 0u;
}

bool frameVirtual(u32 value, u32 frame)
{
    if (!frameImplemented(value, frame)) {
        return false;
    }
    return (value & (1u << (frame * 4u + 1u))) != 0u;
}

u32 implementedFrames(u32 value)
{
    u32 count = 0;
    for (u32 frame = 0; frame < kFrameCount; ++frame) {
        if (frameImplemented(value, frame)) {
            ++count;
        }
    }
    return count;
}

u32 virtualFrames(u32 value)
{
    u32 count = 0;
    for (u32 frame = 0; frame < kFrameCount; ++frame) {
        if (frameVirtual(value, frame)) {
            ++count;
        }
    }
    return count;
}

} // namespace memtimer
