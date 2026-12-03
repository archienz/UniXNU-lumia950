// SPDX-License-Identifier: BSD-2-Clause-Patent
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>

#include "NativeUart.h"
#include "UartCore.h"

using namespace uart;

OSDefineMetaClassAndStructors(NativeUart, IOService)

extern "C" {
volatile uint32_t native_uart_status = 0;
volatile uint32_t native_uart_sent = 0;
}

bool NativeUart::mapWindow()
{
    IOMemoryDescriptor *memory = IOMemoryDescriptor::withPhysicalAddress(
        kBlsp1UartPhys, kUartSize, kIODirectionInOut);
    if (!memory) {
        IOLog("NativeUart: physical window was not created\n");
        return false;
    }
    uartMap = memory->map(kIOMapAnywhere | kIOMapInhibitCache);
    memory->release();
    if (!uartMap) {
        IOLog("NativeUart: window did not map\n");
        return false;
    }
    uart = reinterpret_cast<volatile uint32_t *>(uartMap->getVirtualAddress());
    if (!uart) {
        IOLog("NativeUart: mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativeUart::readStatus() const
{
    if (!uart) {
        return 0xffffffffu;
    }
    return uart[kRegStatus / 4u];
}

bool NativeUart::sendProbe()
{
    const uint32_t status = readStatus();
    native_uart_status = status;
    if (!windowAnswers(status)) {
        IOLog("NativeUart: status is all ones. Nothing was stored.\n");
        return false;
    }
    if (!storeCommand(uart)) {
        IOLog("NativeUart: command word was not stored\n");
        return false;
    }
    if (!storeByte(uart, status, 0x4cu)) {
        IOLog("NativeUart: status %08x TX not ready. The byte was not stored.\n", status);
        native_uart_sent = 0;
        return true;
    }
    native_uart_sent = 1;
    IOLog("NativeUart: stored L after status %08x\n", status);
    return true;
}

bool NativeUart::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow()) { return false; }
    return sendProbe();
}

void NativeUart::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeUart::free()
{
    if (uartMap) {
        uartMap->release();
        uartMap = nullptr;
        uart = nullptr;
    }
    IOService::free();
}
