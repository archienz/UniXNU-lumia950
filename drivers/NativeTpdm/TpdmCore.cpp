// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "TpdmCore.h"

namespace tpdm {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kTpdmSize - 4u;
}

bool windowAnswers(u32 value)
{
    return value != kEmptyRegister;
}

bool datasets(u32 pidr, u32 *mask)
{
    if (!windowAnswers(pidr) || mask == 0) {
        return false;
    }
    *mask = pidr;
    return true;
}

bool datasetPresent(u32 pidr, u32 bit, bool *present)
{
    if (!windowAnswers(pidr) || bit >= kDatasetCount || present == 0) {
        return false;
    }
    *present = (pidr & (1u << bit)) != 0u;
    return true;
}

bool datasetNamed(u32 bit)
{
    return bit < kNamedDatasets;
}

} // namespace tpdm
