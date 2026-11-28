// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeDwc3
//       drivers/NativeDwc3/Test/check-dwc-core.cpp
//       drivers/NativeDwc3/DwcCore.cpp -o build/check-dwc-core
//   ./build/check-dwc-core
#include <cstdio>
#include <cstring>

#include "DwcCore.h"

using dwc3::u32;

static int checks = 0;
static int failures = 0;

static void expect(bool condition, const char *what)
{
    ++checks;
    if (condition) {
        std::printf("ok   %s\n", what);
    } else {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

int main()
{
    expect(dwc3::registerInWindow(dwc3::kRegGsnpsid), "GSNPSID is inside the device-tree window");
    expect(dwc3::kRegGsnpsid == 0xC120u, "GSNPSID is offset 0xc120");
    expect(dwc3::kRegGsnpsid + 4u <= dwc3::kCoreSize, "the window covers the GSNPSID word");
    expect(0xC000u < dwc3::kRegGsnpsid + 4u, "a 0xc000 window does not cover GSNPSID");
    expect(!dwc3::registerInWindow(dwc3::kCoreSize), "the end of the window is not a register");
    expect(!dwc3::registerInWindow(1u), "an unaligned offset is refused");

    expect(dwc3::kGlobalsStart == 0xC100u, "Linux maps from the globals base");
    expect(dwc3::kRegGsnpsid - dwc3::kGlobalsStart == 0x20u,
           "the Linux helper would add 0x20 after that map");
    expect(dwc3::kRegGsnpsid != dwc3::kRegGsnpsid - dwc3::kGlobalsStart,
           "this driver does not use the Linux addend");

    expect(!dwc3::windowAnswers(dwc3::kEmptyRegister), "all ones is an empty window");
    expect(dwc3::windowAnswers(0u), "zero is a value the window returned");
    expect(!dwc3::synopsysId(dwc3::kEmptyRegister), "all ones is not the Synopsys ID");
    expect(!dwc3::synopsysId(0u), "zero is not the Synopsys ID");
    expect(!dwc3::synopsysId(0xFFFF1234u), "a mismatched high half is not the Synopsys ID");
    expect(dwc3::synopsysId(dwc3::kSnpsIdValue), "0x55330000 is the Synopsys ID");
    expect(dwc3::synopsysId(0x5533ABCDu), "a matching high half is the Synopsys ID");

    u32 revision = 0xFFFFFFFFu;
    expect(dwc3::revisionOf(0x5533ABCDu, revision) && revision == 0xABCDu,
           "the low half is the revision when the ID matches");
    revision = 0xFFFFFFFFu;
    expect(dwc3::revisionOf(dwc3::kSnpsIdValue, revision) && revision == 0u,
           "revision 0 is a revision");
    revision = 0xFFFFFFFFu;
    expect(!dwc3::revisionOf(dwc3::kEmptyRegister, revision) && revision == 0xFFFFFFFFu,
           "all ones does not publish a revision");
    revision = 0xFFFFFFFFu;
    expect(!dwc3::revisionOf(0xFFFF1234u, revision) && revision == 0xFFFFFFFFu,
           "a mismatched high half does not publish a revision");

    expect(dwc3::kCorePhys == 0xF9200000u && dwc3::kCoreSize == 0xFC000u,
           "the core window is 0xf9200000/0xfc000");
    expect(dwc3::kCoreIrq == 131u, "the controller interrupt is SPI 131");
    expect(dwc3::kCoreIrq != dwc3::kWrapperIrq0 && dwc3::kCoreIrq != dwc3::kWrapperIrq1,
           "the wrapper interrupts are not this node");
    expect(dwc3::kScratchPhys == 0xFD4AB000u && dwc3::kScratchPhys != dwc3::kCorePhys,
           "the scratch window is not the core window");
    expect(std::strcmp(dwc3::kCompatible, "synopsys,dwc3") == 0, "the match string is synopsys,dwc3");
    expect(std::strcmp(dwc3::kMaximumSpeed, "high-speed") == 0, "talkman limits the node to high-speed");
    expect(dwc3::kNoSetVbusPower, "talkman sets no-set-vbus-power");
    expect(dwc3::kHsphyInitHost == 0x00D191A4u && dwc3::kHsphyInit == 0x00D1D9A4u,
           "the PHY init words are recorded");
    expect(dwc3::kHsphyInitHost != dwc3::kHsphyInit, "the two PHY words are different");
    expect(dwc3::kWrittenRung == dwc3::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
