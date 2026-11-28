// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "JpegCore.h"

namespace jpeg {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kCodecSize - 4u;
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
    return value == kJpeg8974V1 || value == kJpeg8974V2 || value == kJpeg8994;
}

} // namespace jpeg
