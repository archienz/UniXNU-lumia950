// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the version word this rung reads.
#ifndef NATIVE_QCE_CORE_H
#define NATIVE_QCE_CORE_H

#include "BoardConstants.h"

namespace qce {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// True only when the window returned a word whose major field is 5.
// All ones is an empty window and is not crypto 5.
bool crypto5(u32 version);

// Minor and step are published only when crypto5 is true.
bool revisionOf(u32 version, u32 &major, u32 &minor, u32 &step);

} // namespace qce

#endif
