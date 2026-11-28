// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "SlimCore.h"

namespace slim {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kCoreSize - 4u;
}

bool windowAnswers(u32 value)
{
    return value != kEmptyRegister;
}

bool generationOf(u32 word, u32 &generation)
{
    if (!windowAnswers(word)) {
        return false;
    }
    generation = word >> kGenerationShift;
    return generation != 0u;
}

bool selectsV2(u32 word)
{
    u32 generation = 0;
    return generationOf(word, generation);
}

u32 ngdBlock(u32 cellIndex, bool versionTwo)
{
    const bool odd = (cellIndex % 2u) != 0u;
    if (versionTwo) {
        return odd ? kNgdBaseV2Odd : kNgdBaseV2Even;
    }
    return odd ? kNgdBaseV1Odd : kNgdBaseV1Even;
}

} // namespace slim
