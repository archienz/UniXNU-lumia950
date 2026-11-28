// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_PRNG_H
#define NATIVE_PRNG_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativePrng: the Lumia 950 PRNG, bring-up rung 1.
//
// PRNG_CONFIG is offset 0x104. This rung reads that word.
// It does not write the enable bit.
class NativePrng : public IOService {
    OSDeclareDefaultStructors(NativePrng)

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
