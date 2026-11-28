// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the SAW version. msm_spm_drv_init writes the sequencer
// after that read. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeSaw.h"
#include "BoardConstants.h"
#include "SawCore.h"

using namespace saw;

OSDefineMetaClassAndStructors(NativeSaw, IOService)

extern "C" {
volatile uint32_t native_saw_stage = 0;
volatile uint32_t native_saw_version = 0;
volatile uint32_t native_saw_major = 0;
volatile uint32_t native_saw_minor = 0;
volatile uint32_t native_saw_window_alive = 0;
}

bool NativeSaw::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeSaw: CCI window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeSaw: CCI mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeSaw::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeSaw::observe()
{
    const uint32_t value = readWindow(kRegVersion);
    native_saw_version = value;
    u32 major = 0;
    u32 minor = 0;
    if (!versionFields(value, &major, &minor)) {
        IOLog("NativeSaw: version is all ones. SPM_CTL was not written.\n");
        native_saw_window_alive = 0;
        return false;
    }
    native_saw_window_alive = 1;
    native_saw_major = major;
    native_saw_minor = minor;
    IOLog("NativeSaw: version %08x major %u minor %u known %u\n",
          value, major, minor, versionKnown(major, minor) ? 1u : 0u);
    IOLog("NativeSaw: the sequencer was not written. Q2S was not mapped.\n");
    native_saw_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeSaw::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeSaw: rung 1 (%s) did not complete. SPM_CTL was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeSaw: rung 1 (%s) read the version. SPM_CTL was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeSaw::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeSaw::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
