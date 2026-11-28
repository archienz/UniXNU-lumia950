// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_DWC3_H
#define NATIVE_DWC3_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeDwc3: the Lumia 950 USB controller, bring-up rung 1.
//
// The device-tree window holds GSNPSID at offset 0xc120. This rung reads
// that word. It does not reset the core, and it does not write the PHY.
class NativeDwc3 : public IOService {
    OSDeclareDefaultStructors(NativeDwc3)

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
