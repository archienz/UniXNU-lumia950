// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_QGIC2_CORE_H
#define NATIVE_QGIC2_CORE_H

#include "BoardConstants.h"

namespace qgic2 {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// Low 5 bits of GIC_DIST_CTR. The other bits are not the line field.
u32 itLinesField(u32 word);

// Writes the Linux line count. All ones is an empty window and returns
// false. A zero word is 32 lines.
bool irqLines(u32 word, u32 *lines);

// GICC_IIDR architecture field 2. All ones is an empty window.
bool cpuIidrIsV2(u32 word);

// Non-secure CPU-interface enable word. Group 1 only. GICC_CTLR is not written.
u32 nonSecureCpuEnable();

} // namespace qgic2

#endif
