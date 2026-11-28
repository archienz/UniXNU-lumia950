// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the JPEG version. msm_jpeg_platform_init writes the VBIF
// window after that read. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeJpeg.h"
#include "BoardConstants.h"
#include "JpegCore.h"

using namespace jpeg;

OSDefineMetaClassAndStructors(NativeJpeg, IOService)

extern "C" {
volatile uint32_t native_jpeg_stage = 0;
volatile uint32_t native_jpeg_version = 0;
volatile uint32_t native_jpeg_known = 0;
volatile uint32_t native_jpeg_window_alive = 0;
}

bool NativeJpeg::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeJpeg: codec window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeJpeg: codec mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeJpeg::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeJpeg::observe()
{
    const uint32_t value = readWindow(kRegVersion);
    native_jpeg_version = value;
    u32 version = 0;
    if (!versionWord(value, &version)) {
        IOLog("NativeJpeg: version is all ones. JPEG_RESET was not written.\n");
        native_jpeg_window_alive = 0;
        return false;
    }
    native_jpeg_window_alive = 1;
    native_jpeg_known = versionKnown(version) ? 1u : 0u;
    IOLog("NativeJpeg: version %08x known %u\n", version, native_jpeg_known);
    IOLog("NativeJpeg: JPEG_RESET was not written. VBIF was not mapped.\n");
    native_jpeg_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeJpeg::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeJpeg: rung 1 (%s) did not complete. JPEG_RESET was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeJpeg: rung 1 (%s) read the version. JPEG_RESET was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeJpeg::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeJpeg::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
