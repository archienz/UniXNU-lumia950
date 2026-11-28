// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_CCI_CORE_H
#define NATIVE_CCI_CORE_H

#include "BoardConstants.h"

namespace cci {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// Copies the version word. All ones is an empty window and returns false.
// A zero word is the older generation, and this still copies it.
bool versionWord(u32 value, u32 *version);

// True when the word is at or above the published threshold and is not
// all ones. The threshold is a split. It is not an exact chip id.
bool newerGeneration(u32 value);

} // namespace cci

#endif
