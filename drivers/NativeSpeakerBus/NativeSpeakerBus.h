// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_SPEAKER_BUS_H
#define NATIVE_SPEAKER_BUS_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeSpeakerBus: the Lumia 950 loudspeaker I2C controller, rung 1.
//
// The controller is BLSP1 QUP2. This rung reads its version. It does not
// address the TAS2552.
class NativeSpeakerBus : public IOService {
    OSDeclareDefaultStructors(NativeSpeakerBus)

public:
    bool start(IOService *provider) override;
    void stop(IOService *provider) override;
    void free() override;

private:
    bool mapWindow(IOService *provider);
    uint32_t readWindow(uint32_t offset) const;
    bool observe();

    IOMemoryMap *qupMap = nullptr;
    volatile uint8_t *qup = nullptr;
};

#endif
