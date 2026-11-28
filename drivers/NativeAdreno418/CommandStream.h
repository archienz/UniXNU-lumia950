// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// The command processor's stream (rungs 4 and 5, core only).
//
// The a4xx CP takes PM4 **type 3** packets. The header both writers agree on —
// mainline v5.15 `OUT_PKT3` in drivers/gpu/drm/msm/adreno/adreno_gpu.h, and
// `cp_type3_packet` in the talkman kernel's drivers/gpu/msm/adreno_pm4types.h —
// is type 0b11 in bits 31:30, (payload_words - 1) in bits 29:16, and the opcode
// in bits 15:8. The opcodes are the same numbers in adreno_pm4.xml.h and in
// that KGSL header:
//
//   CP_TYPE3_PKT     0xc0000000       CP_NOP             0x10
//   CP_WAIT_FOR_IDLE 0x26             CP_EVENT_WRITE     0x46
//   CP_REG_RMW       0x21             CP_INTERRUPT       0x40
//   CP_ME_INIT       0x48             CP_BOOTSTRAP_UCODE 0x6f
//   CACHE_FLUSH_TS   4 (event)        CACHE_FLUSH        6 (event)
//   HLSQ_FLUSH       7 (event)
//
// a4xx_gpu.c submits in this order, and it is the shape a fence has to follow:
//
//   CP_EVENT_WRITE  HLSQ_FLUSH
//   CP_WAIT_FOR_IDLE  0x00000000            (one payload word, always zero)
//   CP_EVENT_WRITE  CACHE_FLUSH_TS | BIT(31), fenceAddress, value
//
// BIT(31) in the event word raises CACHE_FLUSH_TS' interrupt; without it the
// packet still writes the value. The third form is the fence: a dword in memory
// that the CPU polls, and it is the only proof a submission finished.
//
// Nothing here allocates or submits. The caller owns the ring and the memory a
// fence points at; this file only builds the words and does the arithmetic.
#ifndef NATIVE_ADRENO418_COMMAND_STREAM_H
#define NATIVE_ADRENO418_COMMAND_STREAM_H

#include "AdrenoTypes.h"

namespace adreno {
namespace pm4 {

constexpr u32 kType3 = 0xc0000000u;
constexpr u32 kCountShift = 16;
constexpr u32 kOpcodeShift = 8;
// The field stores payload_words - 1, so a payload of 0x3fff still fits in 14 bits.
constexpr u32 kMaxPayloadDwords = 0x3fffu;

constexpr u32 kOpNop = 0x10;
constexpr u32 kOpWaitForIdle = 0x26;
constexpr u32 kOpRegRmw = 0x21;
constexpr u32 kOpInterrupt = 0x40;
constexpr u32 kOpEventWrite = 0x46;
constexpr u32 kOpMeInit = 0x48;
constexpr u32 kOpBootstrap = 0x6f;

constexpr u32 kEventCacheFlushTs = 4;
constexpr u32 kEventCacheFlush = 6;
constexpr u32 kEventHlsqFlush = 7;

// BIT(31) of the event word asks the CP to raise the event's interrupt as well.
constexpr u32 kEventIrq = 1u << 31;

// A packet header. `payloadDwords` is the number of words that follow, and the
// header stores that number minus one with the opcode in bits 15:8. A payload
// of zero is refused: both writers' macros subtract one before shifting.
u32 header(u32 opcode, u32 payloadDwords);

// Header plus payload.
u32 packetDwords(u32 payloadDwords);

// Each builder writes a whole packet into `out` and returns the words written,
// or 0 when the packet does not fit in `capacity` and nothing was written.
u32 writeNop(u32 *out, u32 capacity, u32 payloadDwords);
u32 writeWaitForIdle(u32 *out, u32 capacity);
u32 writeCacheFlush(u32 *out, u32 capacity, u32 event, bool interrupt);
u32 writeFence(u32 *out, u32 capacity, u32 address, u32 value, bool interrupt);

// The submission sequence a4xx_gpu.c uses, with the fence last: the flush, the
// wait, then the fence write. Returns the words written, or 0 if it does not fit.
u32 writeSubmissionTail(u32 *out, u32 capacity, u32 fenceAddress, u32 fenceValue,
                        bool interrupt);

// Ring pacing. Both pointers are dword indices into a ring of `ringDwords`; the
// write pointer moves by whole packets, and a submission that does not fit is
// refused rather than wrapped over work the CP has not read.
bool ringHasRoom(u32 writePointer, u32 readPointer, u32 ringDwords, u32 submissionDwords);
u32 ringWritePointerAfter(u32 writePointer, u32 submissionDwords, u32 ringDwords);

// ---------------------------------------------------------------------------
// Getting a command processor at all (the gate on rung 4)
//
// A ring is not enough to submit work: the a4xx CP runs microcode. Two loaders
// exist and they are not the same one.
//
// Mainline v5.15 a4xx_hw_init linear-loads each blob: word 0 is the version it
// logs, words [1, length) go to CP_ME_RAM or CP_PFP_UCODE at address 0, then
// CP_ME_CNTL = 0. That function has no Adreno 418 case. planUcodeLoad is that
// linear plan.
//
// The kernel that boots this phone is KGSL. adreno-gpulist.h's ADRENO_REV_A418
// (core 4, major 1, minor 8) sets ADRENO_USE_BOOTSTRAP and names the images
// a420_pm4.fw and a420_pfp.fw. adreno_ringbuffer_cold_start AHB-writes only the
// bootstrap stub, then a CP_BOOTSTRAP_UCODE packet carries the rest, and
// a3xx_rb_init (a4xx's rb_init) submits CP_ME_INIT. PM4's recorded version is
// word 1 and the byte length must be one dword past a multiple of three dwords;
// PFP's recorded version is word 5. planA418ColdLoad is that sequence. This
// repository carries neither image, so neither plan programs a ring.
// ---------------------------------------------------------------------------

enum class CpUcode {
    Pm4,  // the micro engine's command stream interpreter
    Pfp,  // the prefetch parser
};

struct UcodeTarget {
    u32 addressIndex;  // dword index of the address register
    u32 dataIndex;     // dword index of the data port
};

UcodeTarget ucodeTarget(CpUcode which);

struct UcodePlan {
    u32 addressIndex;
    u32 dataIndex;
    const u32 *data;   // the image after its version word
    u32 dataWords;
    u32 version;       // word 0 of the blob, as the driver logs it
};

// Accepts a blob of whole 32-bit words and fills in the plan. A blob with no
// version word, with nothing after it, or whose version reads all ones (a dead
// window, not a version) is refused.
bool planUcodeLoad(const u32 *blob, u32 blobWords, CpUcode which, UcodePlan *plan);

// Register writes the plan costs: one address, then one per image word.
u32 ucodeWriteCount(const UcodePlan &plan);

// ---------------------------------------------------------------------------
// The Adreno 418 cold load (KGSL), still without the firmware bytes.
//
// The image words themselves are not copied into the packet by these writers.
// writeA418BootstrapHeader writes the five-word prefix (the packet header and
// the two size/address pairs). The caller appends PM4 words [1, length) and
// then PFP words [1, length), which is the order adreno_ringbuffer.c uses on
// a4xx, and writeA418BootstrapTrailer writes the CP_REG_RMW of CP_RB_WPTR and
// the CP_INTERRUPT that follow. writeA418MeInit is the 18-word CP_ME_INIT
// a3xx_rb_init submits after the bootstrap idles.
// ---------------------------------------------------------------------------

struct A418ColdLoad {
    u32 pm4Version;          // word 1, which is the version KGSL records
    u32 pfpVersion;          // word 5
    u32 pm4Words;
    u32 pfpWords;
    u32 pm4StubStart;        // 1
    u32 pm4StubWords;        // the AHB stub, loaded at pm4StubAddress
    u32 pm4StubAddress;
    u32 pfpStubStart;
    u32 pfpStubWords;
    u32 pfpStubAddress;
    u32 pfpLoopAddress;      // CP_PFP_UCODE_ADDR written before the packet
    u32 pfpLoopInstruction;  // CP_PFP_UCODE_DATA, the one-instruction loop
    u32 meCntl;              // CP_ME_CNTL, 0 clears ME_HALT
    u32 bootstrapHeader;
    u32 pfpPayloadWords;     // words the packet carries, from index 1
    u32 pfpLoadAddress;
    u32 pm4PayloadWords;
    u32 pm4LoadAddress;
    u32 submitBackoff;       // dwords the source subtracts from the write pointer
};

// Accepts the two blobs KGSL would have read. A PM4 image whose length is not
// one dword past a multiple of three, a stub longer than its image, or a
// version word of all ones (a dead window) is refused and `out` is cleared.
bool planA418ColdLoad(const u32 *pm4, u32 pm4Words, const u32 *pfp, u32 pfpWords,
                      A418ColdLoad *out);

// Five words, or 0 when they do not fit. A short buffer is left untouched.
u32 writeA418BootstrapHeader(const A418ColdLoad &load, u32 *out, u32 capacity);

// The six words after the image: CP_REG_RMW then CP_INTERRUPT.
u32 writeA418BootstrapTrailer(const A418ColdLoad &load, u32 *out, u32 capacity);

// a3xx_rb_init's CP_ME_INIT, 18 words. The protected-mode slot is 0x20000000,
// which is the word mainline's a4xx_me_init leaves zero.
u32 writeA418MeInit(u32 *out, u32 capacity);

// CP_RB_BASE holds the ring's address, which the CP requires aligned to the
// ring's own size, and the size has to be a power of two.
bool ringBaseUsable(u32 address, u32 ringBytes);

// A fence is reached when the word the CP wrote has caught up with the value the
// submission asked for. Counters wrap, so the comparison is signed rather than
// `>=`: `last` is reached when the 32-bit difference from `target` is
// non-negative.
bool fenceReached(u32 last, u32 target);

// How many polls a caller may spend waiting for a fence before it calls it lost.
// A submission that never completes has to become an error the caller can
// report, not a wait that ends the thread's turn on the CPU forever: on a phone
// with no console, a hang here is indistinguishable from a dead board.
constexpr u32 kFencePolls = 1000;

// The wait, as a state machine, so it is testable without a GPU: the caller
// reads the fence word and hands the sample in.
enum class FenceWait {
    Pending,   // the CP has not written the value yet; read again
    Complete,  // it has
    TimedOut,  // the poll budget is spent; the submission is lost
};

struct FenceWaiter {
    u32 target;
    u32 polls;
};

void fenceWaitBegin(FenceWaiter *waiter, u32 target);
FenceWait fenceWaitPoll(FenceWaiter *waiter, u32 sample);

} // namespace pm4
} // namespace adreno

#endif // NATIVE_ADRENO418_COMMAND_STREAM_H
