// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one controller register this rung reads.
#ifndef NATIVE_DWC3_CORE_H
#define NATIVE_DWC3_CORE_H

#include "BoardConstants.h"

namespace dwc3 {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// True only when the window returned a word whose high half is 0x55330000.
// All ones is an empty window and is not the Synopsys ID.
bool synopsysId(u32 value);

// The low 16 bits are the revision only when synopsysId is true.
bool revisionOf(u32 value, u32 &revision);

} // namespace dwc3

#endif
