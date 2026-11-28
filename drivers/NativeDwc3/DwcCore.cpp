// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "DwcCore.h"

namespace dwc3 {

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

bool synopsysId(u32 value)
{
    return windowAnswers(value) && (value & kSnpsIdMask) == kSnpsIdValue;
}

bool revisionOf(u32 value, u32 &revision)
{
    if (!synopsysId(value)) {
        return false;
    }
    revision = value & kRevisionMask;
    return true;
}

} // namespace dwc3
