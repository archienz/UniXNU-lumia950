// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the version word. ngd_slim_power_up reads NGD_STATUS after
// that word and then writes NGD_CFG. This rung does neither.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeSlim.h"
#include "BoardConstants.h"
#include "SlimCore.h"

using namespace slim;

OSDefineMetaClassAndStructors(NativeSlim, IOService)

extern "C" {
volatile uint32_t native_slim_stage = 0;
volatile uint32_t native_slim_version = 0;
volatile uint32_t native_slim_generation = 0;
volatile uint32_t native_slim_window_alive = 0;
}

bool NativeSlim::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeSlim: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeSlim: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeSlim::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeSlim::observe()
{
    const uint32_t word = readWindow(kRegVersion);
    native_slim_version = word;
    if (!windowAnswers(word)) {
        IOLog("NativeSlim: version is all ones. The window was not read further.\n");
        native_slim_window_alive = 0;
        return false;
    }
    native_slim_window_alive = 1;
    uint32_t generation = 0;
    if (!generationOf(word, generation)) {
        IOLog("NativeSlim: version %08x has a zero high half. NGD_CFG was not written.\n",
              word);
        return false;
    }
    native_slim_generation = generation;
    IOLog("NativeSlim: version %08x generation %u\n", word, generation);
    IOLog("NativeSlim: NGD_STATUS was not read. NGD_CFG was not written. "
          "The BAM was not programmed. The codec reset was not toggled. "
          "The loudspeaker was not addressed.\n");
    native_slim_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeSlim::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeSlim: rung 1 (%s) did not complete. NGD_CFG was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeSlim: rung 1 (%s) read the version. NGD_CFG was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeSlim::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeSlim::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
