// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the NDP revision word. bam_init writes CTRL and the
// summing threshold after that read. This rung does none of those writes.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeBlspBam.h"
#include "BoardConstants.h"
#include "BamCore.h"

using namespace blspbam;

OSDefineMetaClassAndStructors(NativeBlspBam, IOService)

extern "C" {
volatile uint32_t native_blsp_bam_stage = 0;
volatile uint32_t native_blsp_bam_revision = 0;
volatile uint32_t native_blsp_bam_window_alive = 0;
}

bool NativeBlspBam::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativeBlspBam: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativeBlspBam: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeBlspBam::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativeBlspBam::observe()
{
    const uint32_t word = readWindow(kRegRevision);
    native_blsp_bam_revision = word;
    if (!windowAnswers(word)) {
        IOLog("NativeBlspBam: revision is all ones. CTRL was not written.\n");
        native_blsp_bam_window_alive = 0;
        return false;
    }
    native_blsp_bam_window_alive = 1;
    if (!revisionAccepted(word)) {
        IOLog("NativeBlspBam: revision %08x is outside 2..0x2f. CTRL was not written.\n",
              word);
        return false;
    }
    IOLog("NativeBlspBam: revision %08x field %02x\n", word, revisionField(word));
    IOLog("NativeBlspBam: CTRL was not written. The summing threshold was not written.\n");
    native_blsp_bam_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeBlspBam::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeBlspBam: rung 1 (%s) did not complete. CTRL was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeBlspBam: rung 1 (%s) read the revision. CTRL was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeBlspBam::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeBlspBam::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
