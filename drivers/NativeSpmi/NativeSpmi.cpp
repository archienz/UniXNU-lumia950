// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads PMIC_ARB_VERSION. Reaching the fuel gauge needs an SPMI
// command, and this rung does not write one.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeSpmi.h"
#include "BoardConstants.h"
#include "SpmiCore.h"

using namespace spmi;

OSDefineMetaClassAndStructors(NativeSpmi, IOService)

extern "C" {
volatile uint32_t native_spmi_stage = 0;
volatile uint32_t native_spmi_version = 0;
volatile uint32_t native_spmi_window_alive = 0;
}

bool NativeSpmi::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeSpmi: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeSpmi: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeSpmi::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeSpmi::observe()
{
    const uint32_t version = readWindow(kRegVersion);
    native_spmi_version = version;
    if (!windowAnswers(version)) {
        IOLog("NativeSpmi: version is all ones. The window was not read further.\n");
        native_spmi_window_alive = 0;
        return false;
    }
    native_spmi_window_alive = 1;
    IOLog("NativeSpmi: version %08x arbiter %s\n",
          version, arbiterIsV2(version) ? "v2" : "v1");
    IOLog("NativeSpmi: PMI8994 slave %u fuel gauge peripheral 0x%x "
          "was not read. No SPMI command was written.\n",
          kPmiSid, kFgSocPeriph);
    native_spmi_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeSpmi::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeSpmi: rung 1 (%s) did not complete. No command was written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeSpmi: rung 1 (%s) read the arbiter version. The fuel gauge was not read.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeSpmi::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeSpmi::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
