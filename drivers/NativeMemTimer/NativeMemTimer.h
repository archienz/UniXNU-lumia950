// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_MEM_TIMER_H
#define NATIVE_MEM_TIMER_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeMemTimer: the Lumia 950 memory-mapped timer, bring-up rung 1.
//
// CNTTIDR is offset 0x08 of the control frame. This rung reads that word.
// It does not write CNTCR.
class NativeMemTimer : public IOService {
    OSDeclareDefaultStructors(NativeMemTimer)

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
