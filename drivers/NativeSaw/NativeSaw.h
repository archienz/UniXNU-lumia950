// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_SAW_H
#define NATIVE_SAW_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeSaw: the Lumia 950 CCI SAW, bring-up rung 1.
//
// The version word is offset 0xFD0. This rung reads that word.
// It does not write the control register or the sequence.
class NativeSaw : public IOService {
    OSDeclareDefaultStructors(NativeSaw)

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
