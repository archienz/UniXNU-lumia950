// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "IpaCore.h"

namespace ipa {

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

bool registerAccess(u32 version)
{
    return windowAnswers(version) && version != 0u;
}

} // namespace ipa
