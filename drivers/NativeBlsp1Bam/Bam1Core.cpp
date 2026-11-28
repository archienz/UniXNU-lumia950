// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "Bam1Core.h"

namespace blsp1bam {

bool registerInSizedWindow(u32 offset, u32 size)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    if (size < 4u) {
        return false;
    }
    return offset <= size - 4u;
}

bool registerInWindow(u32 offset)
{
    return registerInSizedWindow(offset, kCoreSize);
}

bool windowAnswers(u32 value)
{
    return value != kEmptyRegister;
}

bool addressInWindow(u32 address)
{
    return address >= kCorePhys && (address - kCorePhys) < kCoreSize;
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

} // namespace blsp1bam
