// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_BLSP1_BAM_CORE_H
#define NATIVE_BLSP1_BAM_CORE_H

#include "BoardConstants.h"

namespace blsp1bam {

bool registerInSizedWindow(u32 offset, u32 size);
bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);
bool addressInWindow(u32 address);

// Low 8 bits of the NDP REVISION word. The other bits are not the revision.
u32 revisionField(u32 word);

// True when the window answered and the low 8 bits are in 2..0x2f.
// All ones is an empty window. Zero is below BAM_MIN_VERSION.
bool revisionAccepted(u32 word);

} // namespace blsp1bam

#endif
