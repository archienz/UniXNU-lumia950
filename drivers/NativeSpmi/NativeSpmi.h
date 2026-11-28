// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_SPMI_H
#define NATIVE_SPMI_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeSpmi: the Lumia 950 PMIC arbiter, bring-up rung 1.
//
// The core window holds PMIC_ARB_VERSION at offset 0. This rung reads that
// word. It does not write a command, and it does not read the PMI8994 fuel
// gauge.
class NativeSpmi : public IOService {
    OSDeclareDefaultStructors(NativeSpmi)

public:
    bool start(IOService *provider) override;
    void stop(IOService *provider) override;
    void free() override;

private:
    bool mapWindow(IOService *provider);
    uint32_t readWindow(uint32_t offset) const;
    bool observe();

    IOMemoryMap *coreMap = nullptr;
    volatile uint8_t *core = nullptr;
};

#endif
