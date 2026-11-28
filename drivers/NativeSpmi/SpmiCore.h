// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one arbiter register this rung reads.
#ifndef NATIVE_SPMI_CORE_H
#define NATIVE_SPMI_CORE_H

#include "BoardConstants.h"

namespace spmi {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 version);

// True only for a value the window returned that is at least the v2 minimum.
// All ones is an empty window and is not v2.
bool arbiterIsV2(u32 version);

} // namespace spmi

#endif
