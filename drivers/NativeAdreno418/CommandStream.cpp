// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "CommandStream.h"

#include "BoardConstants.h"

namespace adreno {
namespace pm4 {

// ---------------------------------------------------------------------------
// Microcode
// ---------------------------------------------------------------------------

UcodeTarget ucodeTarget(CpUcode which)
{
    if (which == CpUcode::Pfp) {
        return UcodeTarget{ lumia950::kRegCpPfpUcodeAddr, lumia950::kRegCpPfpUcodeData };
    }
    return UcodeTarget{ lumia950::kRegCpMeRamWaddr, lumia950::kRegCpMeRamData };
}

bool planUcodeLoad(const u32 *blob, u32 blobWords, CpUcode which, UcodePlan *plan)
{
    if (!blob || !plan) { return false; }
    // Two words is the shortest thing that is an image: a version and one word.
    if (blobWords < 2) { return false; }
    // An all-ones version is the window not answering, and zero is not a
    // version a firmware image carries; either way there is nothing to load.
    if (blob[0] == 0xffffffffu || blob[0] == 0) { return false; }

    const UcodeTarget target = ucodeTarget(which);
    plan->addressIndex = target.addressIndex;
    plan->dataIndex = target.dataIndex;
    plan->data = blob + 1;
    plan->dataWords = blobWords - 1;
    plan->version = blob[0];
    return true;
}

u32 ucodeWriteCount(const UcodePlan &plan)
{
    // The address write, then one write per word through the data port.
    return plan.data ? 1 + plan.dataWords : 0;
}

namespace {

bool pm4ImageAcceptable(u32 words)
{
    // adreno_ringbuffer_read_pm4_ucode: byte length % 12 == 4, which is a word
    // count one past a multiple of three, and the stub has to fit in the image.
    const u32 stubEnd = 1 + lumia950::kA418Pm4BootstrapWords;
    return words >= stubEnd && (words % 3) == 1;
}

bool pfpImageAcceptable(u32 words)
{
    const u32 stubEnd = 1 + lumia950::kA418PfpBootstrapWords;
    // Version sits at word 5, so the image has to be long enough for that too.
    return words >= stubEnd && words > 5;
}

} // namespace

bool planA418ColdLoad(const u32 *pm4, u32 pm4Words, const u32 *pfp, u32 pfpWords,
                      A418ColdLoad *out)
{
    if (out) { *out = A418ColdLoad{}; }
    if (!pm4 || !pfp || !out) { return false; }
    if (!pm4ImageAcceptable(pm4Words) || !pfpImageAcceptable(pfpWords)) { return false; }
    if (pm4[1] == 0xffffffffu || pfp[5] == 0xffffffffu) { return false; }

    const u32 pm4Payload = pm4Words - 1;
    const u32 pfpPayload = pfpWords - 1;
    // bootstrap_size = pm4Payload + pfpPayload + 5, and the packet count argument
    // is bootstrap_size - 1: four size/address words plus the two images.
    const u32 bootstrapPayload = pm4Payload + pfpPayload + 4;
    const u32 bootstrapHeader = header(kOpBootstrap, bootstrapPayload);
    if (bootstrapHeader == 0) { return false; }

    out->pm4Version = pm4[1];
    out->pfpVersion = pfp[5];
    out->pm4Words = pm4Words;
    out->pfpWords = pfpWords;
    out->pm4StubStart = 1;
    out->pm4StubWords = lumia950::kA418Pm4BootstrapWords;
    out->pm4StubAddress = 0;
    out->pfpStubStart = 1;
    out->pfpStubWords = lumia950::kA418PfpBootstrapWords;
    out->pfpStubAddress = 0;
    out->pfpLoopAddress = lumia950::kA418PfpLoopAddress;
    out->pfpLoopInstruction = lumia950::kA418PfpLoopInstruction;
    out->meCntl = 0;
    out->bootstrapHeader = bootstrapHeader;
    out->pfpPayloadWords = pfpPayload;
    out->pfpLoadAddress = 0;
    out->pm4PayloadWords = pm4Payload;
    out->pm4LoadAddress = 0;
    out->submitBackoff = 2;
    return true;
}

u32 writeA418BootstrapHeader(const A418ColdLoad &load, u32 *out, u32 capacity)
{
    if (!out || capacity < 5 || load.bootstrapHeader == 0) { return 0; }
    out[0] = load.bootstrapHeader;
    out[1] = load.pfpPayloadWords;
    out[2] = load.pfpLoadAddress;
    out[3] = load.pm4PayloadWords;
    out[4] = load.pm4LoadAddress;
    return 5;
}

u32 writeA418BootstrapTrailer(const A418ColdLoad &load, u32 *out, u32 capacity)
{
    if (!out || capacity < 6 || load.bootstrapHeader == 0) { return 0; }
    // 0x20000000 + A4XX_CP_RB_WPTR, then an all-ones mask and an add of 2.
    out[0] = header(kOpRegRmw, 3);
    out[1] = 0x20000000u + lumia950::kRegCpRbWptr;
    out[2] = 0xffffffffu;
    out[3] = 0x00000002u;
    out[4] = header(kOpInterrupt, 1);
    out[5] = 0;
    return 6;
}

u32 writeA418MeInit(u32 *out, u32 capacity)
{
    // a3xx_rb_init, the rb_init a4xx's gpudev points at. Seventeen payload words.
    static const u32 kPayload[] = {
        0x000003f7u, 0x00000000u, 0x00000000u, 0x00000000u,
        0x00000080u, 0x00000100u, 0x00000180u, 0x00006600u,
        0x00000150u, 0x0000014eu, 0x00000154u, 0x00000001u,
        0x00000000u, 0x00000000u, 0x20000000u, 0x00000000u,
        0x00000000u,
    };
    constexpr u32 kWords = 1 + sizeof kPayload / sizeof kPayload[0];
    if (!out || capacity < kWords) { return 0; }
    out[0] = header(kOpMeInit, sizeof kPayload / sizeof kPayload[0]);
    if (out[0] == 0) { return 0; }
    for (u32 index = 0; index < sizeof kPayload / sizeof kPayload[0]; index++) {
        out[1 + index] = kPayload[index];
    }
    return kWords;
}

bool ringBaseUsable(u32 address, u32 ringBytes)
{
    if (ringBytes == 0 || (ringBytes & (ringBytes - 1)) != 0) { return false; }
    // An address with no device behind it is not a ring the CP can walk, and the
    // alignment rule is the ring's own size, not a fixed 4 KiB.
    if (address == 0 || address == 0xffffffffu) { return false; }
    return (address & (ringBytes - 1)) == 0;
}

u32 header(u32 opcode, u32 payloadDwords)
{
    // cp_type3_packet / OUT_PKT3: the field is (cnt - 1), so cnt starts at 1.
    if (payloadDwords == 0 || payloadDwords > kMaxPayloadDwords) { return 0; }
    if (opcode > 0xffu) { return 0; }
    return kType3 | ((payloadDwords - 1) << kCountShift) | (opcode << kOpcodeShift);
}

u32 packetDwords(u32 payloadDwords)
{
    if (payloadDwords == 0 || payloadDwords > kMaxPayloadDwords) { return 0; }
    return 1 + payloadDwords;
}

u32 writeNop(u32 *out, u32 capacity, u32 payloadDwords)
{
    if (!out || capacity < 1) { return 0; }
    const u32 words = packetDwords(payloadDwords);
    if (words == 0 || words > capacity) { return 0; }
    out[0] = header(kOpNop, payloadDwords);
    for (u32 index = 1; index < words; index++) { out[index] = 0; }
    return words;
}

u32 writeWaitForIdle(u32 *out, u32 capacity)
{
    if (!out || capacity < 2) { return 0; }
    out[0] = header(kOpWaitForIdle, 1);
    out[1] = 0;
    return 2;
}

u32 writeCacheFlush(u32 *out, u32 capacity, u32 event, bool interrupt)
{
    if (!out || capacity < 2) { return 0; }
    out[0] = header(kOpEventWrite, 1);
    out[1] = event | (interrupt ? kEventIrq : 0u);
    return 2;
}

u32 writeFence(u32 *out, u32 capacity, u32 address, u32 value, bool interrupt)
{
    if (!out || capacity < 4) { return 0; }
    out[0] = header(kOpEventWrite, 3);
    out[1] = kEventCacheFlushTs | (interrupt ? kEventIrq : 0u);
    out[2] = address;
    out[3] = value;
    return 4;
}

u32 writeSubmissionTail(u32 *out, u32 capacity, u32 fenceAddress, u32 fenceValue,
                        bool interrupt)
{
    if (!out) { return 0; }
    // 2 words for the flush, 2 for the wait, 4 for the fence.
    constexpr u32 kTailWords = 2 + 2 + 4;
    if (capacity < kTailWords) { return 0; }

    const u32 flush = writeCacheFlush(out, capacity, kEventHlsqFlush, false);
    const u32 wait = writeWaitForIdle(out + flush, capacity - flush);
    const u32 fence = writeFence(out + flush + wait, capacity - flush - wait,
                                 fenceAddress, fenceValue, interrupt);
    // All three fit or none was written: a tail with the fence missing would
    // leave a submission no one can wait for.
    if (flush == 0 || wait == 0 || fence == 0) { return 0; }
    return flush + wait + fence;
}

bool ringHasRoom(u32 writePointer, u32 readPointer, u32 ringDwords, u32 submissionDwords)
{
    if (ringDwords == 0 || submissionDwords == 0) { return false; }
    if (submissionDwords >= ringDwords) { return false; }
    // The mask below is the ring arithmetic; it is only the bound when the ring
    // is a power of two, which the CP requires and a caller could still get wrong.
    if ((ringDwords & (ringDwords - 1)) != 0) { return false; }
    // The pointers are dword indices; a stale one is masked into the ring first,
    // exactly as the ring arithmetic in AdrenoCore does.
    const u32 write = writePointer & (ringDwords - 1);
    const u32 read = readPointer & (ringDwords - 1);
    const u32 used = (write - read) & (ringDwords - 1);
    // One word of slack: a ring whose pointers meet is indistinguishable from an
    // empty one, so a submission never fills it completely.
    const u32 free = ringDwords - used - 1;
    return submissionDwords <= free;
}

u32 ringWritePointerAfter(u32 writePointer, u32 submissionDwords, u32 ringDwords)
{
    if (ringDwords == 0 || (ringDwords & (ringDwords - 1)) != 0) { return 0; }
    return (writePointer + submissionDwords) & (ringDwords - 1);
}

bool fenceReached(u32 last, u32 target)
{
    // Signed difference: a fence at 0xfffffff0 is reached by a counter that
    // wrapped through zero to 0x00000004.
    return static_cast<int>(last - target) >= 0;
}

void fenceWaitBegin(FenceWaiter *waiter, u32 target)
{
    if (!waiter) { return; }
    waiter->target = target;
    waiter->polls = 0;
}

FenceWait fenceWaitPoll(FenceWaiter *waiter, u32 sample)
{
    if (!waiter) { return FenceWait::TimedOut; }
    if (fenceReached(sample, waiter->target)) {
        waiter->polls = 0;
        return FenceWait::Complete;
    }
    waiter->polls++;
    // The budget is spent after exactly kFencePolls reads that did not see the
    // value, and a timed-out waiter stays timed out until it is begun again.
    return waiter->polls >= kFencePolls ? FenceWait::TimedOut : FenceWait::Pending;
}

} // namespace pm4
} // namespace adreno
