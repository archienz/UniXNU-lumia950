// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the version word this rung reads.
#ifndef NATIVE_SLIM_CORE_H
#define NATIVE_SLIM_CORE_H

#include "BoardConstants.h"

namespace slim {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// The high 16 bits are a generation only when the window answered and
// that half is not zero. All ones is an empty window.
bool generationOf(u32 word, u32 &generation);

// A published generation selects the V2 NGD block in the Linux driver.
// All ones does not. A zero high half does not.
bool selectsV2(u32 word);

// Block offset inside slimbus_physical. cell-index 1 is the odd block.
// The power-up path reads NGD_STATUS in this block and then writes
// NGD_CFG. This rung does not call this function.
u32 ngdBlock(u32 cellIndex, bool versionTwo);

} // namespace slim

#endif
