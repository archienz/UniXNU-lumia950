// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads CNTTIDR. arch_timer_mem_init reads that word before it
// maps a timer frame. A later path can write CNTCR and the frame
// control registers. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeMemTimer.h"
#include "BoardConstants.h"
#include "TimerCore.h"

using namespace memtimer;

OSDefineMetaClassAndStructors(NativeMemTimer, IOService)

extern "C" {
volatile uint32_t native_mem_timer_stage = 0;
volatile uint32_t native_mem_timer_cnttidr = 0;
volatile uint32_t native_mem_timer_frames = 0;
volatile uint32_t native_mem_timer_virtual = 0;
volatile uint32_t native_mem_timer_window_alive = 0;
}

bool NativeMemTimer::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeMemTimer: control frame did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeMemTimer: control mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeMemTimer::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeMemTimer::observe()
{
    const uint32_t id = readWindow(kRegCnttidr);
    native_mem_timer_cnttidr = id;
    if (!windowAnswers(id)) {
        IOLog("NativeMemTimer: CNTTIDR %08x has a reserved bit set. CNTCR was not written.\n", id);
        native_mem_timer_window_alive = 0;
        return false;
    }
    native_mem_timer_window_alive = 1;
    native_mem_timer_frames = implementedFrames(id);
    native_mem_timer_virtual = virtualFrames(id);
    IOLog("NativeMemTimer: CNTTIDR %08x frames %u virtual %u\n",
          id, native_mem_timer_frames, native_mem_timer_virtual);
    IOLog("NativeMemTimer: CNTCR was not written. The timer frames were not mapped.\n");
    native_mem_timer_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeMemTimer::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeMemTimer: rung 1 (%s) did not complete. CNTCR was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeMemTimer: rung 1 (%s) read CNTTIDR. CNTCR was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeMemTimer::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeMemTimer::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
