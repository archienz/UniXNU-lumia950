// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the version word. ipa_init_hw writes the soft reset and
// COMP_CFG, and ipa_init enables the clock, before that read. This rung
// does none of those writes.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeIpa.h"
#include "BoardConstants.h"
#include "IpaCore.h"

using namespace ipa;

OSDefineMetaClassAndStructors(NativeIpa, IOService)

extern "C" {
volatile uint32_t native_ipa_stage = 0;
volatile uint32_t native_ipa_version = 0;
volatile uint32_t native_ipa_window_alive = 0;
}

bool NativeIpa::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeIpa: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeIpa: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeIpa::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeIpa::observe()
{
    const uint32_t version = readWindow(kRegVersion);
    native_ipa_version = version;
    if (!windowAnswers(version)) {
        IOLog("NativeIpa: version is all ones. The window was not read further.\n");
        native_ipa_window_alive = 0;
        return false;
    }
    native_ipa_window_alive = 1;
    if (!registerAccess(version)) {
        IOLog("NativeIpa: version is zero. The soft reset was not written.\n");
        return false;
    }
    IOLog("NativeIpa: version %08x\n", version);
    IOLog("NativeIpa: the clock was not enabled. The soft reset was not written.\n");
    native_ipa_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeIpa::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeIpa: rung 1 (%s) did not complete. The soft reset was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeIpa: rung 1 (%s) read the version. The soft reset was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeIpa::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeIpa::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
