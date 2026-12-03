// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Command words from the MSM8992 camera-I2C platform builder.
// Nothing here touches hardware or submits a queue. This file is not in
// the kernel archive: the linked driver reads the version word and stops.
#ifndef NATIVE_CCI_COMMAND_H
#define NATIVE_CCI_COMMAND_H

#include "BoardConstants.h"

namespace cci {

// Type field 1. Both values are the bytes the builder loads.
// The first byte must be below kCommandByteLimit. The second byte must
// be at most 255. Bit 0 of the word is set. Bit 0 of the second byte is
// dropped. Bits 1..7 of the second byte land in bits 4..10.
// The low two bits of the first byte land in bits 18..19.
bool packType1(u32 first, u32 second, u32 *word);

// The filler that prepares a transfer stores the type-1 first byte as 0
// and copies one transfer byte into the second. The write, the read, and
// the type-4 append each pack that pair. Bit 0 of the copied byte is
// still dropped. A value above 255 is not that byte. This does not queue
// the command.
bool fillerType1(u32 transferByte, u32 *word);

// Type field 0x20. The low two bits of value land in bits 4..5.
// Bit 0 of the word is set. The builder refuses a value that is not
// below kCommandByteLimit.
bool packType0x20(u32 value, u32 *word);

// Types 2 and 0x40 in the camera-I2C step builder. Both store a command
// whose low bits are 3. field is the halfword at step offset 0xa. raw is
// the dword at offset 4. half is the halfword at offset 8. field and raw
// must be at most 0x4000. half must be 1..65535. raw is not placed in the
// command. Bits above the low 14 of field are dropped, so 0 and 0x4000 both
// leave that field clear. Type 2 rewrites a clear field as 1. Type 0x40
// leaves it clear. The builder also stores half shifted left by 18 in the
// descriptor word. A 32-bit shift keeps the low 14 bits of half. These two
// types leave the low 18 bits of that descriptor clear. This does not
// submit a queue.
bool packType2(u32 field, u32 half, u32 raw, u32 *word);
bool packType0x40(u32 field, u32 half, u32 raw, u32 *word);

// The step walk advances 12 bytes per step. A type of 2 or 8 is refused
// until an earlier step in the same walk has packed a type-1 command.
// priorType1Word is that command. It is zero until the type-1 step runs.
// A type-1 command sets bit 0, so a packed one is not zero. Type 0x40 is
// not under this check. This does not submit the queue.
bool stepAfterType1(u32 type, u32 priorType1Word);

// The dispatcher divides a step list's byte length by 12 and refuses a
// count of 0. A length that is not a multiple of 12 keeps the truncated
// count. The caller accepts the walk only when the walker reports that
// same count. This records the count and does not walk the steps.
constexpr u32 kStepBytes = 12u;
bool stepCount(u32 byteLength, u32 *count);

// The walker returns how many steps finished. A step counts only after
// its command packs and the queue insert accepts it. A failure stops the
// walk and leaves that step uncounted. The caller accepts the walk only
// when the returned count equals the count it asked for. A request of 0
// is not accepted. This does not walk the steps and does not insert.
bool stepWalkAccepted(u32 requested, u32 finished);

// The service switch covers kServiceCount codes from kServiceBase.
// A code outside that span returns success and does no work. Of the
// 121 codes in the span, 92 do the same. kServiceFailCode returns
// failure without starting a transfer. The named codes are the read,
// the write, the two step walks, the type-4 append, the length
// check, the record wait, the table index, the 8-byte length, the
// byte slot, the request gate, the settle check, the saved-word
// copy, the record-word copy, the three-record open, the three-record release, the command-list
// gate, the gyro open, the gyro close, the gyro info request, and gyro
// start-stop actions 1 and 2, gyro timestamp-message actions 2 and 0, and the
// GPIO write and the GPIO read, which still report success. Any other code in the span is unclassified: some are empty
// and some do work this helper does not name. This does not start a
// transfer.
constexpr u32 kServiceBase = 0x232003u;
constexpr u32 kServiceCount = 0x79u;
constexpr u32 kServiceReadCode = 0x23200bu;
constexpr u32 kServiceWriteCode = 0x23200fu;
constexpr u32 kServiceSteps0Code = 0x232037u;
constexpr u32 kServiceSteps1Code = 0x232043u;
constexpr u32 kServiceType4Code = 0x232057u;
constexpr u32 kServiceLengthCode = 0x23204bu;
constexpr u32 kServiceWaitCode = 0x23204fu;
constexpr u32 kServiceIndexCode = 0x232047u;
constexpr u32 kServiceEightCode = 0x232027u;
constexpr u32 kServiceByteCode = 0x23202bu;
constexpr u32 kServiceRequestCode = 0x23203bu;
constexpr u32 kServiceSettleCode = 0x23203fu;
constexpr u32 kServiceCopyCode = 0x23202fu;
constexpr u32 kServiceRecordCopyCode = 0x232033u;
constexpr u32 kServiceOpenCode = 0x232003u;
constexpr u32 kServiceReleaseCode = 0x232007u;
constexpr u32 kServiceListCode = 0x23207bu;
constexpr u32 kServiceGyroCode = 0x23205bu;
constexpr u32 kServiceGyroCloseCode = 0x23205fu;
constexpr u32 kServiceGyroInfoCode = 0x23206bu;
constexpr u32 kServiceGyroActionCode = 0x23206fu;
constexpr u32 kServiceGyroActionTwoCode = 0x232073u;
constexpr u32 kServiceGyroStampCode = 0x232063u;
constexpr u32 kServiceGyroStampZeroCode = 0x232067u;
constexpr u32 kServiceGpioWriteCode = 0x232017u;
constexpr u32 kServiceGpioReadCode = 0x232053u;
constexpr u32 kServiceFailCode = 0x232023u;
constexpr u32 kServiceOutside = 0u;
constexpr u32 kServiceReadOp = 1u;
constexpr u32 kServiceWriteOp = 2u;
constexpr u32 kServiceSteps0Op = 3u;
constexpr u32 kServiceSteps1Op = 4u;
constexpr u32 kServiceType4Op = 5u;
constexpr u32 kServiceFailOp = 6u;
constexpr u32 kServiceUnclassified = 7u;
constexpr u32 kServiceLengthOp = 8u;
constexpr u32 kServiceWaitOp = 9u;
constexpr u32 kServiceIndexOp = 10u;
constexpr u32 kServiceEightOp = 11u;
constexpr u32 kServiceByteOp = 12u;
constexpr u32 kServiceRequestOp = 13u;
constexpr u32 kServiceSettleOp = 14u;
constexpr u32 kServiceCopyOp = 15u;
constexpr u32 kServiceRecordCopyOp = 16u;
constexpr u32 kServiceOpenOp = 17u;
constexpr u32 kServiceReleaseOp = 18u;
constexpr u32 kServiceListOp = 19u;
constexpr u32 kServiceGyroOp = 20u;
constexpr u32 kServiceGyroCloseOp = 21u;
constexpr u32 kServiceGyroInfoOp = 22u;
constexpr u32 kServiceGyroActionOp = 23u;
constexpr u32 kServiceGyroActionTwoOp = 24u;
constexpr u32 kServiceGyroStampOp = 25u;
constexpr u32 kServiceGyroStampZeroOp = 26u;
constexpr u32 kServiceGpioWriteOp = 27u;
constexpr u32 kServiceGpioReadOp = 28u;
bool serviceCode(u32 code, u32 *kind);

// The read and the write share one record selector. The type-4 append
// reads a second selector and applies the same rule. 0 uses the first
// opened record. 1 uses the second. A value above 1 fails before the
// transfer. The two step walks do not consult this selector. This does
// not start the transfer.
bool recordSelector(u32 selector);

// Code 0x23201b adds one to the service count. Code 0x23201f subtracts
// one. drop is 0 for the add and 1 for the subtract. The arithmetic is
// unsigned, so the count wraps. edge is 1 when an add lands on 1 or a
// subtract lands on 0. Any other drop value is refused. This does not
// call the first-reference path or the last-release path.
bool serviceCount(u32 count, u32 drop, u32 *next, u32 *edge);

// Code 0x23204b checks a transfer before the I2C clock is programmed.
// Both opened records have to be present, and the selector has to be 0
// or 1, before this check. start is the start byte. length is the
// transfer length. A length below 1 is refused. A start above 255 is
// not that byte. When start is 0, a length above kServiceLengthLimit
// is refused. The platform image stores 10 for that compare. A nonzero
// start does not apply the limit. This records the length decision and
// does not program the clock.
constexpr u32 kServiceLengthLimit = 10u;
bool lengthAccepts(u32 start, u32 length);

// Code 0x23204f waits until the selected record is ready. Both opened
// records have to be present. The selector is the first halfword of the
// transfer and uses the same rule of 0 or 1. A null record is refused
// before the wait. timeoutMs comes from that record. kWaitNoLimit means
// there is no deadline and the waiter is called with no timeout. Any
// other value is a relative deadline of that many milliseconds. The
// 32-bit product with kWaitScale is negated and counted in
// 100-nanosecond units. low and high are the two halves of that signed
// value. limited is 0 when there is no deadline and 1 when the relative
// value is stored. waitResult maps the waiter status. 0 stays 0 and is
// accepted. 0x102 is a timeout, becomes kWaitTimeoutCode, and is refused.
// Any other status becomes 1 and is refused. The service refuses every
// nonzero waiter result. This records the deadline and the decision.
// It does not wait.
constexpr u32 kWaitNoLimit = 0xffffffffu;
constexpr u32 kWaitScale = 10000u;
constexpr u32 kWaitTimeoutRaw = 0x102u;
constexpr u32 kWaitTimeoutCode = 0xcu;
bool waitDeadline(u32 timeoutMs, u32 *low, u32 *high, u32 *limited);
bool waitResult(u32 raw, u32 *mapped);

// Code 0x232047 stores one dword when the index is accepted. present
// is 0 when the transfer pointer is null. A null transfer returns
// success and stores nothing. The compare is signed against
// kIndexLimit. Indexes 0 through 5 are accepted. An index of 6, and
// every larger value whose high bit is clear, is refused. A value
// with the high bit set passes the compare. This records the decision
// and does not store.
constexpr u32 kIndexLimit = 6u;
bool indexAccepts(u32 present, u32 index);

// Code 0x232027 continues only when the transfer is present, the length
// argument is exactly kEightLength, the service object is present, and
// its saved pointer is present. A null transfer, any other length, a
// null object, or a missing saved pointer returns failure. This records
// the decision and does not build the command list that follows.
constexpr u32 kEightLength = 8u;
bool eightAccepts(u32 transferPresent, u32 objectPresent, u32 savedPresent,
                  u32 length);

// Code 0x23202b runs when the transfer, the service object, and its
// saved pointer are present. The first byte of the transfer selects a
// slot. A byte below kByteSlots names that slot and would clear it. A
// byte of 4 through 255 names no slot. A value above 255 is not that
// byte. A missing pointer returns failure. When the pointers are
// present the service returns success. This records the slot and does
// not clear it.
constexpr u32 kByteSlots = 4u;
bool byteSlot(u32 transferPresent, u32 objectPresent, u32 savedPresent,
              u32 byte, u32 *slot, u32 *clears);

// Code 0x23203b decides whether one camera-I2C request may be handed
// to the worker that builds the command list. A missing transfer is
// refused. A missing opened record is refused. A request word of 0 is
// refused. busy is 0 when the busy flag is clear and any other value
// when that flag is set. A set flag is refused. waitResult is the
// status from the wait that still runs after the flag is clear. Only
// 0 is accepted. This records the decision. It does not wait, take the
// lock, copy the record, or start the transfer.
bool requestReady(u32 transferPresent, u32 recordPresent, u32 request,
                  u32 busy, u32 waitResult);

// Code 0x23203f checks that an opened record is present and that the
// pointer inside it is present. A missing record, or a null pointer
// inside it, returns failure. busy is 0 when the busy flag is clear.
// A clear flag finishes the operation and does not wait. A set flag
// makes the platform wait. waitResult is used only then, and only 0
// is accepted. This records the decision. It does not wait, take the
// lock, copy the record, or start a transfer.
bool settleAccepts(u32 recordPresent, u32 innerPresent, u32 busy,
                   u32 waitResult);

// Code 0x23202f copies one saved dword from the service object to the
// caller pointer. present is 0 when that pointer is null. A null
// pointer returns success and writes nothing. A present pointer
// receives value, and wrote becomes 1. This records the copy. It does
// not read the service object and does not start a transfer.
bool copyWord(u32 present, u32 value, u32 *out, u32 *wrote);

// Code 0x232033 copies one dword kept with the opened camera records
// to the caller pointer. present is 0 when that pointer is null. A
// null pointer returns success and writes nothing. A present pointer
// receives value, and wrote becomes 1. This records the copy. It does
// not read the record block and does not start a transfer.
bool copyRecordWord(u32 present, u32 value, u32 *out, u32 *wrote);

// Code 0x232003 opens three camera records. present is 0 when the
// transfer is null. A null transfer returns success and opens nothing,
// and the three results are ignored. Otherwise each result is the
// value returned by one open. All three have to be 0. The third open
// is always passed index 0. The first two indexes come from the
// transfer. This records the decision and does not open a record.
constexpr u32 kOpenThirdIndex = 0u;
bool opensAccept(u32 present, u32 first, u32 second, u32 third);

// Code 0x232007 walks the three opened records. Each argument is 0
// when that record pointer is null and any other value when it is
// present. A null record is skipped. A present record is passed to
// the release path. count is how many of the three are present. The
// service returns success even when every record is null, and it does
// not use the release result. This records the count. It does not
// release a record.
bool releaseCount(u32 first, u32 second, u32 third, u32 *count);

// Code 0x23207b builds one command list for a transfer on an opened
// record. A missing transfer, a missing record, or a null pointer
// inside that record is refused. primary and fallback are the two
// result words the platform keeps after the build. A nonzero primary
// is refused, and the fallback is not consulted. A zero primary is
// accepted only when the fallback is also zero. This records the
// decision. It does not build the list and does not start a transfer.
bool listAccepts(u32 transferPresent, u32 recordPresent, u32 innerPresent,
                 u32 primary, u32 fallback);

// Code 0x23205b opens the phone's gyro through the platform driver's
// ADSP sensor path. present is 0 when the transfer is null. A null
// transfer returns success and opens nothing, and result is ignored.
// Otherwise result is what the open returned. The service accepts a
// nonnegative result and refuses a negative one. The high bit is the
// sign. This records the decision. It does not open the gyro and does
// not start a transfer.
bool gyroOpenAccepts(u32 present, u32 result);

// Code 0x23205f closes the phone's gyro through the same ADSP sensor
// path. present is 0 when the transfer is null. A null transfer
// returns success and closes nothing, and result is ignored.
// Otherwise result is what the close returned. The service accepts a
// nonnegative result and refuses a negative one. The high bit is the
// sign. This records the decision. It does not close the gyro and
// does not start a transfer.
bool gyroCloseAccepts(u32 present, u32 result);

// Code 0x23206b asks the phone's gyro for its sensor information
// through the same ADSP sensor path. The service does not look at
// the transfer, so a null transfer still runs the request. result is
// what that request returned. The service accepts a nonnegative
// result and refuses a negative one. The high bit is the sign. This
// records the decision. It does not send the request and does not
// start a transfer.
bool gyroInfoAccepts(u32 result);

// Code 0x23206f sends gyro start-stop action kGyroActionOne through
// the same ADSP sensor path. present is 0 when the transfer is null.
// A null transfer returns success and sends nothing, and result is
// ignored. Otherwise result is what the request returned. The service
// accepts a nonnegative result and refuses a negative one. The high
// bit is the sign. This records the decision. It does not send the
// action and does not start a transfer.
constexpr u32 kGyroActionOne = 1u;
bool gyroActionAccepts(u32 present, u32 result);

// Code 0x232073 sends gyro start-stop action kGyroActionTwo through
// the same ADSP sensor path. present is 0 when the transfer is null.
// A null transfer returns success and sends nothing, and result is
// ignored. Otherwise result is what the request returned. The service
// accepts a nonnegative result and refuses a negative one. The high
// bit is the sign. This records the decision. It does not send the
// action and does not start a transfer.
constexpr u32 kGyroActionTwo = 2u;
bool gyroActionTwoAccepts(u32 present, u32 result);

// Code 0x232063 sends gyro timestamp-message action kGyroStampAction
// through the same ADSP sensor path. The service does not look at
// the transfer, so a null transfer still runs the request. result is
// what that request returned. The service accepts a nonnegative
// result and refuses a negative one. The high bit is the sign. This
// records the decision. It does not send the action and does not
// start a transfer.
constexpr u32 kGyroStampAction = 2u;
bool gyroStampAccepts(u32 result);

// Code 0x232067 sends gyro timestamp-message action kGyroStampActionZero
// through the same ADSP sensor path. The service does not look at
// the transfer, so a null transfer still runs the request. result is
// what that request returned. The service accepts a nonnegative
// result and refuses a negative one. The high bit is the sign. This
// records the decision. It does not send the action and does not
// start a transfer.
constexpr u32 kGyroStampActionZero = 0u;
bool gyroStampZeroAccepts(u32 result);

// Code 0x232017 asks the platform to write a GPIO. present is 0 when
// the transfer is null. A null transfer skips the write. A present
// transfer runs it. called becomes 1 only when the transfer is
// present. The service reports success in either case and does not
// use the write result. This records that report. It does not write
// a GPIO and does not start a transfer.
bool gpioWriteReports(u32 present, u32 *called);

// Code 0x232053 asks the platform to read a GPIO. present is 0 when
// the output pointer is null. A null pointer skips the read. A
// present pointer runs it. called becomes 1 only when that pointer
// is present. The service reports success in either case and does
// not use the read result. This records that report. It does not
// read a GPIO and does not start a transfer.
bool gpioReadReports(u32 present, u32 *called);

// Registering the camera I2C interrupt returns the registration
// result. A nonnegative result is success. A negative result is
// failure. The high bit is the sign. A failed spinlock is logged and
// is not this result. This records the decision. It does not register
// the interrupt and does not start a transfer.
bool interruptAccepts(u32 registered);

// The platform queues camera-I2C work off the interrupt path. Creating
// that work item first checks the processor level. Level 2 is dispatch
// level. A level below 2 is refused before the item is created. Level
// 2 and every higher level pass that check. Later checks in the same
// function are separate. This records the level check. It does not
// create the item and does not start a transfer.
constexpr u32 kDispatchLevel = 2u;
bool workLevelAllows(u32 level);

// The same work item then compares the callback index with 6. The
// compare is signed. Indexes 0 through 5 pass. An index of 6, and
// every larger nonnegative index, is refused before the item is
// created. An index with the high bit set passes that compare. A
// later check that the selected callback is present is separate.
// This records the index check. It does not create the item and
// does not start a transfer.
constexpr u32 kWorkIndexLimit = 6u;
bool workIndexAllows(u32 index);

// When that index passes, the work item reads the selected callback.
// A null callback is refused before the item is created. A present
// callback passes that check. A later create of the work item is
// separate. This records the check. It does not create the item and
// does not start a transfer.
bool workCallbackPresent(u32 callback);

// When the callback is present, the platform creates the work item.
// The create result is compared with 0. The compare is signed. A
// nonnegative result passes and the call continues toward the queue.
// A negative result does not queue the item. The value returned on
// that path is not this result. This records the decision. It does
// not create the item and does not start a transfer.
bool workCreateAccepts(u32 created);

// The second camera-I2C interrupt loads a saved callback. A null
// pointer skips the call. A present pointer runs it. The value
// returned when the pointer is null is the incoming argument, not
// this decision. This records whether the callback runs. It does
// not run the callback and does not start a transfer.
bool savedInterruptRuns(u32 callback);

// The camera platform's internal control retrieves the caller's
// output buffer only when the output length is not zero. A zero
// length skips that retrieve. A negative result stops the control
// before it looks at the command. A nonnegative result continues.
// The value returned on the failure path is not this result. This
// records the decision. It does not retrieve the buffer and does
// not run the command.
bool outputLengthAccepts(u32 length, u32 result);

// The same control then retrieves the caller's input buffer only
// when the input length is not zero. A zero length skips that
// retrieve. A negative result stops the control before it looks at
// the command. A nonnegative result continues. The value returned
// on the failure path is not this result. This records the decision.
// It does not retrieve the buffer and does not run the command.
bool inputLengthAccepts(u32 length, u32 result);

// After both retrieves, the control compares the command. 0x2326a7
// asks for the private interface, which is how the camera stack
// reaches the camera-I2C services. 0x2326ab asks for the function
// table. Any other command is unsupported and stops before either
// answer is written. These are not the camera-I2C service codes.
// A later check that the output pointer is present is separate.
// This records the command. It does not run it and does not write
// the answer.
constexpr u32 kPrivateInterfaceCommand = 0x2326a7u;
constexpr u32 kFunctionTableCommand = 0x2326abu;
constexpr u32 kPlatformPrivate = 1u;
constexpr u32 kPlatformTable = 2u;
constexpr u32 kPlatformUnsupported = 0u;
bool platformCommand(u32 command, u32 *kind);

// Command 0x2326a7 writes the private interface only when the output
// pointer is present. A null pointer skips that write, so the camera
// stack does not receive the interface. A present pointer continues
// into the write. The function-table command has its own check. This
// records the decision. It does not write the interface.
bool privateOutputPresent(u32 output);

// Command 0x2326ab writes the function table only when the output
// pointer is present. A null pointer skips that write, so the caller
// does not receive the table. A present pointer continues into the
// write. This records the decision. It does not write the table.
bool tableOutputPresent(u32 output);

// The camera platform keeps a Windows event-trace callback. The
// callback returns without changing the trace state when its context
// is missing. A present context continues into the enable check. This
// records the decision. It does not change the trace state and does
// not start a transfer.
bool traceContextPresent(u32 context);

// When the context is present, the callback looks at the enable
// value. Zero clears the saved trace state. One stores the level and
// the keyword mask the trace session asked for. Any other value
// leaves the state unchanged. A later keyword walk is separate. This
// records the choice. It does not change the trace state and does
// not start a transfer.
constexpr u32 kTraceOff = 0u;
constexpr u32 kTraceOn = 1u;
constexpr u32 kTraceIgnore = 0u;
constexpr u32 kTraceClear = 1u;
constexpr u32 kTraceStore = 2u;
bool traceEnable(u32 enabled, u32 *action);

// After the enable value is applied, both the clear path and the
// store path look at the keyword count. Zero skips the keyword
// update. Any other count continues into that update. The match
// inside the update is separate. This records the check. It does
// not update the keywords and does not start a transfer.
bool traceCountContinues(u32 count);

// Inside the keyword update, the event level is compared with the
// session level. The compare is unsigned. An event at or below the
// session level stays eligible. A higher event is dropped when the
// session level is not zero. A session level of zero does not drop
// on level, so the event stays eligible and the keyword test still
// runs. The keyword test itself is separate. This records the
// choice. It does not update the keywords and does not start a
// transfer.
bool traceLevelKeeps(u32 entryLevel, u32 sessionLevel);

// An event whose keyword is zero stays eligible without looking at
// the session masks. A nonzero keyword continues into the mask test.
// The mask test is separate. This records the choice. It does not
// update the keywords and does not start a transfer.
bool traceZeroKeywordKeeps(u32 low, u32 high);

// A tagged event stays eligible when any keyword bit is also set in
// the session's match-any mask. The low half is compared with the
// low half, and the high half with the high half. No overlap drops
// the event before the match-all test. The match-all test is
// separate. This records the choice. It does not update the
// keywords and does not start a transfer.
bool traceMatchAny(u32 eventLow, u32 eventHigh, u32 maskLow, u32 maskHigh);

// After match-any passes, the event must contain every bit of the
// session's match-all mask. Each half is tested on its own. A missing
// bit drops the event. A mask of zero is contained by every event, so
// it does not drop anything. This records the choice. It does not
// update the keywords and does not start a transfer.
bool traceMatchAll(u32 eventLow, u32 eventHigh, u32 maskLow, u32 maskHigh);

// The camera platform registers its trace provider only when the
// registration handle is empty. Both halves empty means it registers.
// Either half present means the provider is already registered, so
// the call returns without registering again. The value returned by
// registration is not this decision. This records whether
// registration is attempted. It does not register the provider and
// does not start a transfer.
bool traceRegisterNeeded(u32 low, u32 high);

// When the platform writes a trace event, a missing message is
// reported as the word NULL. The length of that word, counting the
// terminating zero, is 5. A present message keeps the caller's text,
// and the length is the measured length plus the terminating zero.
// This records the choice. It does not write the event and does not
// start a transfer.
constexpr u32 kTraceMissingLength = 5u;
constexpr u32 kTraceMessageMissing = 1u;
constexpr u32 kTraceMessagePresent = 2u;
bool traceMessage(u32 present, u32 measured, u32 *kind, u32 *length);

// After the camera platform takes a power reference, a new count of
// 1 activates the component. That is the first user. Any other new
// count means the component is already active, so the call does not
// activate it again. Releasing the reference is a separate check.
// This records the choice. It does not change power and does not
// start a transfer.
bool powerActivateOnFirst(u32 newCount);

// After the camera platform releases a power reference, a new count
// of 0 idles the component. That is the last user, so the camera
// hardware is allowed to return to idle. Any other new count means a
// user remains, and the call does not idle the component. This
// records the choice. It does not change power and does not start a
// transfer.
bool powerIdleOnLast(u32 newCount);

// Registering the camera power manager first asks for 64 bytes. A
// missing block returns 0xc000009a, insufficient resources, and does
// not register the power device. A present block continues. Later
// checks in the same function are separate. This records the choice.
// It does not allocate the block and does not register the device.
constexpr u32 kPowerAllocFail = 0xc000009au;
bool powerBlockPresent(u32 block);

// Each camera power component then asks for 48 bytes. A missing
// block frees what was already allocated, returns the same
// insufficient-resources code, and does not register the power
// device. A present block continues. The device registration that
// follows is separate. This records the choice. It does not allocate
// the block and does not register the device.
bool powerComponentPresent(u32 block);

// After the blocks are present, the platform registers the camera
// power device. The result is compared with 0. The compare is
// signed. A nonnegative result continues, so power management can
// start. A negative result does not start it, and that result is
// what the call returns. Setting latency and residency is separate.
// This records the choice. It does not register the device and does
// not start a transfer.
bool powerRegisterAccepts(u32 status);

// When registration succeeds, the platform adds one to the caller's
// latency before it gives that number to the power framework. The
// add carries into the high half of the 64-bit value. Residency is
// a separate value. This records the sum. It does not set the
// latency and does not start a transfer.
bool powerLatency(u32 low, u32 high, u32 *outLow, u32 *outHigh);

// When registration succeeds, the platform also adds one to the
// caller's residency before it gives that number to the power
// framework. Residency is how long the component should stay awake.
// The add carries into the high half of the 64-bit value. This
// records the sum. It does not set the residency and does not start
// a transfer.
bool powerResidency(u32 low, u32 high, u32 *outLow, u32 *outHigh);

// The camera power-control callback runs when the OS power engine
// sends the camera device a power-control request. Before it looks
// at that request, a present byte-count pointer is cleared to zero.
// That count is how many bytes have been written back. A null
// pointer skips the store. This records the check. It does not
// handle the request and does not change power.
bool powerControlClearsCount(u32 *bytesReturned);

// After the byte count is cleared, the callback looks at the power
// control code. That code names which request the power engine sent.
// A null code returns 0xc0000001, unsuccessful, and does not look at
// the request. A present code continues. This records the choice. It
// does not handle the request and does not change power.
constexpr u32 kPowerControlMissing = 0xc0000001u;
bool powerControlCodePresent(u32 code);

// After the code is present, the callback looks at the input buffer. That
// buffer is the request the power engine sent. A null buffer returns
// success, 0, and does not look further. A present buffer continues. This
// records the choice. It does not handle the request and does not change
// power.
bool powerControlInputPresent(u32 input);

// A present input continues only when it is 20 bytes, 0x14. Any other
// size returns success, 0, and the callback does not look further. This
// records the choice. It does not handle the request and does not change
// power.
bool powerControlInputSized(u32 size);

// A 20-byte input continues only when one word of that request is zero.
// A nonzero word returns success, 0, and the callback does not look
// further. This records the choice. It does not handle the request and
// does not change power.
bool powerControlWordClear(u32 word);

// A clear word continues only when the next word of that request is 2.
// Any other value returns success, 0, and the callback does not look
// further. This records the choice. It does not handle the request and
// does not change power.
bool powerControlWordTwo(u32 word);

// After that word is 2, a present pointer in the request continues into
// the following call. A null pointer skips the call. This records the
// choice. It does not make the call and does not change power.
bool powerControlPointerPresent(u32 pointer);

// When that pointer is present, the callback frees the block with the
// power pool tag powp, 0x70776f70. A null pointer does not free. This
// records the block and the tag. It does not free memory and does not
// change power.
constexpr u32 kPowerPoolTag = 0x70776f70u;
bool powerControlFreesPointer(u32 pointer, u32 *block, u32 *tag);

// The path that frees a present block, and the path that skips a null
// pointer, both store 2 and then return success. An earlier stop does
// not store. This records the stored value. It does not write power
// state.
bool powerControlStoresTwo(u32 *state);

// The platform sends a power-control request only when the camera
// component is already active. A count of zero returns 0xc0000001,
// unsuccessful, and stops. A nonzero count continues. This records the
// choice. It does not send the request and does not change power.
bool powerControlCountActive(u32 count);

// An active component then asks for 24 bytes, tagged powp. A null block
// returns 0xc000009a and stops. A present block continues. This records
// the choice. It does not allocate and does not send the request.
bool powerControlBlockPresent(u32 block);

// At passive level the block stores zero. At any raised level it stores
// the block's own address. This records that value. It does not send the
// request and does not change power.
bool powerControlIrqlWord(u32 irql, u32 block, u32 *stored);

// The platform sends the power-control request and continues only when
// the result is nonnegative. A negative result stops. This records the
// choice. It does not send the request and does not change power.
bool powerControlSendAccepts(u32 status);

// A negative send frees the block with the power pool tag powp. A
// nonnegative result does not free. This records the block and the tag.
// It does not free memory and does not send the request.
bool powerControlSendFrees(u32 status, u32 block, u32 *freed, u32 *tag);

// After a nonnegative send, a reply word of 3 finishes the request. Any
// other value continues. This records the choice. It does not send the
// request and does not change power.
bool powerControlReplyThree(u32 word);

// After a reply other than 3, a word of 1 waits. Any other value returns
// the send result. This records the choice. It does not wait and does not
// send the request.
bool powerControlReplyOne(u32 word);

// That wait repeats while the iteration is below 1000. An iteration of
// 1000 stops. This records the cap. It does not wait and does not send
// the request.
bool powerControlWaitContinues(u32 iteration);

// Inside that wait, the loop continues only while the watched value is
// 1. Any other value leaves the loop. This records the choice. It does
// not wait and does not send the request.
bool powerControlWaitSeesOne(u32 word);

// Each pass of that wait asks for a 20-microsecond stall. This records
// the length. It does not stall and does not send the request.
bool powerControlWaitStalls(u32 microseconds);

// A count of 1000 returns without an elapsed record. Any other count
// records the elapsed time. This records the choice. It does not wait
// and does not send the request.
bool powerControlWaitRecordsElapsed(u32 iteration);

// That elapsed record is 20 microseconds for each iteration. This
// records the product. It does not wait and does not send the request.
u32 powerControlWaitElapsed(u32 iteration);

// A null object is the CCI null-pointer failure and stops. A present
// object continues. This records the choice. It does not call through
// the object.
bool cciNullPointer(u32 object);

// A null second argument is the same failure and stops. A present
// second argument continues. This records the choice. It does not call
// through the object.
bool cciNullArgument(u32 argument);

// The CCI null-pointer failure returns 0x40. This records that result.
// It does not call through the object.
constexpr u32 kCciNullPointer = 0x40u;
bool cciNullPointerResult(u32 result);

// When both arguments are present, a zero result continues. Any other
// result returns. This records the choice. It does not make the call.
bool cciCallContinues(u32 result);

// On a zero result, a value below 1 stops. A value of 1 or more
// continues. This records the choice. It does not make the call.
bool cciValueContinues(u32 value);

// The following byte continues only when it is 1 or 2. Zero stops. A
// value above 2 stops. This records the choice. It does not make the
// call.
bool cciByteContinues(u32 value);

// That stop is the CCI bad-parameter failure and returns 0x20. This
// records the result. It does not make the call.
constexpr u32 kCciBadParam = 0x20u;
bool cciBadParamResult(u32 result);

// The accepted path passes 0 to the setup. This records that 0. It
// does not make the call.
bool cciAcceptedPassesZero(u32 flag);

// The setup skips the next call when the first word is 2. Any other
// value takes that call. This records the choice. It does not make
// the call.
bool cciSetupSkips(u32 word);

// The setup copies 32 bytes into a 32-byte destination. This records
// those sizes. It does not copy.
bool cciSetupCopies(u32 destinationBytes, u32 count);

// After the copy, the setup stores 0 and returns. This records that
// 0. It does not store.
bool cciSetupStoresZero(u32 value);

// Before the copy, the setup stores 0 in both words. This records
// those zeros. It does not store.
bool cciSetupClearsPair(u32 first, u32 second);

// The next call returns when its result is not zero. A zero result
// continues. This records the choice. It does not make the call.
bool cciNextContinues(u32 result);

// On a zero result, the kept value is the smaller of the two, compared
// as signed numbers. This records that choice. It does not make the call.
u32 cciKeepSmaller(u32 first, u32 second);

// A nonzero word skips the next two calls. A zero word takes them.
// This records the choice. It does not make the calls.
bool cciSkipsWhenSet(u32 word);

// A positive value continues. Zero stops. A negative value stops.
// This records the choice. It does not make the call.
bool cciPositiveContinues(u32 value);

// On the positive path, a zero word continues. A nonzero word skips
// ahead. This records the choice. It does not make the call.
bool cciPositiveZeroContinues(u32 word);

// On that zero word, the path stores 6 and 1. This records those
// constants. It does not store.
bool cciPositiveStores(u32 six, u32 one);

// Beside those constants, the path stores 0. This records that 0.
// It does not store.
bool cciPositiveClears(u32 value);

// Before that compare, the positive path stores 0 in both words.
// This records those zeros. It does not store.
bool cciPositiveClearsPair(u32 first, u32 second);

// The next store keeps a halfword as a signed value. A halfword of
// 32768 or more sign-extends. This records that value. It does not
// load.
u32 cciSignHalf(u32 half);

// The call stops when its first argument is missing. A present first
// argument continues. This records the choice. It does not make the
// call.
bool cciCallFirstMissing(u32 argument);

// A missing second argument is the same failure and stops. A present
// second argument continues. This records the choice. It does not
// make the call.
bool cciCallSecondMissing(u32 argument);

// That failure returns 1. This records the result. It does not make
// the call.
constexpr u32 kCciCallMissing = 1u;
bool cciCallMissingResult(u32 result);

// That failure stores 1 through its third argument. This records the
// stored value. It does not store.
bool cciCallMissingStores(u32 stored);

// After both arguments are present, a nonzero byte skips the next
// compare. A zero byte takes that compare. This records the choice.
// It does not load the byte.
bool cciCallByteSkips(u32 value);

// On a zero byte, the compare continues when the later word is at
// least the sum of the earlier word and the added word. A smaller
// word stops. The sum wraps. This records the compare. It does not
// load the words.
bool cciCallSumContinues(u32 later, u32 earlier, u32 added);

// A failing compare is the CCI bad-parameter failure and stores 0x20
// through its third argument. This records the stored value. It does
// not store.
bool cciCallSumStores(u32 stored);

// That failure returns 0x20. This records the result. It does not
// make the call.
bool cciCallSumResult(u32 result);

// The continue path stores 1. This records the stored value. It does
// not store.
constexpr u32 kCciCallContinue = 1u;
bool cciCallContinueStores(u32 stored);

// After that store, the continue path sets the next value to 0. This
// records that 0. It does not set it.
bool cciCallContinueClears(u32 value);

// After that clear, a zero byte skips the next compare. A nonzero
// byte takes that compare. This records the choice. It does not load
// the byte.
bool cciCallContinueByteSkips(u32 value);

// A nonzero word takes the other path. A zero word stays. This
// records the choice. It does not load the word.
bool cciCallWordSkips(u32 value);

// On a zero word, the compare continues when the sum of the earlier
// word and the added word is at least the later word. A smaller sum
// leaves. The sum wraps. This records the compare. It does not load
// the words.
bool cciCallZeroSumContinues(u32 earlier, u32 added, u32 later);

// The covering path passes that sum as the call's third argument.
// This records the sum. It does not make the call.
bool cciCallCoveringPassesSum(u32 third, u32 earlier, u32 added);

// After the call, the word is increased by 1. The sum wraps. This
// records that increase. It does not make the call.
bool cciCallCoveringAddsOne(u32 value, u32 word);

// The increased word is stored back and stored again. Both stored
// values match the increase. This records those values. It does not
// make the call.
bool cciCallCoveringStoresOne(u32 stored, u32 again, u32 word);

// The following byte is increased by 1. This records that increase.
// It does not make the call.
bool cciCallCoveringAddsByte(u32 value, u32 byte);

// The increased byte is stored back. The stored byte keeps the low
// eight bits. This records that stored byte. It does not make the
// call.
bool cciCallCoveringStoresByte(u32 stored, u32 byte);

// A following word is copied unchanged. This records that copy. It
// does not make the call.
bool cciCallCoveringCopies(u32 stored, u32 word);

// The next compare leaves when the first word is at least the
// second. A smaller first word stays. This records the compare. It
// does not load the words.
bool cciCallPairLeaves(u32 first, u32 second);

// A smaller first word loads one word at that index. This records
// the index. It does not load the word.
bool cciCallPairIndexes(u32 index, u32 first);

// The index is then increased by 1 and stored. The sum wraps. This
// records that stored index. It does not load the word.
bool cciCallPairAdvances(u32 stored, u32 index);

// After that store, the call's third argument is the index. This
// records that index. It does not make the call.
bool cciCallPairPassesIndex(u32 third, u32 index);

// After the call, the word is increased by 1 and stored. The sum
// wraps. This records that stored word. It does not make the call.
bool cciCallPairAddsOne(u32 stored, u32 word);

// The path then returns to the compare. This records that return.
// It does not make the call.
bool cciCallPairRepeats();

// The leave path stores 0 through its third argument. This records
// that stored value. It does not store.
bool cciCallPairStores(u32 stored);

// The leave path returns 0. This records the result. It does not
// make the call.
bool cciCallPairResult(u32 result);

// On a nonzero word, the compare continues when the sum of the
// earlier word and the added word is at least the later word. A
// smaller sum leaves. The sum wraps. This records the compare. It
// does not load the words.
bool cciCallNonzeroSumContinues(u32 earlier, u32 added, u32 later);

// When the sum covers, the call passes the object and then the third
// argument. This records those arguments. It does not make the call.
bool cciCallNonzeroPasses(u32 first, u32 object, u32 second, u32 third);

// After the call, a zero word through the third argument skips. A
// nonzero word stays. This records the choice. It does not load the
// word.
bool cciCallNonzeroWordSkips(u32 word);

// The zero word subtracts the second word from the first. The
// difference wraps. This records that difference. It does not load
// the words.
bool cciCallZeroSubtracts(u32 difference, u32 first, u32 second);

// The difference and the second word are stored. This records those
// stored values. It does not load the words.
bool cciCallZeroStoresDifference(u32 stored, u32 again, u32 first, u32 second);

// A nonzero next word skips. A zero next word stays. This records
// the choice. It does not load the word.
bool cciCallNextWordSkips(u32 word);

// A zero next word stores 0 beside the other word. This records
// those stored values. It does not load the word.
bool cciCallZeroNextStores(u32 stored, u32 beside, u32 word);

// After that store, the path returns to the compare. This records
// that return. It does not make the call.
bool cciCallZeroNextRepeats();

// A nonzero next word passes the second word as the call's third
// argument. This records that argument. It does not make the call.
bool cciCallNextPassesSecond(u32 third, u32 second);

// After the call, 1 is stored. This records that stored value. It
// does not make the call.
bool cciCallNextStoresOne(u32 stored);

// The byte is then increased by 1. This records that increase. It
// does not make the call.
bool cciCallNextAddsByte(u32 value, u32 byte);

// That byte is stored back. The stored byte keeps the low eight
// bits. This records that stored byte. It does not make the call.
bool cciCallNextStoresByte(u32 stored, u32 byte);

// After the stored byte, the path continues into the compare.
// This records that continuation. It does not load the words.
bool cciCallNextEntersCompare();

// A nonzero word through the third argument is returned. This
// records that result. It does not make the call.
bool cciCallNonzeroReturns(u32 result, u32 word);

// After that call, a zero word through the second argument skips. A
// nonzero word stays. This records the choice. It does not load the
// word.
bool cciCallSecondSkips(u32 word);

// A nonzero word through the second argument is returned. This
// records that result. It does not make the call.
bool cciCallSecondReturns(u32 result, u32 word);

// On the zero path, a following word skips when it is zero. A
// nonzero word stays. This records the choice. It does not load
// the word.
bool cciCallZeroFollowSkips(u32 word);

// The next word on that path skips when it is zero. A nonzero
// word stays. This records the choice. It does not load the word.
bool cciCallZeroPathNextSkips(u32 word);

// When that word is nonzero, the loaded index is multiplied by 5.
// The product wraps. This records that product. It does not make
// the call.
bool cciCallZeroScales(u32 product, u32 index);

// The product is then taken four bytes at a time. The sum wraps.
// This records that address. It does not make the call.
bool cciCallZeroStrides(u32 address, u32 base, u32 product);

// The following call passes a pointer loaded from the object and
// then a word loaded from the object. This records those arguments.
// It does not make the call.
bool cciCallZeroPasses(u32 first, u32 pointer, u32 second, u32 word);

// After that call, a word is increased by 1. The sum wraps. This
// records that increase. It does not make the call.
bool cciCallZeroAdds(u32 value, u32 word);

// A system barrier runs before the increased word is stored through
// the pointer. This records that barrier. It does not store the word.
bool cciCallZeroBarrier();

// The increased word is stored through the pointer. This records
// that store. It does not make the call.
bool cciCallZeroStores(u32 stored, u32 value);

// After the increased word is stored, a zero is stored. This
// records that zero. It does not make the call.
bool cciCallZeroClears(u32 stored);

// A system barrier runs before another word is stored through a
// pointer. This records that barrier. It does not store the word.
bool cciCallZeroCopyBarrier();

// The loaded word is stored through the pointer. This records that
// store. It does not make the call.
bool cciCallZeroCopies(u32 stored, u32 word);

// The loaded index is multiplied by 5 again. The product wraps.
// This records that product. It does not make the call.
bool cciCallZeroScalesAgain(u32 product, u32 index);

// The product is then taken four bytes at a time as the call's
// second argument. The sum wraps. This records that argument. It
// does not make the call.
bool cciCallZeroStridesAgain(u32 second, u32 base, u32 product);

// The call's result is stored through the second argument. This
// records that store. It does not make the call.
bool cciCallZeroStoresResult(u32 stored, u32 result);

// After that store, a nonzero word through the second argument
// skips. A zero word stays. This records the choice. It does not
// load the word.
bool cciCallZeroResultSkips(u32 word);

// On the stay, a zero is stored. This records that zero. It does
// not make the call.
bool cciCallZeroStayClears(u32 stored);

// The word through the second argument is loaded again and
// returned. This records that result. It does not make the call.
bool cciCallZeroReloads(u32 result, u32 word);

// A system barrier runs before the second argument is stored
// through the object. This records that barrier. It does not store
// the word.
bool cciCallStoreBarrier();

// The second argument is stored through the object. This records
// that store. It does not make the call.
bool cciCallStoresSecond(u32 stored, u32 second);

// The following function runs a system barrier before the second
// argument is stored through the object. This records that barrier.
// It does not store the word.
bool cciCallStoreBarrierAgain();

// The second argument is stored through the object again. This
// records that store. It does not make the call.
bool cciCallStoresSecondAgain(u32 stored, u32 second);

// A nonzero word loaded from the object skips. A zero word stays.
// This records the choice. It does not load the word.
bool cciCallObjectWordSkips(u32 word);

// On the stay, the path returns. This records that return. It does
// not make the call.
bool cciCallObjectStayReturns();

// The following function calls with 6. This records that argument.
// It does not make the call.
bool cciCallSix(u32 first);

// The call's result is stored through the object. This records that
// store. It does not make the call.
bool cciCallSixStores(u32 stored, u32 result);

// The call's result is stored again. This records that store. It
// does not make the call.
bool cciCallSixStoresAgain(u32 stored, u32 result);

// A word is added to the call's result. The sum wraps. This records
// that sum. It does not make the call.
bool cciCallSixAdds(u32 sum, u32 word, u32 result);

// The sum is then stored. This records that store. It does not make
// the call.
bool cciCallSixSumStores(u32 stored, u32 sum);

// Another word is added to the stored result. The sum wraps. This
// records that sum. It does not make the call.
bool cciCallSixAddsAgain(u32 sum, u32 stored, u32 word);

// That sum is stored. This records that store. It does not make the
// call.
bool cciCallSixLoopStores(u32 stored, u32 sum);

// The running word is increased by another word. The sum wraps.
// This records that sum. It does not make the call.
bool cciCallSixGrows(u32 sum, u32 word, u32 added);

// The count is increased by 1. The sum wraps. This records that
// increase. It does not make the call.
bool cciCallSixCounts(u32 value, u32 count);

// The increased count keeps the low eight bits. This records that
// byte. It does not make the call.
bool cciCallSixCountByte(u32 kept, u32 value);

// The loop continues while the count is below 2. This records that
// compare. It does not make the call.
bool cciCallSixCountContinues(u32 count);

// After that loop, the path continues while the loaded word is
// positive. This records that compare. It does not make the call.
bool cciCallSixWordContinues(u32 word);

// On the stay, the stored result is increased by the other loaded
// word. The sum wraps. This records that sum. It does not make the
// call.
bool cciCallSixStayAdds(u32 sum, u32 stored, u32 word);

// On the stay, that sum is stored. This records that store. It does
// not make the call.
bool cciCallSixStayStores(u32 stored, u32 sum);

// After that store, the running word is increased by another loaded
// word. The sum wraps. This records that sum. It does not make the
// call.
bool cciCallSixStayGrows(u32 sum, u32 word, u32 added);

// After that add, the count is increased by 1. The sum wraps. This
// records that increase. It does not make the call.
bool cciCallSixStayCounts(u32 value, u32 count);

// After that increase, the count keeps the low eight bits. This
// records that byte. It does not make the call.
bool cciCallSixStayCountByte(u32 kept, u32 value);

// That byte is copied to the index. This records that copy. It does
// not make the call.
bool cciCallSixStayIndex(u32 index, u32 byte);

// The loop continues while the count is below the loaded word. The
// compare is signed. This records that compare. It does not make the
// call.
bool cciCallSixStayBelow(u32 count, u32 word);

// After the loop leaves, a loaded word skips when it is zero. This
// records that skip. It does not make the call.
bool cciCallSixLeaveSkips(u32 word);

// On the nonzero stay, the stored result is increased by the other
// loaded word. The sum wraps. This records that sum. It does not make
// the call.
bool cciCallSixLeaveAdds(u32 sum, u32 stored, u32 word);

// On the nonzero stay, that sum is stored. This records that store.
// It does not make the call.
bool cciCallSixLeaveStores(u32 stored, u32 sum);

// After that nonzero-stay store, the running word is increased by
// another loaded word. The sum wraps. This records that sum. It does
// not make the call.
bool cciCallSixLeaveGrows(u32 sum, u32 word, u32 added);

// After that nonzero-stay add, the count is increased by 1. The sum
// wraps. This records that increase. It does not make the call.
bool cciCallSixLeaveCounts(u32 value, u32 count);

// After that nonzero-stay increase, the count keeps the low eight
// bits. This records that byte. It does not make the call.
bool cciCallSixLeaveCountByte(u32 kept, u32 value);

// On the nonzero stay, that byte is copied to the index. This records
// that copy. It does not make the call.
bool cciCallSixLeaveIndex(u32 index, u32 byte);

// The loop continues while the count differs from the loaded word. An
// equal count leaves. This records that compare. It does not make the
// call.
bool cciCallSixLeaveDiffers(u32 count, u32 word);

// After that loop, a loaded word skips when it is zero. This records
// that skip. It does not make the call.
bool cciCallSixNextSkips(u32 word);

// On the next nonzero stay, the stored result is increased by the
// other loaded word. The sum wraps. This records that sum. It does not
// make the call.
bool cciCallSixNextAdds(u32 sum, u32 stored, u32 word);

// On the next nonzero stay, that sum is stored. This records that
// store. It does not make the call.
bool cciCallSixNextStores(u32 stored, u32 sum);

// After that next-stay store, the running word is increased by another
// loaded word. The sum wraps. This records that sum. It does not make
// the call.
bool cciCallSixNextGrows(u32 sum, u32 word, u32 added);

// After that next-stay add, the count is increased by 1. The sum wraps.
// This records that increase. It does not make the call.
bool cciCallSixNextCounts(u32 value, u32 count);

// After that next-stay increase, the count keeps the low eight bits.
// This records that byte. It does not make the call.
bool cciCallSixNextCountByte(u32 kept, u32 value);

// On the next nonzero stay, that byte is copied to the index. This
// records that copy. It does not make the call.
bool cciCallSixNextIndex(u32 index, u32 byte);

// The next loop continues while the count differs from the loaded
// word. An equal count leaves. This records that compare. It does not
// make the call.
bool cciCallSixNextDiffers(u32 count, u32 word);

// After that loop, the loaded word takes the high path when it is at
// or above 0x10020001. The compare is unsigned. This records that
// compare. It does not make the call.
bool cciCallSixHighPath(u32 word);

// The selected word is stored. This records that store. It does not
// make the call.
bool cciCallSixSelectedStores(u32 stored, u32 word);

// After the selected word is stored, a zero byte is stored. This
// records that byte. It does not make the call.
bool cciCallSixSelectedByte(u32 stored);

// After that byte, the path returns. This records that return. It does
// not make the call.
bool cciCallSixSelectedReturns();

// A zero is stored through the first argument. This records that store.
// It does not make the call.
bool cciCallFirstZero(u32 stored);

// The same zero is stored again. This records that store. It does not
// make the call.
bool cciCallFirstZeroAgain(u32 stored);

// A word from the second argument skips when it is zero. This records
// that skip. It does not make the call.
bool cciCallFirstSkips(u32 word);

// On the nonzero stay, the same zero is stored. This records that
// store. It does not make the call.
bool cciCallFirstStayZero(u32 stored);

// After that store, the count grows by 1. The sum wraps. This records
// that increase. It does not make the call.
bool cciCallFirstStayCounts(u32 value, u32 count);

// After that growth, the count keeps the low eight bits. This records
// that byte. It does not make the call.
bool cciCallFirstStayCountByte(u32 kept, u32 value);

// After that growth, that byte is copied to the index. This records
// that copy. It does not make the call.
bool cciCallFirstStayIndex(u32 index, u32 byte);

// After that copy, the loop continues while the count differs from
// the loaded word. An equal count leaves. This records that compare.
// It does not make the call.
bool cciCallFirstStayDiffers(u32 count, u32 word);

// After that differing loop, a loaded word skips when it is zero.
// This records that skip. It does not make the call.
bool cciCallFirstDifferSkips(u32 word);

// On the following nonzero stay, the same zero is stored. This
// records that store. It does not make the call.
bool cciCallFollowStayZero(u32 stored);

// After that following store, the count grows by 1. The sum wraps.
// This records that increase. It does not make the call.
bool cciCallFollowStayCounts(u32 value, u32 count);

// After that following growth, the count keeps the low eight bits.
// This records that byte. It does not make the call.
bool cciCallFollowStayCountByte(u32 kept, u32 value);

// After that following growth, that byte is copied to the index.
// This records that copy. It does not make the call.
bool cciCallFollowStayIndex(u32 index, u32 byte);

// After that following copy, the loop continues while the count
// differs from the loaded word. An equal count leaves. This records
// that compare. It does not make the call.
bool cciCallFollowStayDiffers(u32 count, u32 word);

// After that loop, the same zero is stored through the first
// argument. This records that store. It does not make the call.
bool cciCallFollowLeaveZero(u32 stored);

// After that store, the same zero is stored again. This records that
// store. It does not make the call.
bool cciCallFollowLeaveZeroAgain(u32 stored);

// After that repeated store, the count grows by 1. The sum wraps.
// This records that increase. It does not make the call.
bool cciCallFollowLeaveCounts(u32 value, u32 count);

// After that repeated growth, the count keeps the low eight bits.
// This records that byte. It does not make the call.
bool cciCallFollowLeaveCountByte(u32 kept, u32 value);

// After that repeated growth, that byte is copied to the count.
// This records that copy. It does not make the call.
bool cciCallFollowLeaveCopied(u32 count, u32 byte);

// After that copy, the loop continues while the byte is below 2.
// A byte of 2 leaves. This records that compare. It does not make
// the call.
bool cciCallFollowLeaveBelow(u32 byte);

// After the below-2 loop, the path continues while the loaded word
// is positive. Zero and negatives leave. This records that compare.
// It does not make the call.
bool cciCallFollowLeavePositive(u32 word);

// On that positive stay, the same zero is stored. This records that
// store. It does not make the call.
bool cciCallFollowPositiveZero(u32 stored);

// After that positive store, the count grows by 1. The sum wraps.
// This records that increase. It does not make the call.
bool cciCallFollowPositiveCounts(u32 value, u32 count);

// After that positive growth, the count keeps the low eight bits.
// This records that byte. It does not make the call.
bool cciCallFollowPositiveCountByte(u32 kept, u32 value);

// After that positive growth, that byte is copied to the index.
// This records that copy. It does not make the call.
bool cciCallFollowPositiveIndex(u32 index, u32 byte);

// After that positive copy, the loop continues while the count is
// below the loaded word. An equal count leaves. A negative limit
// leaves a nonnegative count. This records that compare. It does not
// make the call.
bool cciCallFollowPositiveBelow(u32 count, u32 word);

// After that compare, the path returns. No return value is claimed.
// This records that return. It does not make the call.
bool cciCallFollowPositiveReturns();

// A zero is passed as the second argument. This records that pass.
// It does not make the call.
bool cciCallTailZero(u32 passed);

// After that pass, the path continues by a call. This records that
// call. It does not make the call.
bool cciCallTailContinues();

// The third argument is stored. This records that store. It does not
// make the call.
bool cciCallThirdStores(u32 stored, u32 argument);

// The first argument is kept. This records that keep. It does not
// make the call.
bool cciCallFirstKept(u32 kept, u32 argument);

// The limit is the bitwise not of 0x80000000. This records that
// limit. It does not make the call.
bool cciCallHighBitLimit(u32 limit);

// After that limit, the second argument skips when it is zero. This
// records that skip. It does not make the call.
bool cciCallLimitSkips(u32 word);

// After that skip, a value above the limit takes the high path. An
// equal value stays low. This records that compare. It does not make
// the call.
bool cciCallLimitHigh(u32 word);

// On the low path, the value is decreased by 1. This records that
// decrease. It does not make the call.
bool cciCallLimitLowDecreases(u32 value, u32 decreased);

// After that decrease, the decreased value is copied. This records
// that copy. It does not make the call.
bool cciCallLimitLowCopied(u32 copied, u32 decreased);

// After that copy, an address is prepared. This records that
// preparation. It does not make the call.
bool cciCallLimitLowPrepares();

// After that preparation, the path continues by a call. This records
// that call. It does not make the call.
bool cciCallLimitLowContinues();

// After that call, a negative result takes the branch. Zero and
// positive results stay. This records that compare. It does not make
// the call.
bool cciCallLimitLowNegative(u32 result);

// On that stay, a result above the decreased value takes the high
// path. An equal result stays low. This records that compare. It
// does not make the call.
bool cciCallLimitLowHigher(u32 result, u32 decreased);

// On that low path, a differing result leaves. An equal result
// falls through. This records that branch. It does not make the call.
bool cciCallLimitLowDiffers(u32 result, u32 decreased);

// On that equal fall-through, a zero byte is stored. This records that
// byte. It does not make the call.
bool cciCallLimitLowEqualZero(u32 stored);

// After that stored zero, the path continues. This records that
// continuation. It does not make the call.
bool cciCallLimitLowEqualContinues();

// After that continuation, a missing kept argument skips. A present
// kept argument stays. This records that skip. It does not make the
// call.
bool cciCallLimitJoinSkips(u32 argument);

// On that stay, the limit is copied. This records that copy. It does
// not make the call.
bool cciCallLimitJoinCopies(u32 copied, u32 limit);

// After that copied limit, a zero is set. This records that zero. It
// does not make the call.
bool cciCallLimitJoinClears(u32 value);

// After that set zero, a signed byte is loaded. A byte of 128 or more
// sign-extends. This records that value. It does not load.
u32 cciCallLimitJoinSignByte(u32 byte);

// A zero signed byte skips the walk body. A nonzero signed byte stays.
// This records that skip. It does not make the call.
bool cciCallLimitJoinByteSkips(u32 value);

// After that loaded byte, the limit is decreased by 1. This records that
// decrease. It does not make the call.
bool cciCallLimitJoinDecreases(u32 limit, u32 decreased);

// While the limit is nonzero, the walk repeats. This records that
// repeat. It does not make the call.
bool cciCallLimitJoinWalkRepeats(u32 limit);

// After the walk, a zero remaining limit stays. A nonzero remaining
// limit takes the other path. This records that branch. It does not make
// the call.
bool cciCallLimitJoinRemainderHigh(u32 limit);

// On that exhausted stay, zero is set. This records that zero. It does
// not make the call.
bool cciCallLimitJoinExhaustZero(u32 value);

// On the other path, the limit minus the remainder is formed. This
// records that difference. It does not make the call.
bool cciCallLimitJoinRemainderDiff(u32 result, u32 limit, u32 remainder);

// After that difference, the path continues. This records that
// continuation. It does not make the call.
bool cciCallLimitJoinRemainderContinues();

// After that continuation, a register is compared with zero. Zero
// compares equal. This records that compare. It does not make the call.
bool cciCallLimitJoinRemainderCompares(u32 value);

// After that compare, a negative result stores zero. Zero or a positive
// result leaves the stored value alone. This records that choice. It does
// not make the call.
u32 cciCallLimitJoinRemainderKeeps(u32 compared, u32 stored);

// After that choice, the stored value moves into the return register,
// before the epilogue. This records that move. It does not make the call.
u32 cciCallLimitJoinRemainderReturns(u32 stored);

// After that move, the epilogue pops the saved registers, before the
// return. This records that pop. It does not return.
bool cciCallLimitJoinRemainderPops();

// After that pop, the path returns. This records that return. It does
// not continue past it.
bool cciCallLimitJoinPathReturns();

// The next function saves the frame and the link. This records that
// push. It does not compare.
bool cciNextFunctionSavesFrame();

// A command whose low four bits are 3 (types 2 and 0x40) is recorded by
// its 14-bit index. The groups are 32 wide. wordIndex is index/32. bit is
// 1 shifted by the remainder. Index 0 is legal. An index above 0x3fff is
// not that field. A zero width traps in the platform divider. A repeat of
// the same index skips the insert only while the index is inside the
// current span. The span size is chosen when the set is in use. This
// records the group and the bit. It does not insert the command.
constexpr u32 kOpcode3Group = 32u;
bool opcode3Group(u32 index, u32 *wordIndex, u32 *bit);

// Type 8 in the step switch. This is not packType8. countA is the byte
// at step offset 8 and countB is the byte at offset 9. Each must be 1 or
// 2. low4 and low6 are the low bytes of the halfwords at offsets 4 and 6.
// extraA is the byte at offset 5 and is stored only when countA is 2.
// extraB is the byte at offset 7 and is stored only when countB is 2.
// Bits above those bytes are dropped. The first word's low bits are 9.
// Bits 4..7 hold the sum of the two counts. A sum of 4 stores a second
// word. words receives both, and the second is zero when only one is
// stored. This does not submit the queue.
bool packStep8(u32 countA, u32 countB, u32 low4, u32 extraA, u32 low6,
               u32 extraB, u32 *words, u32 *nwords);

// Type field 0x100. selector is 0..4 and flag is 0 or 1.
// Bits 1 and 2 of the word are set. Bits 0 and 3 are clear.
bool packType0x100(u32 selector, u32 flag, u32 *word);

// Whole words the builder stores on their own: 5, 6, and 7.
bool packFixed(u32 code, u32 *word);

// Chunk word. The low four bits are 0xA. length is 1..65535.
bool packChunk(u32 length, u32 *word);

// The transfer that queues word 6, a payload, one chunk, and word 7
// requires a start of 1 or 2 and a length of at least 1. Each chunk takes
// at most kChunkCap bytes of that length. The service copies that same 15
// and rejects a count above the copy. The clamp already satisfies that
// compare. This does not submit a queue.
constexpr u32 kChunkCap = 15u;
bool clampChunk(u32 start, u32 length, u32 *taken);

// Low two bits of field land in bits 4..5. The low bits of the word are 4.
bool packSelect4(u32 field, u32 *word);

// Low two bits of field land in bits 4..5. The low bits of the word are 5.
bool packSelect5(u32 field, u32 *word);

// Low four bits of nibble land in bits 4..7. The low bits of the word are 0x308.
bool packNibble(u32 nibble, u32 *word);

// Type field 4. scale is the builder field at offset 0x18, not a byte of the step.
// The open path stores kType4Scale there. The formula stays general.
// value is the step's second word and must be at most 13000000.
// A zero scale is refused. The Windows builder traps on that scale.
// scale * value must fit in 32 bits. The word is the low 32 bits of that
// product shifted left by 4, with the low bits set to 2.
//
// The open path stores 192 as the type-4 scale and copies 16 as the byte
// limit used by type 1 and type 0x20. The kernel does not write either value.
constexpr u32 kType4Scale = 192u;
constexpr u32 kCommandByteLimit = 16u;

bool packType4(u32 scale, u32 value, u32 *word);

// Flag bit 0x800 stores the type-4 value from the 8-byte record, with zero
// written as 1, then divides that stored dword by 10. The quotient is the
// value passed to packType4. The scale stays the builder scale. The divide
// is unsigned and keeps no remainder. A stored 1 divides to 0, and the
// type-4 word is then 2. This does not submit a queue.
u32 type4Quotient(u32 stored);

// Type field 8. One call of the payload builder.
// index is the dword at descriptor offset 0xc.
// start is the byte at offset 0x14. A value above 255 is not that byte.
// limit is the dword at offset 0x10. The compare is unsigned.
// byte15 is the byte at offset 0x15. byte16 is the byte at offset 0x16.
// payload has nbytes bytes. A zero count takes a null payload.
// words receives the three command words. nwords is how many the queue would
// take from the front. consumed is how many payload bytes this call copied.
// The low bits are 9 when nbytes is not zero and byte16 is zero, otherwise 0xB.
// A nonzero start stores index and begins the payload after that byte.
// The copy stops at limit or at the end of the payload.
// The first word is then combined with the stopping index shifted left by 4.
// If byte15 is set and bytes remain, that field is 15.
// A chunk that would write at byte offset 12 or beyond is refused.
// That word is the builder index, not a command. Nothing here submits a queue.
bool packType8(u32 index, u32 start, u32 limit, u32 byte15, u32 byte16,
               const unsigned char *payload, u32 nbytes,
               u32 *words, u32 *nwords, u32 *consumed);

// The HAL filler stores this dword on the request before any command word.
// Values from 100 through 1000 are kept. Every other value is stored as 400.
u32 storedTiming(u32 value);

// Flag bit 1 selects start 2 and a 16-bit index. Otherwise the start is 1
// and the index keeps its low 8 bits. Flag bit 0x40 sets byte16, which makes
// the type-8 low bits 0xB. length and indexField are halfwords. The filler
// stores byte15 as 0; the service may set that byte later. This does not
// apply the master's chunk limit and does not submit a queue.
bool selectType8(u32 flags, u32 indexField, u32 length,
                 u32 *start, u32 *index, u32 *byte16);

// The service adds the start byte to the length and compares the sum with 11.
// The filler stores that start as 1 or 2 and that length as a halfword.
// The write path rejects a start above 2 before the compare.
// A sum above 11 takes the split path. That path multiplies by 10 and reads
// the opened record. This predicate records the decision and does not split.
constexpr u32 kChunkThreshold = 11u;
constexpr u32 kChunkFactor = 10u;
bool chunkSplits(u32 start, u32 length);

// The split measures the opened span, the end minus the start. It
// subtracts 3, divides by 3, and multiplies by kChunkFactor. A remainder
// of 1 adds 3. A remainder of 2 adds 7. The arithmetic is unsigned, so a
// span below 3 wraps. The try accepts a halfword length when the budget
// covers it. A second try runs the same budget on a prepared value.
// This does not read the opened record and does not split the transfer.
u32 splitBudget(u32 span);
bool splitCovers(u32 span, u32 length);

// The payload limit starts at kChunkFactor. A start plus a length above
// that limit raises this pass to kChunkThreshold when longChunk is set,
// and the next pass then uses start 0. longChunk is the setup mark, not
// the split decision. taken is the bytes this pass can copy: the smaller
// of the length and the gap from start to the limit. start is 0, 1, or 2.
// This does not copy the payload and does not submit a queue.
bool chunkPass(u32 start, u32 length, u32 longChunk,
               u32 *limitOut, u32 *nextStart, u32 *taken);

// The operation that follows the payload with one type-4 command.
// start is the byte the filler stored. A start of 0 accepts a length
// of 1 through kChunkFactor. Any other start accepts a length of at
// least 1 and does not apply that cap. The type-4 value is the caller's
// and is packed by packType4. This does not queue the command.
bool type4AppendAccepts(u32 start, u32 length);

// The clock setter accepts only 100, 400, and 1000. storedTiming still
// keeps every value from 100 through 1000, so 200 survives the filler
// and is rejected here. Each master owns three bits at master*3.
// 100 stores 1, 400 stores 2, and 1000 stores 4, shifted by that stride.
// source is 1 for 1000 and 0 for the other two. A master above 9 does
// not fit in one dword. This does not program the clock.
bool clockField(u32 timing, u32 master, u32 *field, u32 *source);

// Before the setter stores the field, it tests two busy bits. Master 1
// watches bits 2 and 3. Every other master watches bits 0 and 1. Both
// bits set refuses the clock. One bit set is still accepted. The timing
// switch then replaces the pair, so this test is not the stored field.
// This does not program the clock.
bool clockBusy(u32 master, u32 flags);

// An unforced set skips programming when the bits this timing would
// store are already set. 100 checks the low bit of the master's three,
// 400 the middle bit, and 1000 the high bit. A nonzero force does not
// skip. A timing outside 100, 400, and 1000 does not skip. A master
// above 9 does not fit. This does not program the clock.
bool clockSkips(u32 force, u32 timing, u32 master, u32 existing);

// The store that follows an accepted program replaces that master's
// three bits and leaves every other master in the same dword. 100
// writes 1, 400 writes 2, and 1000 writes 4, at the same stride of 3.
// A timing outside those three is refused. A master above 9 does not
// fit. The skip path does not perform this store. This does not
// program the clock.
bool clockMerge(u32 existing, u32 timing, u32 master, u32 *field);

// Bytes copied out of the data words of a read. The first word skips
// its low byte and supplies the next three, low to high. Each later word
// supplies four bytes, low byte first. count is 1..kChunkCap. One word
// covers up to three bytes. Every four bytes after that need another word.
// This is not the register word at 0x118 or 0x218. This does not read
// a register.
bool unpackRead(const u32 *words, u32 nwords, u32 count, unsigned char *out);

// Flag bit 0x800 calls this before the payload builder. length must be 0, 1,
// or 2. records holds recordCount blocks of 8 bytes. The first block's
// halfword is the index. Its dword at offset 4 is the type-4 value, and a
// zero there is stored as 1. type4Quotient divides that stored value by 10
// before the type-4 packer.
// Length 2 copies byte 3 and then byte 2. Length 1 copies byte 2 once.
// saved is the dword the filler stored at request offset 0x1c. A value of 1
// stops after one record. Flag bit 0x1000 gathers more records while each
// next index is exactly the width above the last, and the payload stays at
// most 12 bytes. When saved is not 1 the walk reads one index past the last
// gathered record. Nothing here submits a queue.
bool gatherShort(u32 length, u32 flags, u32 saved,
                 const unsigned char *records, u32 recordCount,
                 u32 *index, u32 *type4,
                 unsigned char *payload, u32 *count);

// The filler stores the saved count as 1. Flag bit 0x800 replaces it
// with the low 16 bits of half. A stored 0 is legal, and the write loop
// does not start. After a pass, the saved count decreases by
// captured/width. captured is the length measured for that pass. width
// is that same length, so the quotient is 1, unless a gather replaced
// the length with a byte count and left the width at 1 or 2. A zero
// width traps. The divide and the subtract are unsigned. This does not
// run the pass.
u32 savedCount(u32 flags, u32 half);
bool savedAfterPass(u32 saved, u32 captured, u32 width, u32 *left);

} // namespace cci

#endif
