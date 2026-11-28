// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the two words this rung reads.
#ifndef NATIVE_JTAG_FUSE_CORE_H
#define NATIVE_JTAG_FUSE_CORE_H

#include "BoardConstants.h"

namespace jtagfuse {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// Writes whether a v1 disable bit is set. Either all-ones word is an
// empty window and returns false. A zero pair means the bits are clear.
bool appsDebugDisabled(u32 config0, u32 config1, bool *disabled);

} // namespace jtagfuse

#endif
