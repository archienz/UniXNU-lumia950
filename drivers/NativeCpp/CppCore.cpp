// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "CppCore.h"

namespace cpp {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kHwSize - 4u;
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

bool versionKnown(u32 value)
{
    return value == kCpp110 || value == kCpp111 || value == kCpp200
        || value == kCpp400 || value == kCpp410 || value == kCpp500
        || value == kCpp510;
}

} // namespace cpp
