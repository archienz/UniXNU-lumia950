// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the version. qce_open enables the clock before that read
// and programs the BAM after it. This rung does neither.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeQce.h"
#include "BoardConstants.h"
#include "QceCore.h"

using namespace qce;

OSDefineMetaClassAndStructors(NativeQce, IOService)

extern "C" {
volatile uint32_t native_qce_stage = 0;
volatile uint32_t native_qce_version = 0;
volatile uint32_t native_qce_engines = 0;
volatile uint32_t native_qce_window_alive = 0;
}

bool NativeQce::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeQce: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeQce: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeQce::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeQce::observe()
{
    const uint32_t version = readWindow(kRegVersion);
    native_qce_version = version;
    if (!windowAnswers(version)) {
        IOLog("NativeQce: version is all ones. The window was not read further.\n");
        native_qce_window_alive = 0;
        return false;
    }
    native_qce_window_alive = 1;
    uint32_t major = 0;
    uint32_t minor = 0;
    uint32_t step = 0;
    if (!revisionOf(version, major, minor, step)) {
        IOLog("NativeQce: version %08x is not crypto 5. No GOPROC was written.\n", version);
        return false;
    }
    const uint32_t engines = readWindow(kRegEngines);
    native_qce_engines = engines;
    IOLog("NativeQce: version %08x major %u minor %u step %u\n",
          version, major, minor, step);
    if (!windowAnswers(engines)) {
        IOLog("NativeQce: engines register is all ones.\n");
    } else {
        IOLog("NativeQce: engines %08x\n", engines);
    }
    IOLog("NativeQce: the clock was not enabled. GOPROC was not written. "
          "The BAM was not programmed.\n");
    native_qce_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeQce::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeQce: rung 1 (%s) did not complete. No GOPROC was written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeQce: rung 1 (%s) read the version. The clock was not enabled.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeQce::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeQce::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
