// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the version word this rung reads.
#ifndef NATIVE_CSID_CORE_H
#define NATIVE_CSID_CORE_H

#include "BoardConstants.h"

namespace csid {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// True only for the qcom,csid-v3.1 table value 0x30010000.
// All ones is an empty window and is not that version.
bool csid31(u32 version);

} // namespace csid

#endif
