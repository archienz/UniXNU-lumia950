// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "SpmiCore.h"

namespace spmi {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kCoreSize - 4u;
}

bool windowAnswers(u32 version)
{
    return version != kEmptyRegister;
}

bool arbiterIsV2(u32 version)
{
    return windowAnswers(version) && version >= kVersionV2Min;
}

} // namespace spmi
