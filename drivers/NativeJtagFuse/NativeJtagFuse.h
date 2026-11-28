// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_JTAG_FUSE_H
#define NATIVE_JTAG_FUSE_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeJtagFuse: the Lumia 950 JTAG fuse, bring-up rung 1.
//
// OEM_CONFIG0 is offset 0 and OEM_CONFIG1 is offset 4.
// This rung reads those words. It does not write them.
class NativeJtagFuse : public IOService {
    OSDeclareDefaultStructors(NativeJtagFuse)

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
