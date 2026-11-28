// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "CciCore.h"

namespace cci {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kCciSize - 4u;
}

bool windowAnswers(u32 value)
{
    return value != kEmptyRegister;
}

bool versionWord(u32 value, u32 *version)
{
    if (!windowAnswers(value) || version == 0) {
        return false;
    }
    *version = value;
    return true;
}

bool newerGeneration(u32 value)
{
    if (!windowAnswers(value)) {
        return false;
    }
    return value >= kNewerThreshold;
}

} // namespace cci
