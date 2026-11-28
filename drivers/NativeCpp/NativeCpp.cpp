// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the CPP hardware version. cpp_init_hardware writes the VBIF
// window after that read. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeCpp.h"
#include "BoardConstants.h"
#include "CppCore.h"

using namespace cpp;

OSDefineMetaClassAndStructors(NativeCpp, IOService)

extern "C" {
volatile uint32_t native_cpp_stage = 0;
volatile uint32_t native_cpp_version = 0;
volatile uint32_t native_cpp_known = 0;
volatile uint32_t native_cpp_window_alive = 0;
}

bool NativeCpp::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(kHwIndex, 0);
    if (!coreMap) {
        IOLog("NativeCpp: hardware window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeCpp: hardware mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeCpp::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeCpp::observe()
{
    const uint32_t value = readWindow(kRegVersion);
    native_cpp_version = value;
    u32 version = 0;
    if (!versionWord(value, &version)) {
        IOLog("NativeCpp: version is all ones. VBIF was not written.\n");
        native_cpp_window_alive = 0;
        return false;
    }
    native_cpp_window_alive = 1;
    native_cpp_known = versionKnown(version) ? 1u : 0u;
    IOLog("NativeCpp: version %08x known %u\n", version, native_cpp_known);
    IOLog("NativeCpp: VBIF was not mapped. The micro window was not written.\n");
    native_cpp_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeCpp::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeCpp: rung 1 (%s) did not complete. VBIF was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeCpp: rung 1 (%s) read the version. VBIF was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeCpp::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeCpp::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
