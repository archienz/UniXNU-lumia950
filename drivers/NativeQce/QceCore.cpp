// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "QceCore.h"

namespace qce {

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

bool crypto5(u32 version)
{
    return windowAnswers(version) && ((version & kMajorMask) >> kMajorShift) == kCrypto5Major;
}

bool revisionOf(u32 version, u32 &major, u32 &minor, u32 &step)
{
    if (!crypto5(version)) {
        return false;
    }
    major = (version & kMajorMask) >> kMajorShift;
    minor = (version & kMinorMask) >> kMinorShift;
    step = version & kStepMask;
    return true;
}

} // namespace qce
