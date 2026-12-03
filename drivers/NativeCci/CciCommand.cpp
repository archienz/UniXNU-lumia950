// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "CciCommand.h"

namespace cci {

namespace {

bool ready(u32 *word)
{
    if (!word) {
        return false;
    }
    *word = 0;
    return true;
}

bool low14Step(u32 field, u32 half, u32 raw, u32 *word)
{
    return ready(word) && field <= 0x4000u && half >= 1u && half <= 0xffffu && raw <= 0x4000u;
}

} // namespace

bool packType1(u32 first, u32 second, u32 *word)
{
    if (!ready(word) || first >= kCommandByteLimit || second > 0xffu) {
        return false;
    }
    u32 packed = second | ((first & 3u) << 15);
    packed &= ~1u;
    *word = 1u | (packed << 3);
    return true;
}

bool fillerType1(u32 transferByte, u32 *word)
{
    return packType1(0u, transferByte, word);
}

bool packType0x20(u32 value, u32 *word)
{
    if (!ready(word) || value >= kCommandByteLimit) {
        return false;
    }
    *word = 1u | ((value & 3u) << 4);
    return true;
}

bool packType2(u32 field, u32 half, u32 raw, u32 *word)
{
    if (!low14Step(field, half, raw, word)) {
        return false;
    }
    u32 bits = field & 0x3fffu;
    if (bits == 0u) {
        bits = 1u;
    }
    *word = (bits << 4) | 3u;
    return true;
}

bool packType0x40(u32 field, u32 half, u32 raw, u32 *word)
{
    if (!low14Step(field, half, raw, word)) {
        return false;
    }
    *word = ((field & 0x3fffu) << 4) | 3u;
    return true;
}

bool stepAfterType1(u32 type, u32 priorType1Word)
{
    if ((type == 2u || type == 8u) && priorType1Word == 0u) {
        return false;
    }
    return true;
}

bool stepCount(u32 byteLength, u32 *count)
{
    if (count) {
        *count = 0u;
    }
    if (!count) {
        return false;
    }
    u32 steps = byteLength / kStepBytes;
    if (steps == 0u) {
        return false;
    }
    *count = steps;
    return true;
}

bool stepWalkAccepted(u32 requested, u32 finished)
{
    return requested != 0u && finished == requested;
}

bool serviceCode(u32 code, u32 *kind)
{
    if (kind) {
        *kind = kServiceOutside;
    }
    if (!kind) {
        return false;
    }
    if (code < kServiceBase || code >= kServiceBase + kServiceCount) {
        return true;
    }
    if (code == kServiceReadCode) {
        *kind = kServiceReadOp;
    } else if (code == kServiceWriteCode) {
        *kind = kServiceWriteOp;
    } else if (code == kServiceSteps0Code) {
        *kind = kServiceSteps0Op;
    } else if (code == kServiceSteps1Code) {
        *kind = kServiceSteps1Op;
    } else if (code == kServiceType4Code) {
        *kind = kServiceType4Op;
    } else if (code == kServiceFailCode) {
        *kind = kServiceFailOp;
    } else if (code == kServiceLengthCode) {
        *kind = kServiceLengthOp;
    } else if (code == kServiceWaitCode) {
        *kind = kServiceWaitOp;
    } else if (code == kServiceIndexCode) {
        *kind = kServiceIndexOp;
    } else if (code == kServiceEightCode) {
        *kind = kServiceEightOp;
    } else if (code == kServiceByteCode) {
        *kind = kServiceByteOp;
    } else if (code == kServiceRequestCode) {
        *kind = kServiceRequestOp;
    } else if (code == kServiceSettleCode) {
        *kind = kServiceSettleOp;
    } else if (code == kServiceCopyCode) {
        *kind = kServiceCopyOp;
    } else if (code == kServiceRecordCopyCode) {
        *kind = kServiceRecordCopyOp;
    } else if (code == kServiceOpenCode) {
        *kind = kServiceOpenOp;
    } else if (code == kServiceReleaseCode) {
        *kind = kServiceReleaseOp;
    } else if (code == kServiceListCode) {
        *kind = kServiceListOp;
    } else if (code == kServiceGyroCode) {
        *kind = kServiceGyroOp;
    } else if (code == kServiceGyroCloseCode) {
        *kind = kServiceGyroCloseOp;
    } else if (code == kServiceGyroInfoCode) {
        *kind = kServiceGyroInfoOp;
    } else if (code == kServiceGyroActionCode) {
        *kind = kServiceGyroActionOp;
    } else if (code == kServiceGyroActionTwoCode) {
        *kind = kServiceGyroActionTwoOp;
    } else if (code == kServiceGyroStampCode) {
        *kind = kServiceGyroStampOp;
    } else if (code == kServiceGyroStampZeroCode) {
        *kind = kServiceGyroStampZeroOp;
    } else if (code == kServiceGpioWriteCode) {
        *kind = kServiceGpioWriteOp;
    } else if (code == kServiceGpioReadCode) {
        *kind = kServiceGpioReadOp;
    } else {
        *kind = kServiceUnclassified;
    }
    return true;
}

bool recordSelector(u32 selector)
{
    return selector <= 1u;
}

bool serviceCount(u32 count, u32 drop, u32 *next, u32 *edge)
{
    if (next) {
        *next = 0u;
    }
    if (edge) {
        *edge = 0u;
    }
    if (!next || !edge || drop > 1u) {
        return false;
    }
    if (drop == 0u) {
        *next = count + 1u;
        *edge = *next == 1u ? 1u : 0u;
    } else {
        *next = count - 1u;
        *edge = *next == 0u ? 1u : 0u;
    }
    return true;
}

bool lengthAccepts(u32 start, u32 length)
{
    if (start > 0xffu || length < 1u) {
        return false;
    }
    if (start == 0u && length > kServiceLengthLimit) {
        return false;
    }
    return true;
}

bool waitDeadline(u32 timeoutMs, u32 *low, u32 *high, u32 *limited)
{
    if (low) {
        *low = 0u;
    }
    if (high) {
        *high = 0u;
    }
    if (limited) {
        *limited = 0u;
    }
    if (!low || !high || !limited) {
        return false;
    }
    if (timeoutMs == kWaitNoLimit) {
        return true;
    }
    u32 product = timeoutMs * kWaitScale;
    *low = 0u - product;
    *high = product == 0u ? 0u : 0xffffffffu;
    *limited = 1u;
    return true;
}

bool waitResult(u32 raw, u32 *mapped)
{
    if (mapped) {
        *mapped = 0u;
    }
    if (!mapped) {
        return false;
    }
    if (raw == 0u) {
        *mapped = 0u;
    } else if (raw == kWaitTimeoutRaw) {
        *mapped = kWaitTimeoutCode;
    } else {
        *mapped = 1u;
    }
    return *mapped == 0u;
}

bool indexAccepts(u32 present, u32 index)
{
    if (present == 0u) {
        return true;
    }
    return index < kIndexLimit || index >= 0x80000000u;
}

bool eightAccepts(u32 transferPresent, u32 objectPresent, u32 savedPresent,
                  u32 length)
{
    return transferPresent != 0u && length == kEightLength && objectPresent != 0u
        && savedPresent != 0u;
}

bool byteSlot(u32 transferPresent, u32 objectPresent, u32 savedPresent,
              u32 byte, u32 *slot, u32 *clears)
{
    if (slot) {
        *slot = 0u;
    }
    if (clears) {
        *clears = 0u;
    }
    if (!slot || !clears || transferPresent == 0u || objectPresent == 0u
        || savedPresent == 0u || byte > 0xffu) {
        return false;
    }
    if (byte < kByteSlots) {
        *slot = byte;
        *clears = 1u;
    }
    return true;
}

bool requestReady(u32 transferPresent, u32 recordPresent, u32 request,
                  u32 busy, u32 waitResult)
{
    return transferPresent != 0u && recordPresent != 0u && request != 0u
        && busy == 0u && waitResult == 0u;
}

bool settleAccepts(u32 recordPresent, u32 innerPresent, u32 busy,
                   u32 waitResult)
{
    if (recordPresent == 0u || innerPresent == 0u) {
        return false;
    }
    if (busy == 0u) {
        return true;
    }
    return waitResult == 0u;
}

bool copyWord(u32 present, u32 value, u32 *out, u32 *wrote)
{
    if (wrote) {
        *wrote = 0u;
    }
    if (!wrote) {
        return false;
    }
    if (present == 0u) {
        return true;
    }
    if (!out) {
        return false;
    }
    *out = value;
    *wrote = 1u;
    return true;
}

bool copyRecordWord(u32 present, u32 value, u32 *out, u32 *wrote)
{
    if (wrote) {
        *wrote = 0u;
    }
    if (!wrote) {
        return false;
    }
    if (present == 0u) {
        return true;
    }
    if (!out) {
        return false;
    }
    *out = value;
    *wrote = 1u;
    return true;
}

bool opensAccept(u32 present, u32 first, u32 second, u32 third)
{
    if (present == 0u) {
        return true;
    }
    return first == 0u && second == 0u && third == 0u;
}

bool releaseCount(u32 first, u32 second, u32 third, u32 *count)
{
    if (count) {
        *count = 0u;
    }
    if (!count) {
        return false;
    }
    u32 present = 0u;
    if (first != 0u) {
        present += 1u;
    }
    if (second != 0u) {
        present += 1u;
    }
    if (third != 0u) {
        present += 1u;
    }
    *count = present;
    return true;
}

bool listAccepts(u32 transferPresent, u32 recordPresent, u32 innerPresent,
                 u32 primary, u32 fallback)
{
    if (transferPresent == 0u || recordPresent == 0u || innerPresent == 0u) {
        return false;
    }
    if (primary != 0u) {
        return false;
    }
    return fallback == 0u;
}

bool gyroOpenAccepts(u32 present, u32 result)
{
    if (present == 0u) {
        return true;
    }
    return result < 0x80000000u;
}

bool gyroCloseAccepts(u32 present, u32 result)
{
    if (present == 0u) {
        return true;
    }
    return result < 0x80000000u;
}

bool gyroInfoAccepts(u32 result)
{
    return result < 0x80000000u;
}

bool gyroActionAccepts(u32 present, u32 result)
{
    if (present == 0u) {
        return true;
    }
    return result < 0x80000000u;
}

bool gyroActionTwoAccepts(u32 present, u32 result)
{
    if (present == 0u) {
        return true;
    }
    return result < 0x80000000u;
}

bool gyroStampAccepts(u32 result)
{
    return result < 0x80000000u;
}

bool gyroStampZeroAccepts(u32 result)
{
    return result < 0x80000000u;
}

bool gpioWriteReports(u32 present, u32 *called)
{
    if (called) {
        *called = 0u;
    }
    if (!called) {
        return false;
    }
    if (present != 0u) {
        *called = 1u;
    }
    return true;
}

bool gpioReadReports(u32 present, u32 *called)
{
    if (called) {
        *called = 0u;
    }
    if (!called) {
        return false;
    }
    if (present != 0u) {
        *called = 1u;
    }
    return true;
}

bool interruptAccepts(u32 registered)
{
    return registered < 0x80000000u;
}

bool workLevelAllows(u32 level)
{
    return level >= kDispatchLevel;
}

bool workIndexAllows(u32 index)
{
    return index < kWorkIndexLimit || index >= 0x80000000u;
}

bool workCallbackPresent(u32 callback)
{
    return callback != 0u;
}

bool workCreateAccepts(u32 created)
{
    return created < 0x80000000u;
}

bool savedInterruptRuns(u32 callback)
{
    return callback != 0u;
}

bool outputLengthAccepts(u32 length, u32 result)
{
    if (length == 0u) {
        return true;
    }
    return result < 0x80000000u;
}

bool inputLengthAccepts(u32 length, u32 result)
{
    if (length == 0u) {
        return true;
    }
    return result < 0x80000000u;
}

bool platformCommand(u32 command, u32 *kind)
{
    if (kind) {
        *kind = kPlatformUnsupported;
    }
    if (!kind) {
        return false;
    }
    if (command == kPrivateInterfaceCommand) {
        *kind = kPlatformPrivate;
        return true;
    }
    if (command == kFunctionTableCommand) {
        *kind = kPlatformTable;
        return true;
    }
    return false;
}

bool privateOutputPresent(u32 output)
{
    return output != 0u;
}

bool tableOutputPresent(u32 output)
{
    return output != 0u;
}

bool traceContextPresent(u32 context)
{
    return context != 0u;
}

bool traceEnable(u32 enabled, u32 *action)
{
    if (action) {
        *action = kTraceIgnore;
    }
    if (!action) {
        return false;
    }
    if (enabled == kTraceOff) {
        *action = kTraceClear;
        return true;
    }
    if (enabled == kTraceOn) {
        *action = kTraceStore;
        return true;
    }
    return false;
}

bool traceCountContinues(u32 count)
{
    return count != 0u;
}

bool traceLevelKeeps(u32 entryLevel, u32 sessionLevel)
{
    if (entryLevel <= sessionLevel) {
        return true;
    }
    return sessionLevel == 0u;
}

bool traceZeroKeywordKeeps(u32 low, u32 high)
{
    return (low | high) == 0u;
}

bool traceMatchAny(u32 eventLow, u32 eventHigh, u32 maskLow, u32 maskHigh)
{
    return ((eventLow & maskLow) | (eventHigh & maskHigh)) != 0u;
}

bool traceMatchAll(u32 eventLow, u32 eventHigh, u32 maskLow, u32 maskHigh)
{
    return (eventLow & maskLow) == maskLow && (eventHigh & maskHigh) == maskHigh;
}

bool traceRegisterNeeded(u32 low, u32 high)
{
    return (low | high) == 0u;
}

bool traceMessage(u32 present, u32 measured, u32 *kind, u32 *length)
{
    if (kind) {
        *kind = 0u;
    }
    if (length) {
        *length = 0u;
    }
    if (!kind || !length) {
        return false;
    }
    if (present == 0u) {
        *kind = kTraceMessageMissing;
        *length = kTraceMissingLength;
        return true;
    }
    *kind = kTraceMessagePresent;
    *length = measured + 1u;
    return true;
}

bool powerActivateOnFirst(u32 newCount)
{
    return newCount == 1u;
}

bool powerIdleOnLast(u32 newCount)
{
    return newCount == 0u;
}

bool powerBlockPresent(u32 block)
{
    return block != 0u;
}

bool powerComponentPresent(u32 block)
{
    return block != 0u;
}

bool powerRegisterAccepts(u32 status)
{
    return status < 0x80000000u;
}

bool powerLatency(u32 low, u32 high, u32 *outLow, u32 *outHigh)
{
    if (!outLow || !outHigh) {
        return false;
    }
    *outLow = low + 1u;
    *outHigh = high + ((low == 0xffffffffu) ? 1u : 0u);
    return true;
}

bool powerResidency(u32 low, u32 high, u32 *outLow, u32 *outHigh)
{
    if (!outLow || !outHigh) {
        return false;
    }
    *outLow = low + 1u;
    *outHigh = high + ((low == 0xffffffffu) ? 1u : 0u);
    return true;
}

bool powerControlClearsCount(u32 *bytesReturned)
{
    if (!bytesReturned) {
        return false;
    }
    *bytesReturned = 0u;
    return true;
}

bool powerControlCodePresent(u32 code)
{
    return code != 0u;
}

bool powerControlInputPresent(u32 input)
{
    return input != 0u;
}

bool powerControlInputSized(u32 size)
{
    return size == 0x14u;
}

bool powerControlWordClear(u32 word)
{
    return word == 0u;
}

bool powerControlWordTwo(u32 word)
{
    return word == 2u;
}

bool powerControlPointerPresent(u32 pointer)
{
    return pointer != 0u;
}

bool powerControlFreesPointer(u32 pointer, u32 *block, u32 *tag)
{
    if (!pointer || !block || !tag) {
        return false;
    }
    *block = pointer;
    *tag = kPowerPoolTag;
    return true;
}

bool powerControlStoresTwo(u32 *state)
{
    if (!state) {
        return false;
    }
    *state = 2u;
    return true;
}

bool powerControlCountActive(u32 count)
{
    return count != 0u;
}

bool powerControlBlockPresent(u32 block)
{
    return block != 0u;
}

bool powerControlIrqlWord(u32 irql, u32 block, u32 *stored)
{
    if (!stored) {
        return false;
    }
    *stored = (irql == 0u) ? 0u : block;
    return true;
}

bool powerControlSendAccepts(u32 status)
{
    return status < 0x80000000u;
}

bool powerControlSendFrees(u32 status, u32 block, u32 *freed, u32 *tag)
{
    if (status < 0x80000000u || !block || !freed || !tag) {
        return false;
    }
    *freed = block;
    *tag = kPowerPoolTag;
    return true;
}

bool powerControlReplyThree(u32 word)
{
    return word == 3u;
}

bool powerControlReplyOne(u32 word)
{
    return word == 1u;
}

bool powerControlWaitContinues(u32 iteration)
{
    return iteration < 1000u;
}

bool powerControlWaitSeesOne(u32 word)
{
    return word == 1u;
}

bool powerControlWaitStalls(u32 microseconds)
{
    return microseconds == 20u;
}

bool powerControlWaitRecordsElapsed(u32 iteration)
{
    return iteration != 1000u;
}

u32 powerControlWaitElapsed(u32 iteration)
{
    return iteration * 20u;
}

bool cciNullPointer(u32 object)
{
    return object == 0u;
}

bool cciNullArgument(u32 argument)
{
    return argument == 0u;
}

bool cciNullPointerResult(u32 result)
{
    return result == kCciNullPointer;
}

bool cciCallContinues(u32 result)
{
    return result == 0u;
}

bool cciValueContinues(u32 value)
{
    return value >= 1u;
}

bool cciByteContinues(u32 value)
{
    return value == 1u || value == 2u;
}

bool cciBadParamResult(u32 result)
{
    return result == kCciBadParam;
}

bool cciAcceptedPassesZero(u32 flag)
{
    return flag == 0u;
}

bool cciSetupSkips(u32 word)
{
    return word == 2u;
}

bool cciSetupCopies(u32 destinationBytes, u32 count)
{
    return destinationBytes == 32u && count == 32u;
}

bool cciSetupStoresZero(u32 value)
{
    return value == 0u;
}

bool cciSetupClearsPair(u32 first, u32 second)
{
    return first == 0u && second == 0u;
}

bool cciNextContinues(u32 result)
{
    return result == 0u;
}

u32 cciKeepSmaller(u32 first, u32 second)
{
    if (static_cast<int>(second) < static_cast<int>(first)) {
        return second;
    }
    return first;
}

bool cciSkipsWhenSet(u32 word)
{
    return word != 0u;
}

bool cciPositiveContinues(u32 value)
{
    return static_cast<int>(value) > 0;
}

bool cciPositiveZeroContinues(u32 word)
{
    return word == 0u;
}

bool cciPositiveStores(u32 six, u32 one)
{
    return six == 6u && one == 1u;
}

bool cciPositiveClears(u32 value)
{
    return value == 0u;
}

bool cciPositiveClearsPair(u32 first, u32 second)
{
    return first == 0u && second == 0u;
}

u32 cciSignHalf(u32 half)
{
    const u32 low = half & 0xffffu;
    if (low >= 0x8000u) {
        return low | 0xffff0000u;
    }
    return low;
}

bool cciCallFirstMissing(u32 argument)
{
    return argument == 0u;
}

bool cciCallSecondMissing(u32 argument)
{
    return argument == 0u;
}

bool cciCallMissingResult(u32 result)
{
    return result == kCciCallMissing;
}

bool cciCallMissingStores(u32 stored)
{
    return stored == kCciCallMissing;
}

bool cciCallByteSkips(u32 value)
{
    return value != 0u;
}

bool cciCallSumContinues(u32 later, u32 earlier, u32 added)
{
    return later >= earlier + added;
}

bool cciCallSumStores(u32 stored)
{
    return stored == kCciBadParam;
}

bool cciCallSumResult(u32 result)
{
    return result == kCciBadParam;
}

bool cciCallContinueStores(u32 stored)
{
    return stored == kCciCallContinue;
}

bool cciCallContinueClears(u32 value)
{
    return value == 0u;
}

bool cciCallContinueByteSkips(u32 value)
{
    return value == 0u;
}

bool cciCallWordSkips(u32 value)
{
    return value != 0u;
}

bool cciCallZeroSumContinues(u32 earlier, u32 added, u32 later)
{
    return earlier + added >= later;
}

bool cciCallCoveringPassesSum(u32 third, u32 earlier, u32 added)
{
    return third == earlier + added;
}

bool cciCallCoveringAddsOne(u32 value, u32 word)
{
    return value == word + 1u;
}

bool cciCallCoveringStoresOne(u32 stored, u32 again, u32 word)
{
    u32 increased = word + 1u;
    return stored == increased && again == increased;
}

bool cciCallCoveringAddsByte(u32 value, u32 byte)
{
    return value == byte + 1u;
}

bool cciCallCoveringStoresByte(u32 stored, u32 byte)
{
    return stored == ((byte + 1u) & 0xffu);
}

bool cciCallCoveringCopies(u32 stored, u32 word)
{
    return stored == word;
}

bool cciCallPairLeaves(u32 first, u32 second)
{
    return first >= second;
}

bool cciCallPairIndexes(u32 index, u32 first)
{
    return index == first;
}

bool cciCallPairAdvances(u32 stored, u32 index)
{
    return stored == index + 1u;
}

bool cciCallPairPassesIndex(u32 third, u32 index)
{
    return third == index;
}

bool cciCallPairAddsOne(u32 stored, u32 word)
{
    return stored == word + 1u;
}

bool cciCallPairRepeats()
{
    return true;
}

bool cciCallPairStores(u32 stored)
{
    return stored == 0u;
}

bool cciCallPairResult(u32 result)
{
    return result == 0u;
}

bool cciCallNonzeroSumContinues(u32 earlier, u32 added, u32 later)
{
    return earlier + added >= later;
}

bool cciCallNonzeroPasses(u32 first, u32 object, u32 second, u32 third)
{
    return first == object && second == third;
}

bool cciCallNonzeroWordSkips(u32 word)
{
    return word == 0u;
}

bool cciCallZeroSubtracts(u32 difference, u32 first, u32 second)
{
    return difference == first - second;
}

bool cciCallZeroStoresDifference(u32 stored, u32 again, u32 first, u32 second)
{
    return stored == first - second && again == second;
}

bool cciCallNextWordSkips(u32 word)
{
    return word != 0u;
}

bool cciCallZeroNextStores(u32 stored, u32 beside, u32 word)
{
    return stored == 0u && beside == word;
}

bool cciCallZeroNextRepeats()
{
    return true;
}

bool cciCallNextPassesSecond(u32 third, u32 second)
{
    return third == second;
}

bool cciCallNextStoresOne(u32 stored)
{
    return stored == kCciCallContinue;
}

bool cciCallNextAddsByte(u32 value, u32 byte)
{
    return value == byte + 1u;
}

bool cciCallNextStoresByte(u32 stored, u32 byte)
{
    return stored == ((byte + 1u) & 0xffu);
}

bool cciCallNextEntersCompare()
{
    return true;
}

bool cciCallNonzeroReturns(u32 result, u32 word)
{
    return word != 0u && result == word;
}

bool cciCallSecondSkips(u32 word)
{
    return word == 0u;
}

bool cciCallSecondReturns(u32 result, u32 word)
{
    return word != 0u && result == word;
}

bool cciCallZeroFollowSkips(u32 word)
{
    return word == 0u;
}

bool cciCallZeroPathNextSkips(u32 word)
{
    return word == 0u;
}

bool cciCallZeroScales(u32 product, u32 index)
{
    return product == index * 5u;
}

bool cciCallZeroStrides(u32 address, u32 base, u32 product)
{
    return address == base + (product << 2);
}

bool cciCallZeroPasses(u32 first, u32 pointer, u32 second, u32 word)
{
    return first == pointer && second == word;
}

bool cciCallZeroAdds(u32 value, u32 word)
{
    return value == word + 1u;
}

bool cciCallZeroBarrier()
{
    return true;
}

bool cciCallZeroStores(u32 stored, u32 value)
{
    return stored == value;
}

bool cciCallZeroClears(u32 stored)
{
    return stored == 0u;
}

bool cciCallZeroCopyBarrier()
{
    return true;
}

bool cciCallZeroCopies(u32 stored, u32 word)
{
    return stored == word;
}

bool cciCallZeroScalesAgain(u32 product, u32 index)
{
    return product == index * 5u;
}

bool cciCallZeroStridesAgain(u32 second, u32 base, u32 product)
{
    return second == base + (product << 2);
}

bool cciCallZeroStoresResult(u32 stored, u32 result)
{
    return stored == result;
}

bool cciCallZeroResultSkips(u32 word)
{
    return word != 0u;
}

bool cciCallZeroStayClears(u32 stored)
{
    return stored == 0u;
}

bool cciCallZeroReloads(u32 result, u32 word)
{
    return result == word;
}

bool cciCallStoreBarrier()
{
    return true;
}

bool cciCallStoresSecond(u32 stored, u32 second)
{
    return stored == second;
}

bool cciCallStoreBarrierAgain()
{
    return true;
}

bool cciCallStoresSecondAgain(u32 stored, u32 second)
{
    return stored == second;
}

bool cciCallObjectWordSkips(u32 word)
{
    return word != 0u;
}

bool cciCallObjectStayReturns()
{
    return true;
}

bool cciCallSix(u32 first)
{
    return first == 6u;
}

bool cciCallSixStores(u32 stored, u32 result)
{
    return stored == result;
}

bool cciCallSixStoresAgain(u32 stored, u32 result)
{
    return stored == result;
}

bool cciCallSixAdds(u32 sum, u32 word, u32 result)
{
    return sum == word + result;
}

bool cciCallSixSumStores(u32 stored, u32 sum)
{
    return stored == sum;
}

bool cciCallSixAddsAgain(u32 sum, u32 stored, u32 word)
{
    return sum == stored + word;
}

bool cciCallSixLoopStores(u32 stored, u32 sum)
{
    return stored == sum;
}

bool cciCallSixGrows(u32 sum, u32 word, u32 added)
{
    return sum == word + added;
}

bool cciCallSixCounts(u32 value, u32 count)
{
    return value == count + 1u;
}

bool cciCallSixCountByte(u32 kept, u32 value)
{
    return kept == (value & 0xffu);
}

bool cciCallSixCountContinues(u32 count)
{
    return count < 2u;
}

bool cciCallSixWordContinues(u32 word)
{
    return static_cast<int>(word) > 0;
}

bool cciCallSixStayAdds(u32 sum, u32 stored, u32 word)
{
    return sum == stored + word;
}

bool cciCallSixStayStores(u32 stored, u32 sum)
{
    return stored == sum;
}

bool cciCallSixStayGrows(u32 sum, u32 word, u32 added)
{
    return sum == word + added;
}

bool cciCallSixStayCounts(u32 value, u32 count)
{
    return value == count + 1u;
}

bool cciCallSixStayCountByte(u32 kept, u32 value)
{
    return kept == (value & 0xffu);
}

bool cciCallSixStayIndex(u32 index, u32 byte)
{
    return index == byte;
}

bool cciCallSixStayBelow(u32 count, u32 word)
{
    return static_cast<int>(count) < static_cast<int>(word);
}

bool cciCallSixLeaveSkips(u32 word)
{
    return word == 0u;
}

bool cciCallSixLeaveAdds(u32 sum, u32 stored, u32 word)
{
    return sum == stored + word;
}

bool cciCallSixLeaveStores(u32 stored, u32 sum)
{
    return stored == sum;
}

bool cciCallSixLeaveGrows(u32 sum, u32 word, u32 added)
{
    return sum == word + added;
}

bool cciCallSixLeaveCounts(u32 value, u32 count)
{
    return value == count + 1u;
}

bool cciCallSixLeaveCountByte(u32 kept, u32 value)
{
    return kept == (value & 0xffu);
}

bool cciCallSixLeaveIndex(u32 index, u32 byte)
{
    return index == byte;
}

bool cciCallSixLeaveDiffers(u32 count, u32 word)
{
    return count != word;
}

bool cciCallSixNextSkips(u32 word)
{
    return word == 0u;
}

bool cciCallSixNextAdds(u32 sum, u32 stored, u32 word)
{
    return sum == stored + word;
}

bool cciCallSixNextStores(u32 stored, u32 sum)
{
    return stored == sum;
}

bool cciCallSixNextGrows(u32 sum, u32 word, u32 added)
{
    return sum == word + added;
}

bool cciCallSixNextCounts(u32 value, u32 count)
{
    return value == count + 1u;
}

bool cciCallSixNextCountByte(u32 kept, u32 value)
{
    return kept == (value & 0xffu);
}

bool cciCallSixNextIndex(u32 index, u32 byte)
{
    return index == byte;
}

bool cciCallSixNextDiffers(u32 count, u32 word)
{
    return count != word;
}

bool cciCallSixHighPath(u32 word)
{
    return word >= 0x10020001u;
}

bool cciCallSixSelectedStores(u32 stored, u32 word)
{
    return stored == word;
}

bool cciCallSixSelectedByte(u32 stored)
{
    return stored == 0u;
}

bool cciCallSixSelectedReturns()
{
    return true;
}

bool cciCallFirstZero(u32 stored)
{
    return stored == 0u;
}

bool cciCallFirstZeroAgain(u32 stored)
{
    return stored == 0u;
}

bool cciCallFirstSkips(u32 word)
{
    return word == 0u;
}

bool cciCallFirstStayZero(u32 stored)
{
    return stored == 0u;
}

bool cciCallFirstStayCounts(u32 value, u32 count)
{
    return value == count + 1u;
}

bool cciCallFirstStayCountByte(u32 kept, u32 value)
{
    return kept == (value & 0xffu);
}

bool cciCallFirstStayIndex(u32 index, u32 byte)
{
    return index == byte;
}

bool cciCallFirstStayDiffers(u32 count, u32 word)
{
    return count != word;
}

bool cciCallFirstDifferSkips(u32 word)
{
    return word == 0u;
}

bool cciCallFollowStayZero(u32 stored)
{
    return stored == 0u;
}

bool cciCallFollowStayCounts(u32 value, u32 count)
{
    return value == count + 1u;
}

bool cciCallFollowStayCountByte(u32 kept, u32 value)
{
    return kept == (value & 0xffu);
}

bool cciCallFollowStayIndex(u32 index, u32 byte)
{
    return index == byte;
}

bool cciCallFollowStayDiffers(u32 count, u32 word)
{
    return count != word;
}

bool cciCallFollowLeaveZero(u32 stored)
{
    return stored == 0u;
}

bool cciCallFollowLeaveZeroAgain(u32 stored)
{
    return stored == 0u;
}

bool cciCallFollowLeaveCounts(u32 value, u32 count)
{
    return value == count + 1u;
}

bool cciCallFollowLeaveCountByte(u32 kept, u32 value)
{
    return kept == (value & 0xffu);
}

bool cciCallFollowLeaveCopied(u32 count, u32 byte)
{
    return count == byte;
}

bool cciCallFollowLeaveBelow(u32 byte)
{
    return byte < 2u;
}

bool cciCallFollowLeavePositive(u32 word)
{
    return static_cast<int>(word) > 0;
}

bool cciCallFollowPositiveZero(u32 stored)
{
    return stored == 0u;
}

bool cciCallFollowPositiveCounts(u32 value, u32 count)
{
    return value == count + 1u;
}

bool cciCallFollowPositiveCountByte(u32 kept, u32 value)
{
    return kept == (value & 0xffu);
}

bool cciCallFollowPositiveIndex(u32 index, u32 byte)
{
    return index == byte;
}

bool cciCallFollowPositiveBelow(u32 count, u32 word)
{
    return static_cast<int>(count) < static_cast<int>(word);
}

bool cciCallFollowPositiveReturns()
{
    return true;
}

bool cciCallTailZero(u32 passed)
{
    return passed == 0u;
}

bool cciCallTailContinues()
{
    return true;
}

bool cciCallThirdStores(u32 stored, u32 argument)
{
    return stored == argument;
}

bool cciCallFirstKept(u32 kept, u32 argument)
{
    return kept == argument;
}

bool cciCallHighBitLimit(u32 limit)
{
    return limit == ~0x80000000u;
}

bool cciCallLimitSkips(u32 word)
{
    return word == 0u;
}

bool cciCallLimitHigh(u32 word)
{
    return word > ~0x80000000u;
}

bool cciCallLimitLowDecreases(u32 value, u32 decreased)
{
    return decreased == value - 1u;
}

bool cciCallLimitLowCopied(u32 copied, u32 decreased)
{
    return copied == decreased;
}

bool cciCallLimitLowPrepares()
{
    return true;
}

bool cciCallLimitLowContinues()
{
    return true;
}

bool cciCallLimitLowNegative(u32 result)
{
    return static_cast<int>(result) < 0;
}

bool cciCallLimitLowHigher(u32 result, u32 decreased)
{
    return result > decreased;
}

bool cciCallLimitLowDiffers(u32 result, u32 decreased)
{
    return result != decreased;
}

bool cciCallLimitLowEqualZero(u32 stored)
{
    return stored == 0u;
}

bool cciCallLimitLowEqualContinues()
{
    return true;
}

bool cciCallLimitJoinSkips(u32 argument)
{
    return argument == 0u;
}

bool cciCallLimitJoinCopies(u32 copied, u32 limit)
{
    return copied == limit;
}

bool cciCallLimitJoinClears(u32 value)
{
    return value == 0u;
}

u32 cciCallLimitJoinSignByte(u32 byte)
{
    const u32 low = byte & 0xffu;
    if (low >= 0x80u) {
        return low | 0xffffff00u;
    }
    return low;
}

bool cciCallLimitJoinByteSkips(u32 value)
{
    return value == 0;
}

bool cciCallLimitJoinDecreases(u32 limit, u32 decreased)
{
    return decreased == limit - 1u;
}

bool cciCallLimitJoinWalkRepeats(u32 limit)
{
    return limit != 0u;
}

bool cciCallLimitJoinRemainderHigh(u32 limit)
{
    return limit != 0u;
}

bool cciCallLimitJoinExhaustZero(u32 value)
{
    return value == 0u;
}

bool cciCallLimitJoinRemainderDiff(u32 result, u32 limit, u32 remainder)
{
    return result == limit - remainder;
}

bool cciCallLimitJoinRemainderContinues()
{
    return true;
}

bool cciCallLimitJoinRemainderCompares(u32 value)
{
    return value == 0u;
}

u32 cciCallLimitJoinRemainderKeeps(u32 compared, u32 stored)
{
    if ((int)compared < 0) {
        return 0u;
    }
    return stored;
}

u32 cciCallLimitJoinRemainderReturns(u32 stored)
{
    return stored;
}

bool cciCallLimitJoinRemainderPops()
{
    return true;
}

bool cciCallLimitJoinPathReturns()
{
    return true;
}

bool cciNextFunctionSavesFrame()
{
    return true;
}

bool opcode3Group(u32 index, u32 *wordIndex, u32 *bit)
{
    if (wordIndex) {
        *wordIndex = 0u;
    }
    if (bit) {
        *bit = 0u;
    }
    if (!wordIndex || !bit || index > 0x3fffu) {
        return false;
    }
    *wordIndex = index / kOpcode3Group;
    *bit = 1u << (index % kOpcode3Group);
    return true;
}

bool packStep8(u32 countA, u32 countB, u32 low4, u32 extraA, u32 low6,
               u32 extraB, u32 *words, u32 *nwords)
{
    if (nwords) {
        *nwords = 0u;
    }
    if (words) {
        words[0] = 0u;
        words[1] = 0u;
    }
    if (!words || !nwords || countA < 1u || countA > 2u || countB < 1u || countB > 2u) {
        return false;
    }
    unsigned char buf[8] = {};
    u32 sum = countA + countB;
    u32 filled = 1u;
    buf[0] = (unsigned char)(((sum << 4) & 0xf0u) | 9u);
    if (countA == 2u) {
        buf[filled] = (unsigned char)extraA;
        filled += 1u;
    }
    buf[filled] = (unsigned char)low4;
    filled += 1u;
    if (countB == 2u) {
        buf[filled] = (unsigned char)extraB;
        filled += 1u;
    }
    buf[filled] = (unsigned char)low6;
    words[0] = (u32)buf[0] | ((u32)buf[1] << 8) | ((u32)buf[2] << 16) | ((u32)buf[3] << 24);
    words[1] = (u32)buf[4] | ((u32)buf[5] << 8) | ((u32)buf[6] << 16) | ((u32)buf[7] << 24);
    *nwords = sum > 3u ? 2u : 1u;
    return true;
}

bool packType0x100(u32 selector, u32 flag, u32 *word)
{
    if (!ready(word) || selector > 4u || flag > 1u) {
        return false;
    }
    u32 packed = (1u << (selector + 4u)) | (flag << (selector + 12u));
    *word = (packed & ~9u) | 6u;
    return true;
}

bool packFixed(u32 code, u32 *word)
{
    if (!ready(word) || (code != 5u && code != 6u && code != 7u)) {
        return false;
    }
    *word = code;
    return true;
}

bool packChunk(u32 length, u32 *word)
{
    if (!ready(word) || length == 0u || length > 0xffffu) {
        return false;
    }
    *word = (length << 4) | 0xau;
    return true;
}

bool clampChunk(u32 start, u32 length, u32 *taken)
{
    if (taken) {
        *taken = 0u;
    }
    if (!taken || start < 1u || start > 2u || length < 1u || length > 0xffffu) {
        return false;
    }
    *taken = length > kChunkCap ? kChunkCap : length;
    return true;
}

bool packSelect4(u32 field, u32 *word)
{
    if (!ready(word)) {
        return false;
    }
    *word = ((field & 3u) << 4) | 4u;
    return true;
}

bool packSelect5(u32 field, u32 *word)
{
    if (!ready(word)) {
        return false;
    }
    *word = ((field & 3u) << 4) | 5u;
    return true;
}

bool packNibble(u32 nibble, u32 *word)
{
    if (!ready(word)) {
        return false;
    }
    *word = ((nibble & 0xfu) << 4) | 0x308u;
    return true;
}

bool packType4(u32 scale, u32 value, u32 *word)
{
    if (!ready(word) || scale == 0u || value > 0xc65d40u) {
        return false;
    }
    unsigned long long product = (unsigned long long)scale * value;
    if (product > 0xffffffffull) {
        return false;
    }
    *word = ((u32)product << 4) | 2u;
    return true;
}

u32 type4Quotient(u32 stored)
{
    return stored / 10u;
}

bool packType8(u32 index, u32 start, u32 limit, u32 byte15, u32 byte16,
               const unsigned char *payload, u32 nbytes,
               u32 *words, u32 *nwords, u32 *consumed)
{
    if (words) {
        words[0] = 0u;
        words[1] = 0u;
        words[2] = 0u;
    }
    if (nwords) {
        *nwords = 0u;
    }
    if (consumed) {
        *consumed = 0u;
    }
    if (!words || !nwords || !consumed || start > 0xffu || byte15 > 0xffu
        || byte16 > 0xffu || (nbytes != 0u && !payload)) {
        return false;
    }

    unsigned char buf[12];
    for (u32 i = 0u; i < 12u; ++i) {
        buf[i] = 0u;
    }
    buf[0] = (byte16 != 0u || nbytes == 0u) ? 0xbu : 9u;

    u32 r4 = start;
    u32 r6 = 0u;
    u32 cursor = 0u;
    if (start != 0u) {
        u32 shift = (start - 1u) * 8u;
        if (shift < 32u) {
            buf[1] = (unsigned char)(index >> shift);
        }
        if (start >= 12u) {
            return false;
        }
        buf[start] = (unsigned char)index;
        cursor = start;
    }
    cursor += 1u;

    u32 used = 0u;
    u32 left = nbytes;
    if (r4 < limit && left != 0u) {
        u32 aligned = 0u;
        while (left != 0u) {
            r4 += 1u;
            if ((r4 & 3u) == 0u) {
                r6 += 1u;
                aligned += 4u;
                cursor = aligned;
            }
            if (cursor >= 12u) {
                return false;
            }
            buf[cursor] = payload[used];
            cursor += 1u;
            used += 1u;
            left -= 1u;
            if (r4 >= limit) {
                break;
            }
        }
    }
    if (byte15 != 0u && left != 0u) {
        r4 = 0xfu;
    }

    u32 word0 = (u32)buf[0] | ((u32)buf[1] << 8) | ((u32)buf[2] << 16)
        | ((u32)buf[3] << 24);
    word0 |= r4 << 4;
    words[0] = word0;
    words[1] = (u32)buf[4] | ((u32)buf[5] << 8) | ((u32)buf[6] << 16)
        | ((u32)buf[7] << 24);
    words[2] = (u32)buf[8] | ((u32)buf[9] << 8) | ((u32)buf[10] << 16)
        | ((u32)buf[11] << 24);
    u32 count = r6 + 1u;
    if (count > 3u) {
        words[0] = 0u;
        words[1] = 0u;
        words[2] = 0u;
        return false;
    }
    *nwords = count;
    *consumed = used;
    return true;
}

u32 storedTiming(u32 value)
{
    if (value < 100u || value > 1000u) {
        return 400u;
    }
    return value;
}

bool selectType8(u32 flags, u32 indexField, u32 length,
                 u32 *start, u32 *index, u32 *byte16)
{
    if (start) {
        *start = 0u;
    }
    if (index) {
        *index = 0u;
    }
    if (byte16) {
        *byte16 = 0u;
    }
    if (!start || !index || !byte16 || indexField > 0xffffu || length > 0xffffu) {
        return false;
    }
    if ((flags & 2u) != 0u) {
        *start = 2u;
        *index = indexField;
    } else {
        *start = 1u;
        *index = indexField & 0xffu;
    }
    *byte16 = ((flags & 0x40u) != 0u) ? 1u : 0u;
    return true;
}

bool chunkSplits(u32 start, u32 length)
{
    if (start > 2u || length > 0xffffu) {
        return false;
    }
    return start + length > kChunkThreshold;
}

u32 splitBudget(u32 span)
{
    u32 adjusted = span - 3u;
    u32 groups = adjusted / 3u;
    u32 remainder = adjusted - groups * 3u;
    u32 budget = groups * kChunkFactor;
    if (remainder == 1u) {
        budget += 3u;
    } else if (remainder == 2u) {
        budget += 7u;
    }
    return budget;
}

bool splitCovers(u32 span, u32 length)
{
    if (length > 0xffffu) {
        return false;
    }
    return splitBudget(span) >= length;
}

bool chunkPass(u32 start, u32 length, u32 longChunk,
               u32 *limitOut, u32 *nextStart, u32 *taken)
{
    if (limitOut) {
        *limitOut = 0u;
    }
    if (nextStart) {
        *nextStart = 0u;
    }
    if (taken) {
        *taken = 0u;
    }
    if (!limitOut || !nextStart || !taken || start > 2u || length > 0xffffu) {
        return false;
    }
    u32 limit = kChunkFactor;
    u32 next = start;
    if (start + length > kChunkFactor && longChunk != 0u) {
        limit = kChunkThreshold;
        next = 0u;
    }
    u32 room = limit - start;
    *limitOut = limit;
    *nextStart = next;
    *taken = length < room ? length : room;
    return true;
}

bool type4AppendAccepts(u32 start, u32 length)
{
    if (start > 0xffu || length < 1u) {
        return false;
    }
    if (start == 0u && length > kChunkFactor) {
        return false;
    }
    return true;
}

bool clockField(u32 timing, u32 master, u32 *field, u32 *source)
{
    if (field) {
        *field = 0u;
    }
    if (source) {
        *source = 0u;
    }
    if (!field || !source || master > 9u) {
        return false;
    }
    u32 code = 0u;
    u32 which = 0u;
    if (timing == 100u) {
        code = 1u;
    } else if (timing == 400u) {
        code = 2u;
    } else if (timing == 1000u) {
        code = 4u;
        which = 1u;
    } else {
        return false;
    }
    *field = code << (master * 3u);
    *source = which;
    return true;
}

bool clockBusy(u32 master, u32 flags)
{
    u32 shift = master == 1u ? 2u : 0u;
    u32 mask = 3u << shift;
    return (flags & mask) == mask;
}

bool clockSkips(u32 force, u32 timing, u32 master, u32 existing)
{
    if (force != 0u || master > 9u) {
        return false;
    }
    u32 code = 0u;
    if (timing == 100u) {
        code = 1u;
    } else if (timing == 400u) {
        code = 2u;
    } else if (timing == 1000u) {
        code = 4u;
    } else {
        return false;
    }
    u32 bit = code << (master * 3u);
    return (existing & bit) != 0u;
}

bool clockMerge(u32 existing, u32 timing, u32 master, u32 *field)
{
    if (field) {
        *field = 0u;
    }
    if (!field || master > 9u) {
        return false;
    }
    u32 code = 0u;
    if (timing == 100u) {
        code = 1u;
    } else if (timing == 400u) {
        code = 2u;
    } else if (timing == 1000u) {
        code = 4u;
    } else {
        return false;
    }
    u32 shift = master * 3u;
    *field = (existing & ~(7u << shift)) | (code << shift);
    return true;
}

bool unpackRead(const u32 *words, u32 nwords, u32 count, unsigned char *out)
{
    if (!words || !out || count == 0u || count > kChunkCap) {
        return false;
    }
    u32 need = count <= 3u ? 1u : 1u + ((count - 3u + 3u) / 4u);
    if (nwords < need) {
        return false;
    }
    u32 filled = 0u;
    u32 first = words[0] >> 8;
    u32 fromFirst = count < 3u ? count : 3u;
    for (u32 i = 0u; i < fromFirst; ++i) {
        out[filled] = (unsigned char)(first >> (8u * i));
        filled += 1u;
    }
    u32 wordIndex = 1u;
    while (filled < count) {
        u32 word = words[wordIndex];
        wordIndex += 1u;
        for (u32 shift = 0u; shift < 4u && filled < count; ++shift) {
            out[filled] = (unsigned char)(word >> (8u * shift));
            filled += 1u;
        }
    }
    return true;
}

namespace {

void zeroShort(u32 *index, u32 *type4, u32 *count)
{
    if (index) {
        *index = 0u;
    }
    if (type4) {
        *type4 = 0u;
    }
    if (count) {
        *count = 0u;
    }
}

u32 halfAt(const unsigned char *p)
{
    return (u32)p[0] | ((u32)p[1] << 8);
}

u32 wordAt(const unsigned char *p)
{
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

} // namespace

bool gatherShort(u32 length, u32 flags, u32 saved,
                 const unsigned char *records, u32 recordCount,
                 u32 *index, u32 *type4,
                 unsigned char *payload, u32 *count)
{
    zeroShort(index, type4, count);
    if (!index || !type4 || !count || length > 2u || !records || recordCount == 0u
        || (length != 0u && !payload)) {
        return false;
    }

    u32 found = halfAt(records);
    u32 raw = wordAt(records + 4);
    u32 scaleValue = raw == 0u ? 1u : raw;
    if (length == 0u) {
        *index = found;
        *type4 = scaleValue;
        return true;
    }

    u32 width = length == 1u ? 1u : 2u;
    unsigned char tmp[12];
    for (u32 i = 0u; i < 12u; ++i) {
        tmp[i] = 0u;
    }
    u32 filled = 0u;
    u32 current = found;
    u32 rec = 0u;
    while (true) {
        if (rec >= recordCount || filled + width > 12u) {
            return false;
        }
        const unsigned char *block = records + rec * 8u;
        tmp[filled] = block[1u + length];
        if (length == 2u) {
            tmp[filled + 1u] = block[2];
        }
        u32 previous = current;
        rec += 1u;
        if (saved != 1u) {
            if (rec >= recordCount) {
                return false;
            }
            current = halfAt(records + rec * 8u);
        }
        filled += width;
        if ((flags & 0x1000u) == 0u) {
            break;
        }
        if ((current - previous) != width || filled + width > 12u) {
            break;
        }
    }
    for (u32 i = 0u; i < filled; ++i) {
        payload[i] = tmp[i];
    }
    *index = found;
    *type4 = scaleValue;
    *count = filled;
    return true;
}

u32 savedCount(u32 flags, u32 half)
{
    if ((flags & 0x800u) == 0u) {
        return 1u;
    }
    return half & 0xffffu;
}

bool savedAfterPass(u32 saved, u32 captured, u32 width, u32 *left)
{
    if (left) {
        *left = 0u;
    }
    if (!left || width == 0u || width > 0xffffu || captured > 0xffffu) {
        return false;
    }
    *left = saved - (captured / width);
    return true;
}

} // namespace cci
