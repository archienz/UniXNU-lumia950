// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_CSID_H
#define NATIVE_CSID_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeCsid: the Lumia 950 CSI decoder, bring-up rung 1.
//
// CSID0 holds the hardware version at offset 0. This rung reads that
// word. It does not write the reset command.
class NativeCsid : public IOService {
    OSDeclareDefaultStructors(NativeCsid)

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
