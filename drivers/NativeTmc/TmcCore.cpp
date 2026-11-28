// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "TmcCore.h"

namespace tmc {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kEtfSize - 4u;
}

bool windowAnswers(u32 value)
{
    return value != kEmptyRegister;
}

u32 configField(u32 devid)
{
    return (devid >> kConfigShift) & kConfigMask;
}

bool configType(u32 devid, u32 *type)
{
    if (!windowAnswers(devid) || type == 0) {
        return false;
    }
    *type = configField(devid);
    return true;
}

bool configTypeNamed(u32 field)
{
    return field <= kTypeEtf;
}

} // namespace tmc
