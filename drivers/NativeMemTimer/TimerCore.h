// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_MEM_TIMER_CORE_H
#define NATIVE_MEM_TIMER_CORE_H

#include "BoardConstants.h"

namespace memtimer {

bool registerInWindow(u32 offset);

// True when every reserved CNTTIDR bit is clear.
// All ones fails. A zero word passes.
bool windowAnswers(u32 value);

// Frame n is implemented when the window answered and bit 4n is set.
bool frameImplemented(u32 value, u32 frame);

// The virtual timer counts only on an implemented frame with bit 4n+1 set.
bool frameVirtual(u32 value, u32 frame);

u32 implementedFrames(u32 value);
u32 virtualFrames(u32 value);

} // namespace memtimer

#endif
