// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads the QUP the talkman touch node sits on. The Synaptics device
// is at I2C address 0x4b. Reaching it needs a transfer, and this rung does
// not start one.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeRmi4.h"
#include "BoardConstants.h"
#include "RmiCore.h"

using namespace rmi;

OSDefineMetaClassAndStructors(NativeRmi4, IOService)

extern "C" {
volatile uint32_t native_rmi4_stage = 0;
volatile uint32_t native_rmi4_version = 0;
volatile uint32_t native_rmi4_config = 0;
volatile uint32_t native_rmi4_state = 0;
volatile uint32_t native_rmi4_i2c_status = 0;
volatile uint32_t native_rmi4_window_alive = 0;
}

bool NativeRmi4::mapWindow(IOService *provider)
{
    qupMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!qupMap) {
        IOLog("NativeRmi4: QUP window did not map\n");
        return false;
    }
    qup = reinterpret_cast<volatile uint8_t *>(qupMap->getVirtualAddress());
    if (!qup) {
        IOLog("NativeRmi4: QUP mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeRmi4::readWindow(uint32_t offset) const
{
    if (!qup || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(qup) + offset, sizeof value);
    return value;
}

bool NativeRmi4::observe()
{
    const uint32_t version = readWindow(kRegQupHwVersion);
    native_rmi4_version = version;
    if (!windowAnswers(version)) {
        IOLog("NativeRmi4: QUP version is all ones. The window was not read further.\n");
        native_rmi4_window_alive = 0;
        return false;
    }
    native_rmi4_window_alive = 1;

    const uint32_t config = readWindow(kRegQupConfig);
    const uint32_t state = readWindow(kRegQupState);
    const uint32_t status = readWindow(kRegQupI2cStatus);
    native_rmi4_config = config;
    native_rmi4_state = state;
    native_rmi4_i2c_status = status;

    IOLog("NativeRmi4: version %08x config %08x mini-core %s state %s (%s) "
          "status %08x bus %s master %s error %s\n",
          version, config,
          miniCoreIsI2c(config) ? "i2c" : "not i2c",
          qupStateName(qupState(state)),
          stateValid(state) ? "valid" : "not valid",
          status,
          busActive(status) ? "active" : "inactive",
          busMaster(status) ? "master" : "not master",
          statusError(status) ? "set" : "clear");
    IOLog("NativeRmi4: synaptics,rmi4 address 0x4b reset gpio %u irq gpio %u "
          "was not read. No transfer was started.\n",
          kTouchResetGpio, kTouchIrqGpio);
    native_rmi4_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeRmi4::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativeRmi4: rung 1 (%s) did not complete. No transfer was started.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeRmi4: rung 1 (%s) read the QUP. The RMI4 device was not read.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeRmi4::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeRmi4::free()
{
    if (qupMap) {
        qupMap->release();
        qupMap = nullptr;
        qup = nullptr;
    }
    IOService::free();
}
