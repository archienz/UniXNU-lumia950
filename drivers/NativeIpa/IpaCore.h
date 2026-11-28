// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the one word this rung reads.
#ifndef NATIVE_IPA_CORE_H
#define NATIVE_IPA_CORE_H

#include "BoardConstants.h"

namespace ipa {

bool registerInWindow(u32 offset);
bool windowAnswers(u32 value);

// True when the word is not all ones and is not zero.
// ipa_init_hw treats zero as no register access. All ones is an empty
// window. The header publishes no generation field in this word.
bool registerAccess(u32 version);

} // namespace ipa

#endif
