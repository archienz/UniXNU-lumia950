// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_SLIM_H
#define NATIVE_SLIM_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeSlim: the Lumia 950 SLIMbus satellite controller, bring-up rung 1.
//
// The slimbus_physical window holds the version word at offset 0. This
// rung reads that word. It does not read NGD_STATUS and it does not write
// NGD_CFG.
class NativeSlim : public IOService {
    OSDeclareDefaultStructors(NativeSlim)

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
