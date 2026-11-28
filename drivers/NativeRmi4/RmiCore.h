// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of the QUP I2C registers this rung reads. Nothing here touches
// hardware, IOKit or XNU.
#ifndef NATIVE_RMI4_CORE_H
#define NATIVE_RMI4_CORE_H

#include "BoardConstants.h"

namespace rmi {

enum class QupState : u32 {
    Reset = 0,
    Run = 1,
    Pause = 3,
    Other = 4,
};

// A read of `offset` stays inside the mapped window.
bool registerInWindow(u32 offset);

// 0xffffffff is the value a missing window returns. It is not a version.
bool windowAnswers(u32 version);

// QUP_CONFIG bits 11:8. I2C is 2.
bool miniCoreIsI2c(u32 config);

// QUP_STATE bits 1:0. Bit 2 is the valid bit and is not part of the state.
QupState qupState(u32 state);
bool stateValid(u32 state);
const char *qupStateName(QupState state);

bool busActive(u32 status);
bool busMaster(u32 status);
bool statusError(u32 status);

} // namespace rmi

#endif
