// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "FuseCore.h"

namespace jtagfuse {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kFuseSize - 4u;
}

bool windowAnswers(u32 value)
{
    return value != kEmptyRegister;
}

bool appsDebugDisabled(u32 config0, u32 config1, bool *disabled)
{
    if (!windowAnswers(config0) || !windowAnswers(config1) || disabled == 0) {
        return false;
    }
    *disabled = (config0 & kAllDebugDisable) != 0u
        || (config1 & kConfig1DisableMask) != 0u;
    return true;
}

} // namespace jtagfuse
