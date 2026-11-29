// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the front-sensor address and module id. Nothing here touches
// hardware. This file is not in the kernel archive: the Windows driver
// powers the sensor before the read, and the linked camera-I2C driver
// does not issue the transfer.
#ifndef NATIVE_CCI_SENSOR_ID_H
#define NATIVE_CCI_SENSOR_ID_H

#include "BoardConstants.h"

namespace cci {

typedef unsigned char u8;
static_assert(sizeof(u8) == 1, "u8 must be one byte");

// 8-bit addresses the MSM8992 front-sensor driver accepts.
constexpr u8 kSmiaAddress = 0x20u;
constexpr u8 kSiiriAddress = 0x6cu;
constexpr u8 kVespaAddress = 0x78u;

// Register 0 is the little-endian module id. Register 0x11 is the version
// byte logged for a SMIA part. The version byte is not an empty check.
constexpr u32 kModuleRegister = 0u;
constexpr u32 kVersionRegister = 0x11u;
constexpr u32 kEmptyModuleId = 0xffffu;

enum class SensorFamily {
    None = 0,
    Smia,
    Siiri,
    Vespa,
};

// True for the three addresses above. Any other address, including 0 and
// 0xFF, is not a family this driver accepts.
bool sensorFamily(u8 address, SensorFamily *out);

// Two bytes, little endian. 0xFFFF is an unprogrammed module and returns
// false. Zero is a real id.
bool moduleId(const u8 bytes[2], u32 *id);

} // namespace cci

#endif
