// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_IPA_H
#define NATIVE_IPA_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeIpa: the Lumia 950 IPA, bring-up rung 1.
//
// The v2.0 version word is offset 0x20034 of ipa-base. This rung reads
// that word. It does not write the soft reset.
class NativeIpa : public IOService {
    OSDeclareDefaultStructors(NativeIpa)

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
