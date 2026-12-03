// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_GOP_H
#define NATIVE_GOP_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

#include "GopCore.h"

// Maps the firmware framebuffer and fills it. The panel is already scanning
// that memory, so a changed picture means this start() ran.
class NativeGop : public IOService {
    OSDeclareDefaultStructors(NativeGop)

public:
    bool start(IOService *provider) override;
    void stop(IOService *provider) override;
    void free() override;

private:
    bool mapFrame();
    bool paint();

    IOMemoryMap *frameMap = nullptr;
    volatile gop::u32 *frame = nullptr;
};

#endif
