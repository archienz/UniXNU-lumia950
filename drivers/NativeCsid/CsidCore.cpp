// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "CsidCore.h"

namespace csid {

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

bool csid31(u32 version)
{
    return windowAnswers(version) && version == kVersionV31;
}

} // namespace csid
