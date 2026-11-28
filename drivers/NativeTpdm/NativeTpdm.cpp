// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads PIDR0. tpdm_probe writes LAR and TPDM_CMB_CR on a later
// enable path. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeTpdm.h"
#include "BoardConstants.h"
#include "TpdmCore.h"

using namespace tpdm;

OSDefineMetaClassAndStructors(NativeTpdm, IOService)

extern "C" {
volatile uint32_t native_tpdm_stage = 0;
volatile uint32_t native_tpdm_pidr = 0;
volatile uint32_t native_tpdm_datasets = 0;
volatile uint32_t native_tpdm_window_alive = 0;
}

bool NativeTpdm::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeTpdm: TPDM window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeTpdm: TPDM mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeTpdm::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeTpdm::observe()
{
    const uint32_t pidr = readWindow(kRegPidr0);
    native_tpdm_pidr = pidr;
    u32 mask = 0;
    if (!datasets(pidr, &mask)) {
        IOLog("NativeTpdm: PIDR0 is all ones. CMB_CR was not written.\n");
        native_tpdm_window_alive = 0;
        return false;
    }
    native_tpdm_window_alive = 1;
    native_tpdm_datasets = mask;
    IOLog("NativeTpdm: pidr0 %08x datasets %08x\n", pidr, mask);
    IOLog("NativeTpdm: the clock was not enabled. LAR was not written.\n");
    native_tpdm_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeTpdm::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeTpdm: rung 1 (%s) did not complete. CMB_CR was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeTpdm: rung 1 (%s) read PIDR0. CMB_CR was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeTpdm::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeTpdm::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
