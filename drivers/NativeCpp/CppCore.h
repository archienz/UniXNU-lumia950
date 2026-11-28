// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_CPP_CORE_H
#define NATIVE_CPP_CORE_H

#include "BoardConstants.h"

namespace cpp {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// Copies the version word. All ones is an empty window and returns false.
// A zero word is not a published version, and this still copies it so the
// caller can refuse the value.
bool versionWord(u32 value, u32 *version);

// The published hardware versions are 1.1.0, 1.1.1, 2.0.0, 4.0.0, 4.1.0,
// 5.0.0, and 5.1.0. This does not read the VBIF window, so 4.1.0 stays
// 4.1.0.
bool versionKnown(u32 value);

} // namespace cpp

#endif
