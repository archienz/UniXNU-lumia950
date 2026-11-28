// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_TMC_CORE_H
#define NATIVE_TMC_CORE_H

#include "BoardConstants.h"

namespace tmc {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// Bits 6-7 of DEVID. The other bits are not the config type.
u32 configField(u32 devid);

// Writes the config field. All ones is an empty window and returns false.
// A zero word is ETB.
bool configType(u32 devid, u32 *type);

// The published names are 0 ETB, 1 ETR and 2 ETF. Field 3 has no name.
bool configTypeNamed(u32 field);

} // namespace tmc

#endif
