// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_UART_H
#define NATIVE_UART_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// Maps the BLSP1 UART and, when the status word answers and TX is ready,
// stores the transmitter-enable word and one byte.
class NativeUart : public IOService {
    OSDeclareDefaultStructors(NativeUart)

public:
    bool start(IOService *provider) override;
    void stop(IOService *provider) override;
    void free() override;

private:
    bool mapWindow();
    uint32_t readStatus() const;
    bool sendProbe();

    IOMemoryMap *uartMap = nullptr;
    volatile uint32_t *uart = nullptr;
};

#endif
