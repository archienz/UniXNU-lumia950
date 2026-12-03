// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_QGIC2_H
#define NATIVE_QGIC2_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeQgic2: the Lumia 950 GICv2 distributor, bring-up rung 1.
//
// GIC_DIST_CTR is offset 0x4. This rung reads that word.
// It does not write GIC_DIST_CTRL.
class NativeQgic2 : public IOService {
    OSDeclareDefaultStructors(NativeQgic2)

public:
    bool start(IOService *provider) override;
    void stop(IOService *provider) override;
    void free() override;

private:
    bool mapWindow(IOService *provider);
    bool mapCpu(IOService *provider);
    uint32_t readWindow(uint32_t offset) const;
    uint32_t readCpu(uint32_t offset) const;
    bool observe();

    IOMemoryMap *distMap = nullptr;
    IOMemoryMap *cpuMap = nullptr;
    volatile uint8_t *dist = nullptr;
    volatile uint8_t *cpu = nullptr;
};

#endif
