// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads DEVID. tmc_probe writes LAR and TMC_CTL on a later enable
// path. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeTmc.h"
#include "BoardConstants.h"
#include "TmcCore.h"

using namespace tmc;

OSDefineMetaClassAndStructors(NativeTmc, IOService)

extern "C" {
volatile uint32_t native_tmc_stage = 0;
volatile uint32_t native_tmc_devid = 0;
volatile uint32_t native_tmc_config_type = 0;
volatile uint32_t native_tmc_window_alive = 0;
}

bool NativeTmc::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeTmc: ETF window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeTmc: ETF mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeTmc::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeTmc::observe()
{
    const uint32_t devid = readWindow(kRegDevid);
    native_tmc_devid = devid;
    u32 type = 0;
    if (!configType(devid, &type)) {
        IOLog("NativeTmc: DEVID is all ones. CTL was not written.\n");
        native_tmc_window_alive = 0;
        return false;
    }
    native_tmc_window_alive = 1;
    native_tmc_config_type = type;
    IOLog("NativeTmc: devid %08x config type %u\n", devid, type);
    IOLog("NativeTmc: the clock was not enabled. LAR was not written.\n");
    native_tmc_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeTmc::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeTmc: rung 1 (%s) did not complete. CTL was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeTmc: rung 1 (%s) read DEVID. CTL was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeTmc::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeTmc::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
