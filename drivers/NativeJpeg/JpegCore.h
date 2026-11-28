// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_JPEG_CORE_H
#define NATIVE_JPEG_CORE_H

#include "BoardConstants.h"

namespace jpeg {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// Copies the version word. All ones is an empty window and returns false.
// A zero word is not a published version, and this still copies it so the
// caller can refuse the value.
bool versionWord(u32 value, u32 *version);

// The published values are JPEG_8974_V1, JPEG_8974_V2, and JPEG_8994.
bool versionKnown(u32 value);

} // namespace jpeg

#endif
