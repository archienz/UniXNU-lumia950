// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_TPDM_CORE_H
#define NATIVE_TPDM_CORE_H

#include "BoardConstants.h"

namespace tpdm {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// Writes the 32 dataset flags. All ones is an empty window and returns false.
// A zero word has no datasets.
bool datasets(u32 pidr, u32 *mask);

// Writes whether bit is set. Bit 32 and above is refused.
// Bits 0-5 have published names. Bits 6-31 are flags with no name.
bool datasetPresent(u32 pidr, u32 bit, bool *present);

// The published names are bits 0 through 5.
bool datasetNamed(u32 bit);

} // namespace tpdm

#endif
