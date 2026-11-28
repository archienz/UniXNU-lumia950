// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "SpeakerCore.h"

namespace speaker {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kQupSize - 4u;
}

bool windowAnswers(u32 value)
{
    return value != kEmptyRegister;
}

bool miniCoreIsI2c(u32 config)
{
    return (config & kQupMiniCoreMask) == kQupMiniCoreI2c;
}

} // namespace speaker
