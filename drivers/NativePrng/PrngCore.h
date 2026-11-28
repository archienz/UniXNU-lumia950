// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_PRNG_CORE_H
#define NATIVE_PRNG_CORE_H

#include "BoardConstants.h"

namespace prng {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// True when the window answered and PRNG_HW_ENABLE is set.
// A zero word answered and the enable bit is clear.
bool hardwareEnabled(u32 config);

} // namespace prng

#endif
