// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "BamCore.h"

namespace blspbam {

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

u32 revisionField(u32 word)
{
    return word & kRevisionMask;
}

bool revisionAccepted(u32 word)
{
    if (!windowAnswers(word)) {
        return false;
    }
    const u32 revision = revisionField(word);
    return revision >= kRevisionMin && revision <= kRevisionMax;
}

} // namespace blspbam
