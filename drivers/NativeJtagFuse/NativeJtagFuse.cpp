// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the two v1 fuse words. The Linux driver does not write
// them. This rung does not enable JTAG.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeJtagFuse.h"
#include "BoardConstants.h"
#include "FuseCore.h"

using namespace jtagfuse;

OSDefineMetaClassAndStructors(NativeJtagFuse, IOService)

extern "C" {
volatile uint32_t native_jtag_fuse_stage = 0;
volatile uint32_t native_jtag_fuse_config0 = 0;
volatile uint32_t native_jtag_fuse_config1 = 0;
volatile uint32_t native_jtag_fuse_disabled = 0;
volatile uint32_t native_jtag_fuse_window_alive = 0;
}

bool NativeJtagFuse::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeJtagFuse: fuse window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeJtagFuse: fuse mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeJtagFuse::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeJtagFuse::observe()
{
    const uint32_t config0 = readWindow(kRegConfig0);
    const uint32_t config1 = readWindow(kRegConfig1);
    native_jtag_fuse_config0 = config0;
    native_jtag_fuse_config1 = config1;
    bool disabled = false;
    if (!appsDebugDisabled(config0, config1, &disabled)) {
        IOLog("NativeJtagFuse: a fuse word is all ones. The fuse was not written.\n");
        native_jtag_fuse_window_alive = 0;
        return false;
    }
    native_jtag_fuse_window_alive = 1;
    native_jtag_fuse_disabled = disabled ? 1u : 0u;
    IOLog("NativeJtagFuse: config0 %08x config1 %08x disabled %u\n",
          config0, config1, native_jtag_fuse_disabled);
    IOLog("NativeJtagFuse: the fuse was not written. JTAG was not enabled.\n");
    native_jtag_fuse_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeJtagFuse::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeJtagFuse: rung 1 (%s) did not complete. The fuse was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeJtagFuse: rung 1 (%s) read the fuse. JTAG was not enabled.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeJtagFuse::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeJtagFuse::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
