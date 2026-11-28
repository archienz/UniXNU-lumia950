// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads GSNPSID. The Linux core init resets the controller on the
// next line. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeDwc3.h"
#include "BoardConstants.h"
#include "DwcCore.h"

using namespace dwc3;

OSDefineMetaClassAndStructors(NativeDwc3, IOService)

extern "C" {
volatile uint32_t native_dwc3_stage = 0;
volatile uint32_t native_dwc3_gsnpsid = 0;
volatile uint32_t native_dwc3_window_alive = 0;
}

bool NativeDwc3::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeDwc3: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeDwc3: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeDwc3::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeDwc3::observe()
{
    const uint32_t id = readWindow(kRegGsnpsid);
    native_dwc3_gsnpsid = id;
    if (!windowAnswers(id)) {
        IOLog("NativeDwc3: GSNPSID is all ones. The window was not read further.\n");
        native_dwc3_window_alive = 0;
        return false;
    }
    native_dwc3_window_alive = 1;
    uint32_t revision = 0;
    if (!revisionOf(id, revision)) {
        IOLog("NativeDwc3: GSNPSID %08x is not the Synopsys ID. No reset was written.\n", id);
        return false;
    }
    IOLog("NativeDwc3: GSNPSID %08x revision %04x\n", id, revision);
    IOLog("NativeDwc3: maximum speed %s was not programmed. "
          "VBUS was not set. No core reset was written.\n",
          kMaximumSpeed);
    native_dwc3_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeDwc3::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeDwc3: rung 1 (%s) did not complete. No reset was written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeDwc3: rung 1 (%s) read GSNPSID. The core was not reset.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeDwc3::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeDwc3::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
