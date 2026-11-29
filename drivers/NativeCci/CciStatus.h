// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Names for the one-hot status values in the MSM8992 camera-I2C platform
// driver. Nothing here touches hardware. This file is not in the kernel
// archive: the linked driver reads the version word and does not service
// the status.
#ifndef NATIVE_CCI_STATUS_H
#define NATIVE_CCI_STATUS_H

#include "BoardConstants.h"

namespace cci {

// True only when value is exactly one status the platform names.
// Zero, all ones, and any mix of bits return false.
bool i2cStatus(u32 value, const char **name);

} // namespace cci

#endif
