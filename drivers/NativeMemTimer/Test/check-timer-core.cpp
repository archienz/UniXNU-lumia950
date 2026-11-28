// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeMemTimer
//       drivers/NativeMemTimer/Test/check-timer-core.cpp
//       drivers/NativeMemTimer/TimerCore.cpp -o build/check-timer-core
//   ./build/check-timer-core
#include <cstdio>
#include <cstring>

#include "TimerCore.h"

static int checks = 0;
static int failures = 0;

static void expect(bool condition, const char *what)
{
    ++checks;
    if (condition) {
        std::printf("ok   %s\n", what);
    } else {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

int main()
{
    expect(memtimer::registerInWindow(memtimer::kRegCnttidr), "CNTTIDR is inside the window");
    expect(memtimer::kRegCnttidr == 0x08u, "CNTTIDR is offset 0x08");
    expect(memtimer::kRegCnttidr + 4u <= memtimer::kCoreSize, "the window covers CNTTIDR");
    expect(memtimer::kRegCnttidr + 4u > 8u, "an 8-byte window stops on CNTTIDR");
    expect(!memtimer::registerInWindow(memtimer::kCoreSize), "the end of the window is not a register");
    expect(!memtimer::registerInWindow(1u), "an unaligned offset is refused");
    expect(memtimer::kRegCntcr == 0u && memtimer::kRegCntcr != memtimer::kRegCnttidr,
           "CNTCR is offset 0 and is not this read");
    expect(memtimer::kCntcrEnable == 1u, "CNTCR bit 0 enables the counter and this rung does not write it");
    expect(memtimer::registerInWindow(memtimer::kRegCntfid0)
               && memtimer::kRegCntfid0 == 0x20u
               && memtimer::kRegCntfid0 != memtimer::kRegCnttidr,
           "CNTFID0 is offset 0x20 and is not this read");

    expect(memtimer::kReservedMask == 0xCCCCCCCCu, "reserved bits are 2 and 3 of each frame nibble");
    expect(!memtimer::windowAnswers(memtimer::kEmptyRegister), "all ones is an empty window");
    expect(memtimer::windowAnswers(0u), "a zero word has the reserved bits clear");
    expect(!memtimer::windowAnswers(0x4u), "bit 2 is reserved and stops the decode");
    expect(memtimer::implementedFrames(0u) == 0u, "a zero word implements no frame");
    expect(memtimer::virtualFrames(0u) == 0u, "a zero word has no virtual frame");
    expect(memtimer::frameImplemented(0x1u, 0u), "bit 0 is frame 0 implemented");
    expect(!memtimer::frameVirtual(0x1u, 0u), "frame 0 without bit 1 is not virtual");
    expect(memtimer::frameImplemented(0x3u, 0u) && memtimer::frameVirtual(0x3u, 0u),
           "bits 0 and 1 are frame 0 with a virtual timer");
    expect(!memtimer::frameVirtual(0x2u, 0u), "a virtual bit without the implemented bit is not a frame");
    expect(memtimer::implementedFrames(0x1u) == 1u && memtimer::virtualFrames(0x1u) == 0u,
           "one implemented frame and no virtual frame");
    expect(memtimer::implementedFrames(0x3u) == 1u && memtimer::virtualFrames(0x3u) == 1u,
           "one virtual frame");
    expect(memtimer::frameImplemented(0x10000000u, 7u) && memtimer::implementedFrames(0x10000000u) == 1u,
           "bit 28 is frame 7");
    expect(!memtimer::frameImplemented(0x1u, 8u), "frame 8 is outside CNTTIDR");
    expect(!memtimer::frameImplemented(memtimer::kEmptyRegister, 0u), "all ones implements no frame");
    expect(!memtimer::frameVirtual(memtimer::kEmptyRegister, 0u), "all ones has no virtual frame");

    expect(memtimer::kCorePhys == 0xF9020000u && memtimer::kCoreSize == 0x1000u,
           "the control frame is 0xf9020000/0x1000");
    expect(memtimer::kFrame0Phys == 0xF9021000u && memtimer::kFrame0Phys != memtimer::kCorePhys,
           "frame 0 is 0xf9021000 and is not mapped");
    expect(memtimer::kFrame0View == 0xF9022000u && memtimer::kFrame0View != memtimer::kCorePhys,
           "the second view is 0xf9022000 and is not mapped");
    expect(memtimer::kClockHz == 19200000u,
           "the device tree clock is 19200000 and this rung does not write it");
    expect(std::strcmp(memtimer::kCompatible, "arm,armv7-timer-mem") == 0,
           "the match string is arm,armv7-timer-mem");
    expect(memtimer::kWrittenRung == memtimer::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
