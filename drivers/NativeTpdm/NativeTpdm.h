// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_TPDM_H
#define NATIVE_TPDM_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeTpdm: the Lumia 950 CoreSight TPDM, bring-up rung 1.
//
// PIDR0 is offset 0xFE0. This rung reads that word.
// It does not write the lock or the CMB control register.
class NativeTpdm : public IOService {
    OSDeclareDefaultStructors(NativeTpdm)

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
