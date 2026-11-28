// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_USB_BAM_H
#define NATIVE_USB_BAM_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeUsbBam: the Lumia 950 USB BAM, bring-up rung 1.
//
// The NDP revision word is offset 0x4. This rung reads that word.
// It does not write CTRL. The DBM and the DWC3 core are different windows.
class NativeUsbBam : public IOService {
    OSDeclareDefaultStructors(NativeUsbBam)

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
