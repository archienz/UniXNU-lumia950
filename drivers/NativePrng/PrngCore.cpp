// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "PrngCore.h"

namespace prng {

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

bool hardwareEnabled(u32 config)
{
    return windowAnswers(config) && (config & kHwEnable) == kHwEnable;
}

} // namespace prng
