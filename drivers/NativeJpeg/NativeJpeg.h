// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_JPEG_H
#define NATIVE_JPEG_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeJpeg: the Lumia 950 JPEG codec, bring-up rung 1.
//
// The version word is offset 0. This rung reads that word.
// It does not write the reset command or the VBIF window.
class NativeJpeg : public IOService {
    OSDeclareDefaultStructors(NativeJpeg)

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
