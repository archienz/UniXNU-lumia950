// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the NDP revision word. bam_init writes CTRL and the
// override threshold after that read. This rung does none of those writes.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeUsbBam.h"
#include "BoardConstants.h"
#include "UsbBamCore.h"

using namespace usbbam;

OSDefineMetaClassAndStructors(NativeUsbBam, IOService)

extern "C" {
volatile uint32_t native_usb_bam_stage = 0;
volatile uint32_t native_usb_bam_revision = 0;
volatile uint32_t native_usb_bam_window_alive = 0;
}

bool NativeUsbBam::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeUsbBam: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeUsbBam: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeUsbBam::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeUsbBam::observe()
{
    const uint32_t word = readWindow(kRegRevision);
    native_usb_bam_revision = word;
    if (!windowAnswers(word)) {
        IOLog("NativeUsbBam: revision is all ones. CTRL was not written.\n");
        native_usb_bam_window_alive = 0;
        return false;
    }
    native_usb_bam_window_alive = 1;
    if (!revisionAccepted(word)) {
        IOLog("NativeUsbBam: revision %08x is outside 2..0x2f. CTRL was not written.\n",
              word);
        return false;
    }
    IOLog("NativeUsbBam: revision %08x field %02x\n", word, revisionField(word));
    IOLog("NativeUsbBam: CTRL was not written. The override threshold was not written.\n");
    native_usb_bam_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeUsbBam::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeUsbBam: rung 1 (%s) did not complete. CTRL was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeUsbBam: rung 1 (%s) read the revision. CTRL was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeUsbBam::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeUsbBam::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
