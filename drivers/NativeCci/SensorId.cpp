// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "SensorId.h"

namespace cci {

bool sensorFamily(u8 address, SensorFamily *out)
{
    if (!out) {
        return false;
    }
    if (address == kSmiaAddress) {
        *out = SensorFamily::Smia;
        return true;
    }
    if (address == kSiiriAddress) {
        *out = SensorFamily::Siiri;
        return true;
    }
    if (address == kVespaAddress) {
        *out = SensorFamily::Vespa;
        return true;
    }
    *out = SensorFamily::None;
    return false;
}

bool moduleId(const u8 bytes[2], u32 *id)
{
    if (!id) {
        return false;
    }
    *id = 0;
    if (!bytes) {
        return false;
    }
    const u32 value = static_cast<u32>(bytes[0])
        | (static_cast<u32>(bytes[1]) << 8);
    if (value == kEmptyModuleId) {
        return false;
    }
    *id = value;
    return true;
}

} // namespace cci
