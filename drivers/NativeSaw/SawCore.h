// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_SAW_CORE_H
#define NATIVE_SAW_CORE_H

#include "BoardConstants.h"

namespace saw {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

u32 versionMajor(u32 value);
u32 versionMinor(u32 value);

// Writes the major and minor fields. All ones is an empty window and
// returns false. A zero word is not a published version, and this still
// returns the fields so the caller can refuse the pair.
bool versionFields(u32 value, u32 *major, u32 *minor);

// The published pairs are 2.1 and 3.0. A zero minor is legal only with
// major 3.
bool versionKnown(u32 major, u32 minor);

} // namespace saw

#endif
