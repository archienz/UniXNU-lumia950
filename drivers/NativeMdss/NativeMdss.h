// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef NATIVE_MDSS_H
#define NATIVE_MDSS_H

#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOService.h>

// NativeMdss: the MSM8992 display controller (MDP + both DSI links) for the Lumia 950.
//
// It is not a framebuffer. IOFramebuffer is rung 5; this class exists to answer
// the question that comes before it — did the firmware leave the display
// running, and does the block the ADT points at answer at all — without writing
// a register or publishing a service.
class NativeMdss : public IOService {
    OSDeclareDefaultStructors(NativeMdss)

public:
    bool start(IOService *provider) override;
    void stop(IOService *provider) override;
    void free() override;

private:
    // The ADT node's seven windows, in the order the node lists them:
    // 0 mdp, 1 MMSS clock controller, 2 DSI0 ctrl, 3 DSI0 phy, 4 MMSS misc,
    // 5 DSI1 ctrl, 6 DSI1 phy.
    bool mapWindows(IOService *provider);

    uint32_t readWindow(volatile uint8_t *base, uint32_t offset) const;

    // One DSI controller: revision, enable word, command stream, video words.
    // Writes nothing. Returns false when offset 0 is all ones.
    bool observeDsi(const char *name, volatile uint8_t *base,
                    volatile uint32_t *versionSymbol,
                    volatile uint32_t *ctrlSymbol,
                    volatile uint32_t *streamSymbol);

    // Rung 1: the domain first, then the version and status registers. Returns
    // false when the driver must not go further.
    bool observe();

    IOMemoryMap      *mdpMap = nullptr;
    IOMemoryMap      *mmssMap = nullptr;
    IOMemoryMap      *dsiMap = nullptr;
    IOMemoryMap      *phyMap = nullptr;
    IOMemoryMap      *miscMap = nullptr;
    IOMemoryMap      *dsi1Map = nullptr;
    IOMemoryMap      *phy1Map = nullptr;

    volatile uint8_t *mdp = nullptr;
    volatile uint8_t *mmss = nullptr;
    volatile uint8_t *dsi = nullptr;
    volatile uint8_t *phy = nullptr;
    volatile uint8_t *misc = nullptr;
    volatile uint8_t *dsi1 = nullptr;
    volatile uint8_t *phy1 = nullptr;

    uint32_t gdscr = 0;
};

#endif // NATIVE_MDSS_H
