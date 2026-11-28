// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the CCI version. msm_cci_init writes the reset command
// after that read. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeCci.h"
#include "BoardConstants.h"
#include "CciCore.h"

using namespace cci;

OSDefineMetaClassAndStructors(NativeCci, IOService)

extern "C" {
volatile uint32_t native_cci_stage = 0;
volatile uint32_t native_cci_version = 0;
volatile uint32_t native_cci_newer = 0;
volatile uint32_t native_cci_window_alive = 0;
}

bool NativeCci::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeCci: window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeCci: mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeCci::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeCci::observe()
{
    const uint32_t value = readWindow(kRegVersion);
    native_cci_version = value;
    u32 version = 0;
    if (!versionWord(value, &version)) {
        IOLog("NativeCci: version is all ones. CCI_RESET_CMD was not written.\n");
        native_cci_window_alive = 0;
        return false;
    }
    native_cci_window_alive = 1;
    native_cci_newer = newerGeneration(version) ? 1u : 0u;
    IOLog("NativeCci: version %08x newer %u\n", version, native_cci_newer);
    IOLog("NativeCci: clocks were not enabled. GPIOs were not toggled. "
          "CCI_RESET_CMD was not written.\n");
    native_cci_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeCci::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeCci: rung 1 (%s) did not complete. CCI_RESET_CMD was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeCci: rung 1 (%s) read the version. CCI_RESET_CMD was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeCci::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeCci::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
