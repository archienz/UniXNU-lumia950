// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_SPEAKER_BUS_CORE_H
#define NATIVE_SPEAKER_BUS_CORE_H

#include "BoardConstants.h"

namespace speaker {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);
bool miniCoreIsI2c(u32 config);

} // namespace speaker

#endif
