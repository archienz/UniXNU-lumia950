// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <stdint.h>

#include <IOKit/IOLib.h>
#include <libkern/libkern.h>

#include "GopCore.h"
#include "NativeGop.h"

OSDefineMetaClassAndStructors(NativeGop, IOService)

extern "C" {
volatile uint32_t native_gop_painted = 0;
uintptr_t ml_io_map(uintptr_t phys, uintptr_t size);
uintptr_t ml_static_ptovirt(uintptr_t phys);
}

// The Info.plist never enters the prelinked kernel, so IOKit does not call
// start(). This runs with the other kernel constructors instead.
static bool paintMapped(uintptr_t phys)
{
    if (native_gop_painted) {
        return true;
    }
    uintptr_t virtualAddress = ml_io_map(phys, gop::frameBytes());
    if (virtualAddress == 0) {
        virtualAddress = ml_static_ptovirt(phys);
    }
    if (virtualAddress == 0) {
        return false;
    }
    if (!gop::paintRows(reinterpret_cast<volatile gop::u32 *>(virtualAddress),
                        gop::frameBytes(), gop::kStride, gop::kWidth,
                        gop::kHeight, gop::kGreen)) {
        return false;
    }
    native_gop_painted = 1;
    return true;
}

__attribute__((constructor(65535))) static void paintWhenTheKernelStarts()
{
    paintMapped(gop::kFramePhys);
}

bool NativeGop::mapFrame()
{
    IOMemoryDescriptor *memory = IOMemoryDescriptor::withPhysicalAddress(
        gop::kFramePhys, gop::frameBytes(), kIODirectionInOut);
    if (!memory) {
        IOLog("NativeGop: framebuffer was not created\n");
        return false;
    }
    frameMap = memory->map(kIOMapAnywhere | kIOMapInhibitCache);
    memory->release();
    if (!frameMap) {
        IOLog("NativeGop: framebuffer did not map\n");
        return false;
    }
    frame = reinterpret_cast<volatile gop::u32 *>(frameMap->getVirtualAddress());
    if (!frame) {
        IOLog("NativeGop: mapping returned no virtual address\n");
        return false;
    }
    return true;
}

bool NativeGop::paint()
{
    if (!gop::paintRows(frame, gop::frameBytes(), gop::kStride, gop::kWidth,
                        gop::kHeight, gop::kGreen)) {
        native_gop_painted = 0;
        IOLog("NativeGop: the measured frame was not painted\n");
        return false;
    }
    native_gop_painted = 1;
    IOLog("NativeGop: painted %u by %u at %08x\n", gop::kWidth, gop::kHeight, gop::kFramePhys);
    return true;
}

bool NativeGop::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (paintMapped(gop::kFramePhys)) { return true; }
    if (!mapFrame()) { return false; }
    return paint();
}

void NativeGop::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeGop::free()
{
    if (frameMap) {
        frameMap->release();
        frameMap = nullptr;
        frame = nullptr;
    }
    IOService::free();
}
