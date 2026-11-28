// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the QUP. The TAS2552 is at I2C address 0x40 and stays
// silent while PM8994 GPIO 12 is low. This rung does not start a
// transfer and does not raise that GPIO.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeSpeakerBus.h"
#include "BoardConstants.h"
#include "SpeakerCore.h"

using namespace speaker;

OSDefineMetaClassAndStructors(NativeSpeakerBus, IOService)

extern "C" {
volatile uint32_t native_speaker_bus_stage = 0;
volatile uint32_t native_speaker_bus_version = 0;
volatile uint32_t native_speaker_bus_window_alive = 0;
}

bool NativeSpeakerBus::mapWindow(IOService *provider)
{
    qupMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!qupMap) {
        IOLog("NativeSpeakerBus: QUP window did not map\n");
        return false;
    }
    qup = reinterpret_cast<volatile uint8_t *>(qupMap->getVirtualAddress());
    if (!qup) {
        IOLog("NativeSpeakerBus: QUP mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeSpeakerBus::readWindow(uint32_t offset) const
{
    if (!qup || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(qup) + offset, sizeof value);
    return value;
}

bool NativeSpeakerBus::observe()
{
    const uint32_t version = readWindow(kRegQupHwVersion);
    native_speaker_bus_version = version;
    if (!windowAnswers(version)) {
        IOLog("NativeSpeakerBus: QUP version is all ones. The window was not read further.\n");
        native_speaker_bus_window_alive = 0;
        return false;
    }
    native_speaker_bus_window_alive = 1;
    const uint32_t config = readWindow(kRegQupConfig);
    const uint32_t state = readWindow(kRegQupState);
    const uint32_t status = readWindow(kRegQupI2cStatus);
    IOLog("NativeSpeakerBus: version %08x config %08x mini-core %s state %08x status %08x\n",
          version, config, miniCoreIsI2c(config) ? "i2c" : "not i2c", state, status);
    IOLog("NativeSpeakerBus: ti,tas2552 address 0x40 was not read. "
          "The enable stayed low. No transfer was started.\n");
    native_speaker_bus_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeSpeakerBus::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeSpeakerBus: rung 1 (%s) did not complete. No transfer was started.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeSpeakerBus: rung 1 (%s) read the QUP. No transfer was started.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeSpeakerBus::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeSpeakerBus::free()
{
    if (qupMap) {
        qupMap->release();
        qupMap = nullptr;
        qup = nullptr;
    }
    IOService::free();
}
