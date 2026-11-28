// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_CPP_H
#define NATIVE_CPP_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeCpp: the Lumia 950 camera post-processor, bring-up rung 1.
//
// The version word is offset 0 of the cpp_hw window. This rung reads that
// word. It does not write the VBIF window or the micro window.
class NativeCpp : public IOService {
    OSDeclareDefaultStructors(NativeCpp)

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
