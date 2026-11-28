// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_TMC_H
#define NATIVE_TMC_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeTmc: the Lumia 950 CoreSight ETF, bring-up rung 1.
//
// DEVID is offset 0xFC8. This rung reads that word.
// It does not write the lock or the control register.
class NativeTmc : public IOService {
    OSDeclareDefaultStructors(NativeTmc)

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
