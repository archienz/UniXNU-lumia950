// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "SawCore.h"

namespace saw {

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

u32 versionMajor(u32 value)
{
    return (value >> kMajorShift) & kMajorMask;
}

u32 versionMinor(u32 value)
{
    return (value >> kMinorShift) & kMinorMask;
}

bool versionFields(u32 value, u32 *major, u32 *minor)
{
    if (!windowAnswers(value) || major == 0 || minor == 0) {
        return false;
    }
    *major = versionMajor(value);
    *minor = versionMinor(value);
    return true;
}

bool versionKnown(u32 major, u32 minor)
{
    if (major == kMajorV2 && minor == kMinorV2) {
        return true;
    }
    return major == kMajorV3 && minor == kMinorV3;
}

} // namespace saw
