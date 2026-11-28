// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the version. msm_csid_init enables the clock before that
// read and msm_csid_reset writes the reset command after it. This rung
// does neither.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeCsid.h"
#include "BoardConstants.h"
#include "CsidCore.h"

using namespace csid;

OSDefineMetaClassAndStructors(NativeCsid, IOService)

extern "C" {
volatile uint32_t native_csid_stage = 0;
volatile uint32_t native_csid_version = 0;
volatile uint32_t native_csid_window_alive = 0;
}

bool NativeCsid::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeCsid: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeCsid: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeCsid::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeCsid::observe()
{
    const uint32_t version = readWindow(kRegVersion);
    native_csid_version = version;
    if (!windowAnswers(version)) {
        IOLog("NativeCsid: version is all ones. The window was not read further.\n");
        native_csid_window_alive = 0;
        return false;
    }
    native_csid_window_alive = 1;
    if (!csid31(version)) {
        IOLog("NativeCsid: version %08x is not CSID 3.1. The reset was not written.\n",
              version);
        return false;
    }
    IOLog("NativeCsid: version %08x\n", version);
    IOLog("NativeCsid: the clock was not enabled. The reset was not written. "
          "The sensor was not read.\n");
    native_csid_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeCsid::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeCsid: rung 1 (%s) did not complete. The reset was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeCsid: rung 1 (%s) read the version. The reset was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeCsid::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeCsid::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
