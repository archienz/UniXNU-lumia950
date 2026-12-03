// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "GicCore.h"

namespace qgic2 {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kDistSize - 4u;
}

bool windowAnswers(u32 value)
{
    return value != kEmptyRegister;
}

u32 itLinesField(u32 word)
{
    return word & kItLinesMask;
}

bool irqLines(u32 word, u32 *lines)
{
    if (!windowAnswers(word) || lines == 0) {
        return false;
    }
    u32 count = (itLinesField(word) + 1u) * kLinesPerField;
    if (count > kMaxIrqs) {
        count = kMaxIrqs;
    }
    *lines = count;
    return true;
}

bool cpuIidrIsV2(u32 word)
{
    if (!windowAnswers(word)) {
        return false;
    }
    return ((word >> kCpuArchShift) & kCpuArchMask) == kCpuArchV2;
}

u32 nonSecureCpuEnable()
{
    return kGiccCtlrEnableGrp1;
}

} // namespace qgic2
