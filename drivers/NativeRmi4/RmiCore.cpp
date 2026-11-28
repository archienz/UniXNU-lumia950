// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "RmiCore.h"

namespace rmi {

bool registerInWindow(u32 offset)
{
    if ((offset & 3u) != 0u) {
        return false;
    }
    return offset <= kQupSize - 4u;
}

bool windowAnswers(u32 version)
{
    return version != kEmptyRegister;
}

bool miniCoreIsI2c(u32 config)
{
    return (config & kQupMiniCoreMask) == kQupMiniCoreI2c;
}

QupState qupState(u32 state)
{
    switch (state & kQupStateMask) {
    case kQupStateReset: return QupState::Reset;
    case kQupStateRun:   return QupState::Run;
    case kQupStatePause: return QupState::Pause;
    default:             return QupState::Other;
    }
}

bool stateValid(u32 state)
{
    return (state & kQupStateValid) != 0u;
}

const char *qupStateName(QupState state)
{
    switch (state) {
    case QupState::Reset: return "reset";
    case QupState::Run:   return "run";
    case QupState::Pause: return "pause";
    case QupState::Other: return "other";
    }
    return "other";
}

bool busActive(u32 status)
{
    return (status & kQupBusActive) != 0u;
}

bool busMaster(u32 status)
{
    return (status & kQupBusMaster) != 0u;
}

bool statusError(u32 status)
{
    return (status & kQupStatusErrMask) != 0u;
}

} // namespace rmi
