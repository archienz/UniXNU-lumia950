// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_RMI4_H
#define NATIVE_RMI4_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeRmi4: the Lumia 950 touch path, bring-up rung 1.
//
// The touch device is a Synaptics RMI4 on the BLSP QUP I2C controller. This
// rung maps that controller and reads its version, state and I2C status. It
// does not write a register and it does not start a transfer, so the RMI4
// device itself is not read.
class NativeRmi4 : public IOService {
    OSDeclareDefaultStructors(NativeRmi4)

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
