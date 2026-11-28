// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_QCE_H
#define NATIVE_QCE_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeQce: the Lumia 950 crypto engine, bring-up rung 1.
//
// The crypto-base window holds CRYPTO_VERSION_REG at 0x1A000. This rung
// reads that word and CRYPTO_ENGINES_AVAIL. It does not enable the clock
// and it does not write GOPROC.
class NativeQce : public IOService {
    OSDeclareDefaultStructors(NativeQce)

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
