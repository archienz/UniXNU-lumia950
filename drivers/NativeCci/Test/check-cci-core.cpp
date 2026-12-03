// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeCci
//       drivers/NativeCci/Test/check-cci-core.cpp
//       drivers/NativeCci/CciCore.cpp
//       drivers/NativeCci/SensorId.cpp
//       drivers/NativeCci/CciStatus.cpp
//       drivers/NativeCci/CciCommand.cpp -o build/check-cci-core
//   ./build/check-cci-core
#include <cstdio>
#include <cstring>

#include "CciCommand.h"
#include "CciCore.h"
#include "CciStatus.h"
#include "SensorId.h"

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
    cci::u32 version = 99u;

    expect(cci::registerInWindow(cci::kRegVersion), "the version word is inside the window");
    expect(cci::kRegVersion == 0u, "the version word is offset 0");
    expect(cci::kRegVersion + 4u <= cci::kCciSize, "the window covers the version word");
    expect(!cci::registerInWindow(cci::kCciSize), "the end of the window is not a register");
    expect(!cci::registerInWindow(1u), "an unaligned offset is refused");
    expect(cci::registerInWindow(cci::kRegReset) && cci::kRegReset == 4u
               && cci::kRegReset != cci::kRegVersion,
           "CCI_RESET_CMD is offset 4 and is not this read");

    expect(!cci::windowAnswers(cci::kEmptyRegister), "all ones is an empty window");
    expect(!cci::versionWord(cci::kEmptyRegister, &version), "all ones is not a generation");
    expect(!cci::newerGeneration(cci::kEmptyRegister),
           "all ones is not the newer generation");
    expect(!cci::versionWord(0u, 0), "a null version pointer is refused");
    expect(cci::windowAnswers(0u), "zero is a value the window returned");
    expect(cci::versionWord(0u, &version) && version == 0u && !cci::newerGeneration(version),
           "a zero word is the older generation");

    expect(cci::versionWord(cci::kNewerThreshold - 1u, &version)
               && version == 0x1001FFFFu && !cci::newerGeneration(version),
           "a word below the threshold is the older generation");
    expect(cci::versionWord(cci::kNewerThreshold, &version)
               && version == 0x10020000u && cci::newerGeneration(version),
           "the threshold is the newer generation");
    expect(cci::versionWord(cci::kNewerThreshold + 1u, &version)
               && version == 0x10020001u && cci::newerGeneration(version),
           "a word above the threshold is also the newer generation");
    expect(cci::kNewerThreshold == 0x10020000u
               && cci::newerGeneration(cci::kNewerThreshold)
               && cci::newerGeneration(cci::kNewerThreshold + 1u),
           "the threshold is a split and not an exact chip id");

    expect(cci::kCciPhys == 0xFDA0C000u && cci::kCciSize == 0x1000u,
           "the window is 0xfda0c000/0x1000");
    expect(cci::kGpioData0 == 17u && cci::kGpioClk0 == 18u
               && cci::kGpioData1 == 19u && cci::kGpioClk1 == 20u,
           "GPIO 17, 18, 19, and 20 are not toggled");
    expect(std::strcmp(cci::kMatch, "qcom,cci@fda0c000") == 0,
           "the match string is the node name");
    expect(std::strcmp(cci::kCompatible, "qcom,cci") == 0,
           "the compatible is qcom,cci");
    expect(std::strcmp(cci::kMatch, cci::kDevfreqName) != 0,
           "the cache devfreq name is not this match");
    expect(cci::kInterrupt == 50u && cci::kCellIndex == 0u,
           "the node claims SPI 50 and cell 0");
    expect(cci::kWrittenRung == cci::Rung::Identity, "the written rung is identity");

    expect(cci::kSmiaAddress == 0x20u && cci::kSiiriAddress == 0x6cu
               && cci::kVespaAddress == 0x78u && cci::kModuleRegister == 0u
               && cci::kVersionRegister == 0x11u && cci::kEmptyModuleId == 0xffffu,
           "SMIA is address 0x20, register 0 is the module id, register 0x11 is the version");

    cci::SensorFamily family = cci::SensorFamily::None;
    expect(cci::sensorFamily(cci::kSmiaAddress, &family) && family == cci::SensorFamily::Smia,
           "address 0x20 is the SMIA family");
    expect(cci::sensorFamily(cci::kSiiriAddress, &family) && family == cci::SensorFamily::Siiri,
           "address 0x6c is the second family");
    expect(cci::sensorFamily(cci::kVespaAddress, &family) && family == cci::SensorFamily::Vespa,
           "address 0x78 is the third family");
    expect(!cci::sensorFamily(0u, &family) && family == cci::SensorFamily::None,
           "address 0 is not a family");
    expect(!cci::sensorFamily(0xffu, &family) && family == cci::SensorFamily::None,
           "address 0xff is not a family");
    expect(!cci::sensorFamily(cci::kSmiaAddress, 0), "a null family pointer is refused");

    const cci::u8 emptyId[2] = {0xffu, 0xffu};
    const cci::u8 zeroId[2] = {0x00u, 0x00u};
    const cci::u8 sampleId[2] = {0x34u, 0x12u};
    cci::u32 id = 99u;
    expect(!cci::moduleId(emptyId, &id) && id == 0u, "all-ones module id is unprogrammed");
    expect(cci::moduleId(zeroId, &id) && id == 0u, "a zero module id is a real id");
    expect(cci::moduleId(sampleId, &id) && id == 0x1234u, "the module id is little endian");
    expect(!cci::moduleId(0, &id) && id == 0u, "a null module buffer is refused");
    expect(!cci::moduleId(sampleId, 0), "a null module id pointer is refused");

    const cci::u32 namedStatus[] = {
        0x00000001u, 0x00000002u, 0x00000004u, 0x00000010u, 0x00000020u,
        0x00000040u, 0x00000080u, 0x00000100u, 0x00000200u, 0x00000400u,
        0x00000800u, 0x00001000u, 0x00002000u, 0x00004000u, 0x00010000u,
        0x00020000u, 0x00040000u, 0x00080000u, 0x00100000u, 0x00200000u,
        0x00400000u, 0x00800000u, 0x01000000u, 0x02000000u, 0x04000000u,
        0x08000000u, 0x10000000u, 0x20000000u, 0x40000000u,
    };
    const char *statusName = "unset";
    bool statusOk = true;
    for (cci::u32 i = 0; i < sizeof(namedStatus) / sizeof(namedStatus[0]); ++i) {
        const char *got = 0;
        if (!cci::i2cStatus(namedStatus[i], &got) || !got || !got[0]) {
            statusOk = false;
        }
    }
    expect(statusOk && cci::i2cStatus(0x1u, &statusName)
               && std::strcmp(statusName, "M0_RD_DONE") == 0
               && cci::i2cStatus(0x08000000u, &statusName)
               && std::strcmp(statusName, "M0_Q0_NACK_ERR") == 0
               && cci::i2cStatus(0x01000000u, &statusName)
               && std::strcmp(statusName, "CCI_RST_DONE_ACK") == 0,
           "a one-hot camera-I2C status has the platform name");
    expect(!cci::i2cStatus(0u, &statusName) && statusName == 0,
           "a zero status word is not a named event");
    expect(!cci::i2cStatus(0xffffffffu, &statusName) && statusName == 0,
           "all ones is not a named camera-I2C status");
    expect(!cci::i2cStatus(0x3u, &statusName) && !cci::i2cStatus(0x8u, &statusName)
               && !cci::i2cStatus(0x8000u, &statusName),
           "two bits, or a bit the platform does not name, stay unnamed");
    expect(!cci::i2cStatus(0x1u, 0), "a null status name pointer is refused");

    cci::u32 word = 99u;
    expect(cci::packType1(1u, 0x11u, &word) && word == 0x40081u
               && cci::packType1(0u, 1u, &word) && word == 1u
               && cci::packType1(0u, 0xffu, &word) && word == 0x7f1u
               && cci::packType1(4u, 0xffu, &word) && word == 0x7f1u
               && cci::packType1(3u, 0xffu, &word) && word == 0xc07f1u
               && !cci::packType1(0x100u, 0u, &word) && word == 0u
               && !cci::packType1(0u, 0u, 0),
           "a type-1 command keeps two bytes and drops bit 0 of the second");
    expect(cci::fillerType1(0u, &word) && word == 1u
               && cci::fillerType1(0x11u, &word) && word == 0x81u
               && cci::fillerType1(1u, &word) && word == 1u
               && cci::fillerType1(0xffu, &word) && word == 0x7f1u
               && !cci::fillerType1(0x100u, &word) && word == 0u
               && !cci::fillerType1(0u, 0),
           "the filler type-1 word keeps a zero first byte");
    expect(cci::packType0x20(0u, &word) && word == 1u
               && cci::packType0x20(1u, &word) && word == 0x11u
               && cci::packType0x20(2u, &word) && word == 0x21u
               && cci::packType0x20(3u, &word) && word == 0x31u
               && cci::packType0x20(4u, &word) && word == 1u
               && !cci::packType0x20(0u, 0),
           "a type-0x20 command keeps the low two bits");
    expect(cci::packType2(1u, 1u, 0u, &word) && word == 0x13u
               && cci::packType2(0u, 1u, 0u, &word) && word == 0x13u
               && cci::packType2(0x4000u, 1u, 0x4000u, &word) && word == 0x13u
               && cci::packType2(0x3fffu, 0xffffu, 0u, &word) && word == 0x3fff3u
               && cci::packType0x40(0u, 1u, 0u, &word) && word == 3u
               && cci::packType0x40(0x4000u, 2u, 0u, &word) && word == 3u
               && cci::packType0x40(0x3fffu, 1u, 0u, &word) && word == 0x3fff3u
               && !cci::packType2(0x4001u, 1u, 0u, &word) && word == 0u
               && !cci::packType2(1u, 0u, 0u, &word)
               && !cci::packType2(1u, 0x10000u, 0u, &word)
               && !cci::packType0x40(1u, 1u, 0x4001u, &word)
               && !cci::packType2(1u, 1u, 0u, 0),
           "types 2 and 0x40 store a 14-bit field beside low bits 3");
    expect(!cci::stepAfterType1(2u, 0u)
               && !cci::stepAfterType1(8u, 0u)
               && cci::stepAfterType1(0x40u, 0u)
               && cci::stepAfterType1(1u, 0u)
               && cci::stepAfterType1(2u, 1u)
               && cci::stepAfterType1(8u, 0x7f1u)
               && cci::stepAfterType1(0u, 0u),
           "a type-2 or type-8 step waits for a type-1 command");
    cci::u32 steps = 7u;
    expect(cci::kStepBytes == 12u
               && cci::stepCount(12u, &steps) && steps == 1u
               && cci::stepCount(13u, &steps) && steps == 1u
               && cci::stepCount(23u, &steps) && steps == 1u
               && cci::stepCount(24u, &steps) && steps == 2u
               && cci::stepCount(0xffffffffu, &steps) && steps == 0x15555555u
               && !cci::stepCount(0u, &steps) && steps == 0u
               && !cci::stepCount(11u, &steps)
               && !cci::stepCount(12u, 0),
           "a step list shorter than 12 bytes has no count");
    expect(cci::stepWalkAccepted(1u, 1u)
               && cci::stepWalkAccepted(2u, 2u)
               && cci::stepWalkAccepted(0xffffffffu, 0xffffffffu)
               && !cci::stepWalkAccepted(2u, 1u)
               && !cci::stepWalkAccepted(2u, 0u)
               && !cci::stepWalkAccepted(1u, 2u)
               && !cci::stepWalkAccepted(0u, 0u),
           "a step walk is accepted only when every requested step finishes");
    cci::u32 kind = 9u;
    expect(cci::kServiceBase == 0x232003u && cci::kServiceCount == 0x79u
               && cci::serviceCode(cci::kServiceReadCode, &kind) && kind == cci::kServiceReadOp
               && cci::serviceCode(cci::kServiceWriteCode, &kind) && kind == cci::kServiceWriteOp
               && cci::serviceCode(cci::kServiceSteps0Code, &kind) && kind == cci::kServiceSteps0Op
               && cci::serviceCode(cci::kServiceSteps1Code, &kind) && kind == cci::kServiceSteps1Op
               && cci::serviceCode(cci::kServiceType4Code, &kind) && kind == cci::kServiceType4Op
               && cci::serviceCode(cci::kServiceFailCode, &kind) && kind == cci::kServiceFailOp
               && cci::serviceCode(0x232002u, &kind) && kind == cci::kServiceOutside
               && cci::serviceCode(0x23207cu, &kind) && kind == cci::kServiceOutside
               && cci::serviceCode(0x232003u, &kind) && kind == cci::kServiceOpenOp
               && cci::serviceCode(0x232004u, &kind) && kind == cci::kServiceUnclassified
               && !cci::serviceCode(cci::kServiceReadCode, 0),
           "the service switch names the read, the write, the step walks, and the type-4 append");
    expect(cci::recordSelector(0u)
               && cci::recordSelector(1u)
               && !cci::recordSelector(2u)
               && !cci::recordSelector(0xffffu)
               && !cci::recordSelector(0x10000u),
           "a record selector must be the first or the second opened record");
    cci::u32 countNext = 7u;
    cci::u32 countEdge = 7u;
    expect(cci::serviceCount(0u, 0u, &countNext, &countEdge) && countNext == 1u && countEdge == 1u
               && cci::serviceCount(1u, 0u, &countNext, &countEdge) && countNext == 2u && countEdge == 0u
               && cci::serviceCount(0xffffffffu, 0u, &countNext, &countEdge) && countNext == 0u && countEdge == 0u
               && cci::serviceCount(1u, 1u, &countNext, &countEdge) && countNext == 0u && countEdge == 1u
               && cci::serviceCount(2u, 1u, &countNext, &countEdge) && countNext == 1u && countEdge == 0u
               && cci::serviceCount(0u, 1u, &countNext, &countEdge) && countNext == 0xffffffffu && countEdge == 0u
               && !cci::serviceCount(1u, 2u, &countNext, &countEdge) && countNext == 0u && countEdge == 0u
               && !cci::serviceCount(1u, 0u, 0, &countEdge)
               && !cci::serviceCount(1u, 1u, &countNext, 0),
           "the first service reference lands on 1 and the last release lands on 0");
    expect(cci::kServiceLengthCode == 0x23204bu && cci::kServiceLengthLimit == 10u
               && cci::serviceCode(cci::kServiceLengthCode, &kind) && kind == cci::kServiceLengthOp
               && cci::serviceCode(0x23204au, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x23204cu, &kind) && kind == cci::kServiceUnclassified
               && cci::lengthAccepts(0u, 1u)
               && cci::lengthAccepts(0u, 10u)
               && cci::lengthAccepts(1u, 11u)
               && cci::lengthAccepts(1u, 0xffffffffu)
               && cci::lengthAccepts(0xffu, 1u)
               && !cci::lengthAccepts(0u, 0u)
               && !cci::lengthAccepts(0u, 11u)
               && !cci::lengthAccepts(1u, 0u)
               && !cci::lengthAccepts(0u, 0xffffffffu)
               && !cci::lengthAccepts(0x100u, 1u),
           "code 0x23204b refuses a zero length and a start of 0 past the stored limit");
    cci::u32 waitLow = 7u;
    cci::u32 waitHigh = 7u;
    cci::u32 waitLimited = 7u;
    cci::u32 waitMapped = 7u;
    expect(cci::kServiceWaitCode == 0x23204fu && cci::kWaitNoLimit == 0xffffffffu
               && cci::kWaitScale == 10000u && cci::kWaitTimeoutRaw == 0x102u
               && cci::kWaitTimeoutCode == 0xcu
               && cci::serviceCode(cci::kServiceWaitCode, &kind) && kind == cci::kServiceWaitOp
               && cci::serviceCode(0x23204eu, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232050u, &kind) && kind == cci::kServiceUnclassified
               && cci::waitDeadline(0xffffffffu, &waitLow, &waitHigh, &waitLimited)
               && waitLow == 0u && waitHigh == 0u && waitLimited == 0u
               && cci::waitDeadline(0u, &waitLow, &waitHigh, &waitLimited)
               && waitLow == 0u && waitHigh == 0u && waitLimited == 1u
               && cci::waitDeadline(1u, &waitLow, &waitHigh, &waitLimited)
               && waitLow == 0xffffd8f0u && waitHigh == 0xffffffffu && waitLimited == 1u
               && cci::waitDeadline(268435457u, &waitLow, &waitHigh, &waitLimited)
               && waitLow == 0xffffd8f0u && waitHigh == 0xffffffffu && waitLimited == 1u
               && cci::waitResult(0u, &waitMapped) && waitMapped == 0u
               && !cci::waitResult(0x102u, &waitMapped) && waitMapped == 0xcu
               && !cci::waitResult(1u, &waitMapped) && waitMapped == 1u
               && !cci::waitResult(0xffffffffu, &waitMapped) && waitMapped == 1u
               && !cci::waitDeadline(1u, 0, &waitHigh, &waitLimited)
               && !cci::waitDeadline(1u, &waitLow, 0, &waitLimited)
               && !cci::waitDeadline(1u, &waitLow, &waitHigh, 0)
               && !cci::waitResult(0u, 0),
           "code 0x23204f waits on the selected record and accepts only a finished wait");
    expect(cci::kServiceIndexCode == 0x232047u && cci::kIndexLimit == 6u
               && cci::serviceCode(cci::kServiceIndexCode, &kind) && kind == cci::kServiceIndexOp
               && cci::serviceCode(0x232046u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232048u, &kind) && kind == cci::kServiceUnclassified
               && cci::indexAccepts(0u, 6u)
               && cci::indexAccepts(0u, 0xffffffffu)
               && cci::indexAccepts(1u, 0u)
               && cci::indexAccepts(1u, 5u)
               && cci::indexAccepts(1u, 0x80000000u)
               && cci::indexAccepts(1u, 0xffffffffu)
               && !cci::indexAccepts(1u, 6u)
               && !cci::indexAccepts(1u, 7u)
               && !cci::indexAccepts(2u, 0x7fffffffu),
           "code 0x232047 accepts indexes 0 through 5 and a null transfer");
    expect(cci::kServiceEightCode == 0x232027u && cci::kEightLength == 8u
               && cci::serviceCode(cci::kServiceEightCode, &kind) && kind == cci::kServiceEightOp
               && cci::serviceCode(0x232026u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232028u, &kind) && kind == cci::kServiceUnclassified
               && cci::eightAccepts(1u, 1u, 1u, 8u)
               && cci::eightAccepts(2u, 3u, 4u, 8u)
               && !cci::eightAccepts(0u, 1u, 1u, 8u)
               && !cci::eightAccepts(1u, 0u, 1u, 8u)
               && !cci::eightAccepts(1u, 1u, 0u, 8u)
               && !cci::eightAccepts(1u, 1u, 1u, 0u)
               && !cci::eightAccepts(1u, 1u, 1u, 7u)
               && !cci::eightAccepts(1u, 1u, 1u, 9u)
               && !cci::eightAccepts(1u, 1u, 1u, 0xffffffffu),
           "code 0x232027 continues only for a present transfer whose length is 8");
    cci::u32 byteSlotIndex = 7u;
    cci::u32 byteClears = 7u;
    expect(cci::kServiceByteCode == 0x23202bu && cci::kByteSlots == 4u
               && cci::serviceCode(cci::kServiceByteCode, &kind) && kind == cci::kServiceByteOp
               && cci::serviceCode(0x23202au, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x23202cu, &kind) && kind == cci::kServiceUnclassified
               && cci::byteSlot(1u, 1u, 1u, 0u, &byteSlotIndex, &byteClears)
               && byteSlotIndex == 0u && byteClears == 1u
               && cci::byteSlot(1u, 1u, 1u, 3u, &byteSlotIndex, &byteClears)
               && byteSlotIndex == 3u && byteClears == 1u
               && cci::byteSlot(1u, 1u, 1u, 4u, &byteSlotIndex, &byteClears)
               && byteSlotIndex == 0u && byteClears == 0u
               && cci::byteSlot(1u, 1u, 1u, 0xffu, &byteSlotIndex, &byteClears)
               && byteSlotIndex == 0u && byteClears == 0u
               && !cci::byteSlot(0u, 1u, 1u, 0u, &byteSlotIndex, &byteClears)
               && byteSlotIndex == 0u && byteClears == 0u
               && !cci::byteSlot(1u, 0u, 1u, 1u, &byteSlotIndex, &byteClears)
               && !cci::byteSlot(1u, 1u, 0u, 1u, &byteSlotIndex, &byteClears)
               && !cci::byteSlot(1u, 1u, 1u, 0x100u, &byteSlotIndex, &byteClears)
               && !cci::byteSlot(1u, 1u, 1u, 0u, 0, &byteClears)
               && !cci::byteSlot(1u, 1u, 1u, 0u, &byteSlotIndex, 0),
           "code 0x23202b clears one of four slots for a byte below 4");
    expect(cci::kServiceRequestCode == 0x23203bu
               && cci::serviceCode(cci::kServiceRequestCode, &kind) && kind == cci::kServiceRequestOp
               && cci::serviceCode(0x23203au, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x23203cu, &kind) && kind == cci::kServiceUnclassified
               && cci::requestReady(1u, 1u, 1u, 0u, 0u)
               && cci::requestReady(2u, 3u, 0xffffffffu, 0u, 0u)
               && !cci::requestReady(0u, 1u, 1u, 0u, 0u)
               && !cci::requestReady(1u, 0u, 1u, 0u, 0u)
               && !cci::requestReady(1u, 1u, 0u, 0u, 0u)
               && !cci::requestReady(1u, 1u, 1u, 1u, 0u)
               && !cci::requestReady(1u, 1u, 1u, 0xffu, 0u)
               && !cci::requestReady(1u, 1u, 1u, 0u, 1u)
               && !cci::requestReady(1u, 1u, 1u, 0u, 0x20u),
           "code 0x23203b accepts a request only when the record is open and the wait finished");
    expect(cci::kServiceSettleCode == 0x23203fu
               && cci::serviceCode(cci::kServiceSettleCode, &kind) && kind == cci::kServiceSettleOp
               && cci::serviceCode(0x23203eu, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232040u, &kind) && kind == cci::kServiceUnclassified
               && cci::settleAccepts(1u, 1u, 0u, 0u)
               && cci::settleAccepts(1u, 1u, 0u, 1u)
               && cci::settleAccepts(2u, 3u, 0u, 0x20u)
               && cci::settleAccepts(1u, 1u, 1u, 0u)
               && cci::settleAccepts(1u, 1u, 0xffu, 0u)
               && !cci::settleAccepts(0u, 1u, 0u, 0u)
               && !cci::settleAccepts(1u, 0u, 0u, 0u)
               && !cci::settleAccepts(0u, 0u, 0u, 0u)
               && !cci::settleAccepts(1u, 1u, 1u, 1u)
               && !cci::settleAccepts(1u, 1u, 1u, 4u),
           "code 0x23203f finishes at once when the interface is idle");
    cci::u32 copied = 7u;
    cci::u32 didCopy = 7u;
    expect(cci::kServiceCopyCode == 0x23202fu
               && cci::serviceCode(cci::kServiceCopyCode, &kind) && kind == cci::kServiceCopyOp
               && cci::serviceCode(0x23202eu, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232030u, &kind) && kind == cci::kServiceUnclassified
               && cci::copyWord(0u, 0x11u, &copied, &didCopy)
               && copied == 7u && didCopy == 0u
               && cci::copyWord(1u, 0u, &copied, &didCopy)
               && copied == 0u && didCopy == 1u
               && cci::copyWord(2u, 0xffffffffu, &copied, &didCopy)
               && copied == 0xffffffffu && didCopy == 1u
               && cci::copyWord(0u, 5u, 0, &didCopy) && didCopy == 0u
               && !cci::copyWord(1u, 1u, 0, &didCopy)
               && copied == 0xffffffffu && didCopy == 0u
               && !cci::copyWord(1u, 1u, &copied, 0),
           "code 0x23202f copies one dword only when the caller pointer is present");
    copied = 7u;
    didCopy = 7u;
    expect(cci::kServiceRecordCopyCode == 0x232033u
               && cci::serviceCode(cci::kServiceRecordCopyCode, &kind)
               && kind == cci::kServiceRecordCopyOp
               && cci::serviceCode(0x232032u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232034u, &kind) && kind == cci::kServiceUnclassified
               && cci::copyRecordWord(0u, 0x22u, &copied, &didCopy)
               && copied == 7u && didCopy == 0u
               && cci::copyRecordWord(1u, 0u, &copied, &didCopy)
               && copied == 0u && didCopy == 1u
               && cci::copyRecordWord(3u, 0xffffffffu, &copied, &didCopy)
               && copied == 0xffffffffu && didCopy == 1u
               && cci::copyRecordWord(0u, 9u, 0, &didCopy) && didCopy == 0u
               && !cci::copyRecordWord(1u, 1u, 0, &didCopy)
               && copied == 0xffffffffu && didCopy == 0u
               && !cci::copyRecordWord(1u, 1u, &copied, 0),
           "code 0x232033 copies the record dword only when the caller pointer is present");
    expect(cci::kServiceOpenCode == 0x232003u && cci::kOpenThirdIndex == 0u
               && cci::serviceCode(cci::kServiceOpenCode, &kind) && kind == cci::kServiceOpenOp
               && cci::serviceCode(0x232004u, &kind) && kind == cci::kServiceUnclassified
               && cci::opensAccept(0u, 1u, 1u, 1u)
               && cci::opensAccept(1u, 0u, 0u, 0u)
               && cci::opensAccept(2u, 0u, 0u, 0u)
               && !cci::opensAccept(1u, 1u, 0u, 0u)
               && !cci::opensAccept(1u, 0u, 1u, 0u)
               && !cci::opensAccept(1u, 0u, 0u, 1u)
               && !cci::opensAccept(1u, 0x40u, 0u, 0u),
           "code 0x232003 opens three records and a null transfer opens none");
    cci::u32 releaseN = 7u;
    expect(cci::kServiceReleaseCode == 0x232007u
               && cci::serviceCode(cci::kServiceReleaseCode, &kind) && kind == cci::kServiceReleaseOp
               && cci::serviceCode(0x232006u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232008u, &kind) && kind == cci::kServiceUnclassified
               && cci::releaseCount(0u, 0u, 0u, &releaseN) && releaseN == 0u
               && cci::releaseCount(1u, 0u, 0u, &releaseN) && releaseN == 1u
               && cci::releaseCount(0u, 1u, 0u, &releaseN) && releaseN == 1u
               && cci::releaseCount(0u, 0u, 2u, &releaseN) && releaseN == 1u
               && cci::releaseCount(1u, 1u, 1u, &releaseN) && releaseN == 3u
               && cci::releaseCount(4u, 5u, 6u, &releaseN) && releaseN == 3u
               && !cci::releaseCount(1u, 1u, 1u, 0),
           "code 0x232007 releases each present record and still succeeds");
    expect(cci::kServiceListCode == 0x23207bu
               && cci::serviceCode(cci::kServiceListCode, &kind) && kind == cci::kServiceListOp
               && cci::serviceCode(0x23207au, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x23207cu, &kind) && kind == cci::kServiceOutside
               && cci::listAccepts(1u, 1u, 1u, 0u, 0u)
               && cci::listAccepts(2u, 3u, 4u, 0u, 0u)
               && !cci::listAccepts(0u, 1u, 1u, 0u, 0u)
               && !cci::listAccepts(1u, 0u, 1u, 0u, 0u)
               && !cci::listAccepts(1u, 1u, 0u, 0u, 0u)
               && !cci::listAccepts(1u, 1u, 1u, 1u, 0u)
               && !cci::listAccepts(1u, 1u, 1u, 0u, 1u)
               && !cci::listAccepts(1u, 1u, 1u, 0xffffffffu, 0u),
           "code 0x23207b accepts a command list only when both result words are zero");
    expect(cci::kServiceGyroCode == 0x23205bu
               && cci::kServiceGyroOp == 20u
               && cci::serviceCode(cci::kServiceGyroCode, &kind) && kind == cci::kServiceGyroOp
               && cci::serviceCode(0x23205au, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x23205cu, &kind) && kind == cci::kServiceUnclassified
               && cci::gyroOpenAccepts(0u, 0xffffffffu)
               && cci::gyroOpenAccepts(0u, 0x80000000u)
               && cci::gyroOpenAccepts(1u, 0u)
               && cci::gyroOpenAccepts(2u, 1u)
               && cci::gyroOpenAccepts(1u, 0x7fffffffu)
               && !cci::gyroOpenAccepts(1u, 0x80000000u)
               && !cci::gyroOpenAccepts(1u, 0xffffffffu)
               && !cci::gyroOpenAccepts(1u, 0xc0000001u),
           "code 0x23205b accepts a gyro open when the result is nonnegative");
    expect(cci::kServiceGyroCloseCode == 0x23205fu
               && cci::kServiceGyroCloseOp == 21u
               && cci::serviceCode(cci::kServiceGyroCloseCode, &kind) && kind == cci::kServiceGyroCloseOp
               && cci::serviceCode(0x23205eu, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232060u, &kind) && kind == cci::kServiceUnclassified
               && cci::gyroCloseAccepts(0u, 0xffffffffu)
               && cci::gyroCloseAccepts(0u, 0x80000000u)
               && cci::gyroCloseAccepts(1u, 0u)
               && cci::gyroCloseAccepts(2u, 1u)
               && cci::gyroCloseAccepts(1u, 0x7fffffffu)
               && !cci::gyroCloseAccepts(1u, 0x80000000u)
               && !cci::gyroCloseAccepts(1u, 0xffffffffu)
               && !cci::gyroCloseAccepts(1u, 0xc0000001u),
           "code 0x23205f accepts a gyro close when the result is nonnegative");
    expect(cci::kServiceGyroInfoCode == 0x23206bu
               && cci::kServiceGyroInfoOp == 22u
               && cci::serviceCode(cci::kServiceGyroInfoCode, &kind) && kind == cci::kServiceGyroInfoOp
               && cci::serviceCode(0x23206au, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x23206cu, &kind) && kind == cci::kServiceUnclassified
               && cci::gyroInfoAccepts(0u)
               && cci::gyroInfoAccepts(1u)
               && cci::gyroInfoAccepts(0x7fffffffu)
               && !cci::gyroInfoAccepts(0x80000000u)
               && !cci::gyroInfoAccepts(0xffffffffu)
               && !cci::gyroInfoAccepts(0xc0000001u),
           "code 0x23206b accepts a gyro info request when the result is nonnegative");
    expect(cci::kServiceGyroActionCode == 0x23206fu
               && cci::kServiceGyroActionOp == 23u
               && cci::kGyroActionOne == 1u
               && cci::serviceCode(cci::kServiceGyroActionCode, &kind) && kind == cci::kServiceGyroActionOp
               && cci::serviceCode(0x23206eu, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232070u, &kind) && kind == cci::kServiceUnclassified
               && cci::gyroActionAccepts(0u, 0xffffffffu)
               && cci::gyroActionAccepts(0u, 0x80000000u)
               && cci::gyroActionAccepts(1u, 0u)
               && cci::gyroActionAccepts(2u, 1u)
               && cci::gyroActionAccepts(1u, 0x7fffffffu)
               && !cci::gyroActionAccepts(1u, 0x80000000u)
               && !cci::gyroActionAccepts(1u, 0xffffffffu)
               && !cci::gyroActionAccepts(1u, 0xc0000001u),
           "code 0x23206f accepts gyro start-stop action 1 when the result is nonnegative");
    expect(cci::kServiceGyroActionTwoCode == 0x232073u
               && cci::kServiceGyroActionTwoOp == 24u
               && cci::kGyroActionTwo == 2u
               && cci::serviceCode(cci::kServiceGyroActionTwoCode, &kind) && kind == cci::kServiceGyroActionTwoOp
               && cci::serviceCode(0x232072u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232074u, &kind) && kind == cci::kServiceUnclassified
               && cci::gyroActionTwoAccepts(0u, 0xffffffffu)
               && cci::gyroActionTwoAccepts(0u, 0x80000000u)
               && cci::gyroActionTwoAccepts(1u, 0u)
               && cci::gyroActionTwoAccepts(2u, 1u)
               && cci::gyroActionTwoAccepts(1u, 0x7fffffffu)
               && !cci::gyroActionTwoAccepts(1u, 0x80000000u)
               && !cci::gyroActionTwoAccepts(1u, 0xffffffffu)
               && !cci::gyroActionTwoAccepts(1u, 0xc0000001u),
           "code 0x232073 accepts gyro start-stop action 2 when the result is nonnegative");
    expect(cci::kServiceGyroStampCode == 0x232063u
               && cci::kServiceGyroStampOp == 25u
               && cci::kGyroStampAction == 2u
               && cci::serviceCode(cci::kServiceGyroStampCode, &kind) && kind == cci::kServiceGyroStampOp
               && cci::serviceCode(0x232062u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232064u, &kind) && kind == cci::kServiceUnclassified
               && cci::gyroStampAccepts(0u)
               && cci::gyroStampAccepts(1u)
               && cci::gyroStampAccepts(0x7fffffffu)
               && !cci::gyroStampAccepts(0x80000000u)
               && !cci::gyroStampAccepts(0xffffffffu)
               && !cci::gyroStampAccepts(0xc0000001u),
           "code 0x232063 accepts gyro timestamp-message action 2 when the result is nonnegative");
    expect(cci::kServiceGyroStampZeroCode == 0x232067u
               && cci::kServiceGyroStampZeroOp == 26u
               && cci::kGyroStampActionZero == 0u
               && cci::serviceCode(cci::kServiceGyroStampZeroCode, &kind) && kind == cci::kServiceGyroStampZeroOp
               && cci::serviceCode(0x232066u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232068u, &kind) && kind == cci::kServiceUnclassified
               && cci::gyroStampZeroAccepts(0u)
               && cci::gyroStampZeroAccepts(1u)
               && cci::gyroStampZeroAccepts(0x7fffffffu)
               && !cci::gyroStampZeroAccepts(0x80000000u)
               && !cci::gyroStampZeroAccepts(0xffffffffu)
               && !cci::gyroStampZeroAccepts(0xc0000001u),
           "code 0x232067 accepts gyro timestamp-message action 0 when the result is nonnegative");
    cci::u32 gpioCalled = 7u;
    expect(cci::kServiceGpioWriteCode == 0x232017u
               && cci::kServiceGpioWriteOp == 27u
               && cci::serviceCode(cci::kServiceGpioWriteCode, &kind) && kind == cci::kServiceGpioWriteOp
               && cci::serviceCode(0x232016u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232018u, &kind) && kind == cci::kServiceUnclassified
               && cci::gpioWriteReports(0u, &gpioCalled) && gpioCalled == 0u
               && cci::gpioWriteReports(1u, &gpioCalled) && gpioCalled == 1u
               && cci::gpioWriteReports(4u, &gpioCalled) && gpioCalled == 1u
               && !cci::gpioWriteReports(1u, 0),
           "code 0x232017 reports success for a GPIO write and skips a null transfer");
    cci::u32 gpioRead = 7u;
    expect(cci::kServiceGpioReadCode == 0x232053u
               && cci::kServiceGpioReadOp == 28u
               && cci::serviceCode(cci::kServiceGpioReadCode, &kind) && kind == cci::kServiceGpioReadOp
               && cci::serviceCode(0x232052u, &kind) && kind == cci::kServiceUnclassified
               && cci::serviceCode(0x232054u, &kind) && kind == cci::kServiceUnclassified
               && cci::gpioReadReports(0u, &gpioRead) && gpioRead == 0u
               && cci::gpioReadReports(1u, &gpioRead) && gpioRead == 1u
               && cci::gpioReadReports(4u, &gpioRead) && gpioRead == 1u
               && !cci::gpioReadReports(1u, 0),
           "code 0x232053 reports success for a GPIO read and skips a null pointer");
    expect(cci::interruptAccepts(0u)
               && cci::interruptAccepts(1u)
               && cci::interruptAccepts(0x7fffffffu)
               && !cci::interruptAccepts(0x80000000u)
               && !cci::interruptAccepts(0xffffffffu)
               && !cci::interruptAccepts(0xc0000001u),
           "registering the camera I2C interrupt accepts a nonnegative result");
    expect(cci::kDispatchLevel == 2u
               && !cci::workLevelAllows(0u)
               && !cci::workLevelAllows(1u)
               && cci::workLevelAllows(2u)
               && cci::workLevelAllows(3u)
               && cci::workLevelAllows(0xffffffffu),
           "a camera-I2C work item is refused when the processor level is below dispatch");
    expect(cci::kWorkIndexLimit == 6u
               && cci::workIndexAllows(0u)
               && cci::workIndexAllows(1u)
               && cci::workIndexAllows(5u)
               && !cci::workIndexAllows(6u)
               && !cci::workIndexAllows(7u)
               && !cci::workIndexAllows(0x7fffffffu)
               && cci::workIndexAllows(0x80000000u)
               && cci::workIndexAllows(0xffffffffu),
           "a camera-I2C work item refuses a callback index of 6 or more");
    expect(!cci::workCallbackPresent(0u)
               && cci::workCallbackPresent(1u)
               && cci::workCallbackPresent(4u)
               && cci::workCallbackPresent(0xffffffffu),
           "a camera-I2C work item is refused when the selected callback is null");
    expect(cci::workCreateAccepts(0u)
               && cci::workCreateAccepts(1u)
               && cci::workCreateAccepts(0x7fffffffu)
               && !cci::workCreateAccepts(0x80000000u)
               && !cci::workCreateAccepts(0xffffffffu)
               && !cci::workCreateAccepts(0xc0000001u),
           "a camera-I2C work item is not queued when the create result is negative");
    expect(!cci::savedInterruptRuns(0u)
               && cci::savedInterruptRuns(1u)
               && cci::savedInterruptRuns(4u)
               && cci::savedInterruptRuns(0xffffffffu),
           "the second camera-I2C interrupt runs a saved callback only when it is present");
    expect(cci::outputLengthAccepts(0u, 0u)
               && cci::outputLengthAccepts(0u, 0xc0000001u)
               && cci::outputLengthAccepts(1u, 0u)
               && cci::outputLengthAccepts(8u, 1u)
               && cci::outputLengthAccepts(4u, 0x7fffffffu)
               && !cci::outputLengthAccepts(1u, 0x80000000u)
               && !cci::outputLengthAccepts(8u, 0xffffffffu)
               && !cci::outputLengthAccepts(4u, 0xc0000001u),
           "a zero output length skips the camera platform buffer retrieve");
    expect(cci::inputLengthAccepts(0u, 0u)
               && cci::inputLengthAccepts(0u, 0xc0000001u)
               && cci::inputLengthAccepts(1u, 0u)
               && cci::inputLengthAccepts(8u, 1u)
               && cci::inputLengthAccepts(4u, 0x7fffffffu)
               && !cci::inputLengthAccepts(1u, 0x80000000u)
               && !cci::inputLengthAccepts(8u, 0xffffffffu)
               && !cci::inputLengthAccepts(4u, 0xc0000001u),
           "a zero input length skips the camera platform buffer retrieve");
    cci::u32 commandKind = 7u;
    expect(cci::kPrivateInterfaceCommand == 0x2326a7u
               && cci::kFunctionTableCommand == 0x2326abu
               && cci::platformCommand(cci::kPrivateInterfaceCommand, &commandKind)
               && commandKind == cci::kPlatformPrivate
               && cci::platformCommand(cci::kFunctionTableCommand, &commandKind)
               && commandKind == cci::kPlatformTable
               && !cci::platformCommand(0u, &commandKind)
               && commandKind == cci::kPlatformUnsupported
               && !cci::platformCommand(0x2326a6u, &commandKind)
               && !cci::platformCommand(0x2326a8u, &commandKind)
               && !cci::platformCommand(0x2326aau, &commandKind)
               && !cci::platformCommand(0x2326acu, &commandKind)
               && !cci::platformCommand(0xffffffffu, &commandKind)
               && !cci::platformCommand(cci::kPrivateInterfaceCommand, 0),
           "the camera platform control accepts the private interface and the function table");
    expect(!cci::privateOutputPresent(0u)
               && cci::privateOutputPresent(1u)
               && cci::privateOutputPresent(4u)
               && cci::privateOutputPresent(0xffffffffu),
           "command 0x2326a7 skips the private interface when the output pointer is null");
    expect(!cci::tableOutputPresent(0u)
               && cci::tableOutputPresent(1u)
               && cci::tableOutputPresent(4u)
               && cci::tableOutputPresent(0xffffffffu),
           "command 0x2326ab skips the function table when the output pointer is null");
    expect(!cci::traceContextPresent(0u)
               && cci::traceContextPresent(1u)
               && cci::traceContextPresent(4u)
               && cci::traceContextPresent(0xffffffffu),
           "the camera platform trace callback skips a missing context");
    cci::u32 traceAction = 7u;
    expect(cci::kTraceOff == 0u
               && cci::kTraceOn == 1u
               && cci::traceEnable(0u, &traceAction) && traceAction == cci::kTraceClear
               && cci::traceEnable(1u, &traceAction) && traceAction == cci::kTraceStore
               && !cci::traceEnable(2u, &traceAction) && traceAction == cci::kTraceIgnore
               && !cci::traceEnable(0xffffffffu, &traceAction)
               && !cci::traceEnable(0x80000000u, &traceAction)
               && !cci::traceEnable(0u, 0),
           "the camera platform trace callback clears on zero and stores on one");
    expect(!cci::traceCountContinues(0u)
               && cci::traceCountContinues(1u)
               && cci::traceCountContinues(2u)
               && cci::traceCountContinues(0xffffu),
           "a zero keyword count skips the camera platform trace update");
    expect(cci::traceLevelKeeps(0u, 0u)
               && cci::traceLevelKeeps(1u, 1u)
               && cci::traceLevelKeeps(2u, 5u)
               && cci::traceLevelKeeps(5u, 0u)
               && cci::traceLevelKeeps(255u, 255u)
               && !cci::traceLevelKeeps(5u, 2u)
               && !cci::traceLevelKeeps(255u, 1u),
           "a camera trace event stays eligible at or below the session level");
    expect(cci::traceZeroKeywordKeeps(0u, 0u)
               && !cci::traceZeroKeywordKeeps(1u, 0u)
               && !cci::traceZeroKeywordKeeps(0u, 1u)
               && !cci::traceZeroKeywordKeeps(1u, 1u)
               && !cci::traceZeroKeywordKeeps(0xffffffffu, 0u)
               && !cci::traceZeroKeywordKeeps(0u, 0xffffffffu),
           "a camera trace event with a zero keyword stays eligible");
    expect(cci::traceMatchAny(1u, 0u, 1u, 0u)
               && cci::traceMatchAny(0x5u, 0u, 0x4u, 0u)
               && cci::traceMatchAny(0u, 0x80000000u, 0u, 0x80000000u)
               && cci::traceMatchAny(0xffffffffu, 0xffffffffu, 1u, 0u)
               && !cci::traceMatchAny(1u, 0u, 2u, 0u)
               && !cci::traceMatchAny(0u, 1u, 1u, 0u)
               && !cci::traceMatchAny(1u, 1u, 0u, 0u)
               && !cci::traceMatchAny(0u, 0u, 0u, 0u),
           "a tagged camera trace event needs one bit in the match-any mask");
    expect(cci::traceMatchAll(0x7u, 0u, 0x5u, 0u)
               && cci::traceMatchAll(0u, 0u, 0u, 0u)
               && cci::traceMatchAll(1u, 0u, 0u, 0u)
               && cci::traceMatchAll(0xffffffffu, 0xffffffffu, 0x80000000u, 1u)
               && !cci::traceMatchAll(0x5u, 0u, 0x7u, 0u)
               && !cci::traceMatchAll(0u, 0u, 1u, 0u)
               && !cci::traceMatchAll(0xffffffffu, 1u, 1u, 0x80000000u)
               && !cci::traceMatchAll(0u, 0xffffffffu, 1u, 1u),
           "a camera trace event must contain every match-all bit");
    expect(cci::traceRegisterNeeded(0u, 0u)
               && !cci::traceRegisterNeeded(1u, 0u)
               && !cci::traceRegisterNeeded(0u, 1u)
               && !cci::traceRegisterNeeded(1u, 1u)
               && !cci::traceRegisterNeeded(0xffffffffu, 0u)
               && !cci::traceRegisterNeeded(0u, 0xffffffffu),
           "the camera platform registers its trace provider only when the handle is empty");
    cci::u32 messageKind = 7u;
    cci::u32 messageLength = 7u;
    expect(cci::kTraceMissingLength == 5u
               && cci::traceMessage(0u, 99u, &messageKind, &messageLength)
               && messageKind == cci::kTraceMessageMissing && messageLength == 5u
               && cci::traceMessage(1u, 0u, &messageKind, &messageLength)
               && messageKind == cci::kTraceMessagePresent && messageLength == 1u
               && cci::traceMessage(1u, 4u, &messageKind, &messageLength)
               && messageKind == cci::kTraceMessagePresent && messageLength == 5u
               && cci::traceMessage(4u, 11u, &messageKind, &messageLength)
               && messageLength == 12u
               && !cci::traceMessage(0u, 0u, 0, &messageLength)
               && !cci::traceMessage(1u, 1u, &messageKind, 0),
           "a missing camera trace message is reported as the word NULL");
    expect(cci::powerActivateOnFirst(1u)
               && !cci::powerActivateOnFirst(0u)
               && !cci::powerActivateOnFirst(2u)
               && !cci::powerActivateOnFirst(3u)
               && !cci::powerActivateOnFirst(0xffffffffu),
           "the first camera power reference activates the component");
    expect(cci::powerIdleOnLast(0u)
               && !cci::powerIdleOnLast(1u)
               && !cci::powerIdleOnLast(2u)
               && !cci::powerIdleOnLast(0xffffffffu),
           "the last camera power reference idles the component");
    expect(cci::kPowerAllocFail == 0xc000009au
               && !cci::powerBlockPresent(0u)
               && cci::powerBlockPresent(1u)
               && cci::powerBlockPresent(0xffffffffu),
           "a missing camera power block returns insufficient resources");
    expect(!cci::powerComponentPresent(0u)
               && cci::powerComponentPresent(1u)
               && cci::powerComponentPresent(0xffffffffu),
           "a missing camera power component block returns insufficient resources");
    expect(cci::powerRegisterAccepts(0u)
               && cci::powerRegisterAccepts(1u)
               && cci::powerRegisterAccepts(0x7fffffffu)
               && !cci::powerRegisterAccepts(0x80000000u)
               && !cci::powerRegisterAccepts(0xffffffffu)
               && !cci::powerRegisterAccepts(cci::kPowerAllocFail),
           "a negative camera power registration does not start power management");
    cci::u32 latencyLow = 7u;
    cci::u32 latencyHigh = 7u;
    expect(cci::powerLatency(0u, 0u, &latencyLow, &latencyHigh)
               && latencyLow == 1u && latencyHigh == 0u
               && cci::powerLatency(5u, 2u, &latencyLow, &latencyHigh)
               && latencyLow == 6u && latencyHigh == 2u
               && cci::powerLatency(0xffffffffu, 0u, &latencyLow, &latencyHigh)
               && latencyLow == 0u && latencyHigh == 1u
               && cci::powerLatency(0xffffffffu, 0xffffffffu, &latencyLow, &latencyHigh)
               && latencyLow == 0u && latencyHigh == 0u
               && !cci::powerLatency(1u, 1u, 0, &latencyHigh)
               && !cci::powerLatency(1u, 1u, &latencyLow, 0),
           "camera power latency is the caller's value plus one");
    cci::u32 residencyLow = 7u;
    cci::u32 residencyHigh = 7u;
    expect(cci::powerResidency(0u, 0u, &residencyLow, &residencyHigh)
               && residencyLow == 1u && residencyHigh == 0u
               && cci::powerResidency(5u, 2u, &residencyLow, &residencyHigh)
               && residencyLow == 6u && residencyHigh == 2u
               && cci::powerResidency(0xffffffffu, 0u, &residencyLow, &residencyHigh)
               && residencyLow == 0u && residencyHigh == 1u
               && cci::powerResidency(0xffffffffu, 0xffffffffu, &residencyLow, &residencyHigh)
               && residencyLow == 0u && residencyHigh == 0u
               && !cci::powerResidency(1u, 1u, 0, &residencyHigh)
               && !cci::powerResidency(1u, 1u, &residencyLow, 0),
           "camera power residency is the caller's value plus one");
    cci::u32 returned = 7u;
    expect(cci::powerControlClearsCount(&returned)
               && returned == 0u
               && !cci::powerControlClearsCount(0),
           "camera power control clears a present byte count");
    expect(cci::kPowerControlMissing == 0xc0000001u
               && !cci::powerControlCodePresent(0u)
               && cci::powerControlCodePresent(1u)
               && cci::powerControlCodePresent(0xffffffffu),
           "a missing camera power-control code is unsuccessful");
    cci::u32 input = 1u;
    expect(cci::powerControlInputPresent(input)
               && !cci::powerControlInputPresent(0u),
           "a missing camera power-control input returns success and stops");
    expect(cci::powerControlInputSized(0x14u)
               && !cci::powerControlInputSized(0u)
               && !cci::powerControlInputSized(0x13u)
               && !cci::powerControlInputSized(0x15u)
               && !cci::powerControlInputSized(0xffffffffu),
           "a camera power-control input must be 20 bytes");
    expect(cci::powerControlWordClear(0u)
               && !cci::powerControlWordClear(1u)
               && !cci::powerControlWordClear(0xffffffffu),
           "a camera power-control request word must be clear");
    expect(cci::powerControlWordTwo(2u)
               && !cci::powerControlWordTwo(0u)
               && !cci::powerControlWordTwo(1u)
               && !cci::powerControlWordTwo(3u)
               && !cci::powerControlWordTwo(0xffffffffu),
           "a camera power-control request continues when the next word is 2");
    expect(cci::powerControlPointerPresent(1u)
               && cci::powerControlPointerPresent(0xffffffffu)
               && !cci::powerControlPointerPresent(0u),
           "a present camera power-control pointer takes the call");
    cci::u32 block = 9u;
    cci::u32 tag = 9u;
    expect(cci::kPowerPoolTag == 0x70776f70u
               && cci::powerControlFreesPointer(0x20u, &block, &tag)
               && block == 0x20u && tag == cci::kPowerPoolTag
               && !cci::powerControlFreesPointer(0u, &block, &tag)
               && block == 0x20u && tag == cci::kPowerPoolTag
               && !cci::powerControlFreesPointer(1u, 0, &tag)
               && !cci::powerControlFreesPointer(1u, &block, 0),
           "a present camera power-control pointer is freed with the powp tag");
    cci::u32 state = 7u;
    expect(cci::powerControlStoresTwo(&state)
               && state == 2u
               && !cci::powerControlStoresTwo(0),
           "the camera power-control path that finishes stores 2");
    expect(!cci::powerControlCountActive(0u)
               && cci::powerControlCountActive(1u)
               && cci::powerControlCountActive(0xffffffffu),
           "a camera power-control request needs an active component");
    expect(cci::kPowerAllocFail == 0xc000009au
               && !cci::powerControlBlockPresent(0u)
               && cci::powerControlBlockPresent(1u)
               && cci::powerControlBlockPresent(0xffffffffu),
           "a camera power-control block of 24 bytes must be present");
    cci::u32 stored = 7u;
    expect(cci::powerControlIrqlWord(0u, 0x20u, &stored)
               && stored == 0u
               && cci::powerControlIrqlWord(1u, 0x20u, &stored)
               && stored == 0x20u
               && cci::powerControlIrqlWord(2u, 0x11u, &stored)
               && stored == 0x11u
               && !cci::powerControlIrqlWord(0u, 1u, 0),
           "passive level stores zero and a raised level stores the block");
    expect(cci::powerControlSendAccepts(0u)
               && cci::powerControlSendAccepts(1u)
               && cci::powerControlSendAccepts(0x7fffffffu)
               && !cci::powerControlSendAccepts(0x80000000u)
               && !cci::powerControlSendAccepts(0xc0000001u)
               && !cci::powerControlSendAccepts(0xffffffffu),
           "a camera power-control send continues when the result is nonnegative");
    cci::u32 freed = 7u;
    cci::u32 freeTag = 7u;
    expect(cci::powerControlSendFrees(0xc0000001u, 0x20u, &freed, &freeTag)
               && freed == 0x20u && freeTag == cci::kPowerPoolTag
               && !cci::powerControlSendFrees(0u, 0x20u, &freed, &freeTag)
               && freed == 0x20u && freeTag == cci::kPowerPoolTag
               && !cci::powerControlSendFrees(0x80000000u, 0u, &freed, &freeTag),
           "a negative camera power-control send frees the block with the powp tag");
    expect(cci::powerControlReplyThree(3u)
               && !cci::powerControlReplyThree(0u)
               && !cci::powerControlReplyThree(1u)
               && !cci::powerControlReplyThree(2u)
               && !cci::powerControlReplyThree(4u)
               && !cci::powerControlReplyThree(0xffffffffu),
           "a camera power-control reply of 3 finishes the request");
    expect(cci::powerControlReplyOne(1u)
               && !cci::powerControlReplyOne(0u)
               && !cci::powerControlReplyOne(2u)
               && !cci::powerControlReplyOne(3u)
               && !cci::powerControlReplyOne(0xffffffffu),
           "a camera power-control reply of 1 waits");
    expect(cci::powerControlWaitContinues(0u)
               && cci::powerControlWaitContinues(1u)
               && cci::powerControlWaitContinues(999u)
               && !cci::powerControlWaitContinues(1000u)
               && !cci::powerControlWaitContinues(1001u),
           "a camera power-control wait stops at 1000 iterations");
    expect(cci::powerControlWaitSeesOne(1u)
               && !cci::powerControlWaitSeesOne(0u)
               && !cci::powerControlWaitSeesOne(2u)
               && !cci::powerControlWaitSeesOne(3u)
               && !cci::powerControlWaitSeesOne(0xffffffffu),
           "a camera power-control wait continues only while the value is 1");
    expect(cci::powerControlWaitStalls(20u)
               && !cci::powerControlWaitStalls(0u)
               && !cci::powerControlWaitStalls(19u)
               && !cci::powerControlWaitStalls(21u)
               && !cci::powerControlWaitStalls(0xffffffffu),
           "a camera power-control wait stalls for 20 microseconds");
    expect(cci::powerControlWaitRecordsElapsed(0u)
               && cci::powerControlWaitRecordsElapsed(1u)
               && cci::powerControlWaitRecordsElapsed(999u)
               && cci::powerControlWaitRecordsElapsed(1001u)
               && !cci::powerControlWaitRecordsElapsed(1000u),
           "a camera power-control wait records elapsed time unless the count is 1000");
    expect(cci::powerControlWaitElapsed(0u) == 0u
               && cci::powerControlWaitElapsed(1u) == 20u
               && cci::powerControlWaitElapsed(2u) == 40u
               && cci::powerControlWaitElapsed(999u) == 19980u,
           "a camera power-control wait records 20 microseconds per iteration");
    expect(cci::cciNullPointer(0u)
               && !cci::cciNullPointer(1u)
               && !cci::cciNullPointer(0x20u)
               && !cci::cciNullPointer(0xffffffffu),
           "a null object is the CCI null-pointer failure");
    expect(cci::cciNullArgument(0u)
               && !cci::cciNullArgument(1u)
               && !cci::cciNullArgument(0x20u)
               && !cci::cciNullArgument(0xffffffffu),
           "a null second argument is the CCI null-pointer failure");
    expect(cci::kCciNullPointer == 0x40u
               && cci::cciNullPointerResult(cci::kCciNullPointer)
               && !cci::cciNullPointerResult(0u)
               && !cci::cciNullPointerResult(0x20u)
               && !cci::cciNullPointerResult(0xffffffffu),
           "the CCI null-pointer failure returns 0x40");
    expect(cci::cciCallContinues(0u)
               && !cci::cciCallContinues(1u)
               && !cci::cciCallContinues(0x40u)
               && !cci::cciCallContinues(0xffffffffu),
           "a present CCI call continues only when the result is zero");
    expect(!cci::cciValueContinues(0u)
               && cci::cciValueContinues(1u)
               && cci::cciValueContinues(2u)
               && cci::cciValueContinues(0xffffu),
           "a CCI value below 1 stops");
    expect(!cci::cciByteContinues(0u)
               && cci::cciByteContinues(1u)
               && cci::cciByteContinues(2u)
               && !cci::cciByteContinues(3u)
               && !cci::cciByteContinues(0xffu),
           "a CCI byte continues only for 1 or 2");
    expect(cci::kCciBadParam == 0x20u
               && cci::cciBadParamResult(cci::kCciBadParam)
               && !cci::cciBadParamResult(0u)
               && !cci::cciBadParamResult(0x40u)
               && !cci::cciBadParamResult(0xffffffffu),
           "the CCI bad-parameter failure returns 0x20");
    expect(cci::cciAcceptedPassesZero(0u)
               && !cci::cciAcceptedPassesZero(1u)
               && !cci::cciAcceptedPassesZero(2u)
               && !cci::cciAcceptedPassesZero(0xffffffffu),
           "the accepted CCI path passes 0 to the setup");
    expect(cci::cciSetupSkips(2u)
               && !cci::cciSetupSkips(0u)
               && !cci::cciSetupSkips(1u)
               && !cci::cciSetupSkips(3u)
               && !cci::cciSetupSkips(0xffffffffu),
           "the CCI setup skips the next call when the first word is 2");
    expect(cci::cciSetupCopies(32u, 32u)
               && !cci::cciSetupCopies(31u, 32u)
               && !cci::cciSetupCopies(32u, 31u)
               && !cci::cciSetupCopies(0u, 0u)
               && !cci::cciSetupCopies(32u, 64u),
           "the CCI setup copies 32 bytes into a 32-byte destination");
    expect(cci::cciSetupStoresZero(0u)
               && !cci::cciSetupStoresZero(1u)
               && !cci::cciSetupStoresZero(0x20u)
               && !cci::cciSetupStoresZero(0xffffffffu),
           "the CCI setup stores 0 after the copy");
    expect(cci::cciSetupClearsPair(0u, 0u)
               && !cci::cciSetupClearsPair(0u, 1u)
               && !cci::cciSetupClearsPair(1u, 0u)
               && !cci::cciSetupClearsPair(1u, 1u),
           "the CCI setup stores 0 in both words before the copy");
    expect(cci::cciNextContinues(0u)
               && !cci::cciNextContinues(1u)
               && !cci::cciNextContinues(0x20u)
               && !cci::cciNextContinues(0xffffffffu),
           "the next CCI call continues only when the result is zero");
    expect(cci::cciKeepSmaller(5u, 3u) == 3u
               && cci::cciKeepSmaller(3u, 5u) == 3u
               && cci::cciKeepSmaller(4u, 4u) == 4u
               && cci::cciKeepSmaller(2u, 0xffffffffu) == 0xffffffffu
               && cci::cciKeepSmaller(0xffffffffu, 2u) == 0xffffffffu,
           "a zero CCI result keeps the smaller signed value");
    expect(cci::cciSkipsWhenSet(1u)
               && cci::cciSkipsWhenSet(0x20u)
               && cci::cciSkipsWhenSet(0xffffffffu)
               && !cci::cciSkipsWhenSet(0u),
           "a nonzero CCI word skips the next two calls");
    expect(cci::cciPositiveContinues(1u)
               && cci::cciPositiveContinues(2u)
               && !cci::cciPositiveContinues(0u)
               && !cci::cciPositiveContinues(0xffffffffu),
           "a CCI value continues only when it is positive");
    expect(cci::cciPositiveZeroContinues(0u)
               && !cci::cciPositiveZeroContinues(1u)
               && !cci::cciPositiveZeroContinues(0x20u)
               && !cci::cciPositiveZeroContinues(0xffffffffu),
           "on the positive CCI path a zero word continues");
    expect(cci::cciPositiveStores(6u, 1u)
               && !cci::cciPositiveStores(6u, 0u)
               && !cci::cciPositiveStores(1u, 1u)
               && !cci::cciPositiveStores(0u, 1u)
               && !cci::cciPositiveStores(7u, 2u),
           "the positive CCI path stores 6 and 1");
    expect(cci::cciPositiveClears(0u)
               && !cci::cciPositiveClears(1u)
               && !cci::cciPositiveClears(6u)
               && !cci::cciPositiveClears(0xffffffffu),
           "the positive CCI path stores 0 beside 6 and 1");
    expect(cci::cciPositiveClearsPair(0u, 0u)
               && !cci::cciPositiveClearsPair(0u, 1u)
               && !cci::cciPositiveClearsPair(1u, 0u)
               && !cci::cciPositiveClearsPair(6u, 1u),
           "the positive CCI path stores 0 in both words before the compare");
    expect(cci::cciSignHalf(0u) == 0u
               && cci::cciSignHalf(1u) == 1u
               && cci::cciSignHalf(0x7fffu) == 0x7fffu
               && cci::cciSignHalf(0x8000u) == 0xffff8000u
               && cci::cciSignHalf(0xffffu) == 0xffffffffu,
           "the positive CCI path stores a halfword as a signed value");
    expect(cci::cciCallFirstMissing(0u)
               && !cci::cciCallFirstMissing(1u)
               && !cci::cciCallFirstMissing(6u)
               && !cci::cciCallFirstMissing(0xffffffffu),
           "the CCI call stops when its first argument is missing");
    expect(cci::cciCallSecondMissing(0u)
               && !cci::cciCallSecondMissing(1u)
               && !cci::cciCallSecondMissing(6u)
               && !cci::cciCallSecondMissing(0xffffffffu),
           "a missing second CCI argument is the same failure");
    expect(cci::kCciCallMissing == 1u
               && cci::cciCallMissingResult(cci::kCciCallMissing)
               && !cci::cciCallMissingResult(0u)
               && !cci::cciCallMissingResult(0x20u)
               && !cci::cciCallMissingResult(0xffffffffu),
           "the missing CCI argument failure returns 1");
    expect(cci::cciCallMissingStores(cci::kCciCallMissing)
               && !cci::cciCallMissingStores(0u)
               && !cci::cciCallMissingStores(0x20u)
               && !cci::cciCallMissingStores(0xffffffffu),
           "the missing CCI argument failure stores 1");
    expect(cci::cciCallByteSkips(1u)
               && cci::cciCallByteSkips(2u)
               && cci::cciCallByteSkips(0xffu)
               && !cci::cciCallByteSkips(0u),
           "a nonzero CCI byte skips the next compare");
    expect(cci::cciCallSumContinues(5u, 3u, 2u)
               && cci::cciCallSumContinues(6u, 3u, 2u)
               && cci::cciCallSumContinues(0u, 0u, 0u)
               && cci::cciCallSumContinues(0xffffffffu, 1u, 0xffffffffu)
               && !cci::cciCallSumContinues(4u, 3u, 2u)
               && !cci::cciCallSumContinues(0u, 0u, 1u),
           "a zero CCI byte continues when the later word covers the sum");
    expect(cci::cciCallSumStores(cci::kCciBadParam)
               && !cci::cciCallSumStores(0u)
               && !cci::cciCallSumStores(1u)
               && !cci::cciCallSumStores(0xffffffffu),
           "a failing CCI compare stores the bad-parameter value");
    expect(cci::cciCallSumResult(cci::kCciBadParam)
               && !cci::cciCallSumResult(0u)
               && !cci::cciCallSumResult(1u)
               && !cci::cciCallSumResult(0xffffffffu),
           "a failing CCI compare returns the bad-parameter value");
    expect(cci::kCciCallContinue == 1u
               && cci::cciCallContinueStores(cci::kCciCallContinue)
               && !cci::cciCallContinueStores(0u)
               && !cci::cciCallContinueStores(0x20u)
               && !cci::cciCallContinueStores(0xffffffffu),
           "the CCI continue path stores 1");
    expect(cci::cciCallContinueClears(0u)
               && !cci::cciCallContinueClears(1u)
               && !cci::cciCallContinueClears(0x20u)
               && !cci::cciCallContinueClears(0xffffffffu),
           "the CCI continue path sets the next value to 0");
    expect(cci::cciCallContinueByteSkips(0u)
               && !cci::cciCallContinueByteSkips(1u)
               && !cci::cciCallContinueByteSkips(2u)
               && !cci::cciCallContinueByteSkips(0xffu),
           "a zero CCI byte skips the next continue compare");
    expect(cci::cciCallWordSkips(1u)
               && cci::cciCallWordSkips(2u)
               && cci::cciCallWordSkips(0xffffffffu)
               && !cci::cciCallWordSkips(0u),
           "a nonzero CCI word takes the other path");
    expect(cci::cciCallZeroSumContinues(3u, 2u, 5u)
               && cci::cciCallZeroSumContinues(3u, 2u, 4u)
               && cci::cciCallZeroSumContinues(0u, 0u, 0u)
               && cci::cciCallZeroSumContinues(1u, 0xffffffffu, 0u)
               && !cci::cciCallZeroSumContinues(3u, 2u, 6u)
               && !cci::cciCallZeroSumContinues(0u, 0u, 1u)
               && !cci::cciCallZeroSumContinues(1u, 0xffffffffu, 1u),
           "a zero CCI word continues when the sum covers the later word");
    expect(cci::cciCallCoveringPassesSum(5u, 3u, 2u)
               && cci::cciCallCoveringPassesSum(0u, 1u, 0xffffffffu)
               && !cci::cciCallCoveringPassesSum(4u, 3u, 2u)
               && !cci::cciCallCoveringPassesSum(1u, 1u, 0xffffffffu),
           "the covering CCI path passes the sum as the third argument");
    expect(cci::cciCallCoveringAddsOne(6u, 5u)
               && cci::cciCallCoveringAddsOne(1u, 0u)
               && cci::cciCallCoveringAddsOne(0u, 0xffffffffu)
               && !cci::cciCallCoveringAddsOne(5u, 5u)
               && !cci::cciCallCoveringAddsOne(2u, 0u),
           "the covering CCI path increases the word by 1");
    expect(cci::cciCallCoveringStoresOne(6u, 6u, 5u)
               && cci::cciCallCoveringStoresOne(1u, 1u, 0u)
               && cci::cciCallCoveringStoresOne(0u, 0u, 0xffffffffu)
               && !cci::cciCallCoveringStoresOne(6u, 5u, 5u)
               && !cci::cciCallCoveringStoresOne(5u, 6u, 5u)
               && !cci::cciCallCoveringStoresOne(7u, 7u, 5u),
           "the covering CCI path stores the increased word twice");
    expect(cci::cciCallCoveringAddsByte(1u, 0u)
               && cci::cciCallCoveringAddsByte(2u, 1u)
               && cci::cciCallCoveringAddsByte(0x100u, 0xffu)
               && !cci::cciCallCoveringAddsByte(0xffu, 0xffu)
               && !cci::cciCallCoveringAddsByte(0u, 0xffu),
           "the covering CCI path increases the byte by 1");
    expect(cci::cciCallCoveringStoresByte(1u, 0u)
               && cci::cciCallCoveringStoresByte(2u, 1u)
               && cci::cciCallCoveringStoresByte(0u, 0xffu)
               && !cci::cciCallCoveringStoresByte(0x100u, 0xffu)
               && !cci::cciCallCoveringStoresByte(0xffu, 0xffu),
           "the covering CCI path stores the increased byte");
    expect(cci::cciCallCoveringCopies(0u, 0u)
               && cci::cciCallCoveringCopies(1u, 1u)
               && cci::cciCallCoveringCopies(0xffffffffu, 0xffffffffu)
               && !cci::cciCallCoveringCopies(0u, 1u)
               && !cci::cciCallCoveringCopies(1u, 0u),
           "the covering CCI path copies the following word");
    expect(cci::cciCallPairLeaves(5u, 5u)
               && cci::cciCallPairLeaves(6u, 5u)
               && cci::cciCallPairLeaves(0u, 0u)
               && cci::cciCallPairLeaves(0xffffffffu, 0u)
               && !cci::cciCallPairLeaves(4u, 5u)
               && !cci::cciCallPairLeaves(0u, 1u)
               && !cci::cciCallPairLeaves(0u, 0xffffffffu),
           "the CCI pair compare leaves when the first word covers the second");
    expect(cci::cciCallPairIndexes(0u, 0u)
               && cci::cciCallPairIndexes(1u, 1u)
               && cci::cciCallPairIndexes(4u, 4u)
               && !cci::cciCallPairIndexes(5u, 4u)
               && !cci::cciCallPairIndexes(0u, 1u),
           "a smaller CCI word loads one word at that index");
    expect(cci::cciCallPairAdvances(1u, 0u)
               && cci::cciCallPairAdvances(5u, 4u)
               && cci::cciCallPairAdvances(0u, 0xffffffffu)
               && !cci::cciCallPairAdvances(4u, 4u)
               && !cci::cciCallPairAdvances(6u, 4u),
           "the CCI index is increased by 1 and stored");
    expect(cci::cciCallPairPassesIndex(0u, 0u)
               && cci::cciCallPairPassesIndex(4u, 4u)
               && cci::cciCallPairPassesIndex(0xffffffffu, 0xffffffffu)
               && !cci::cciCallPairPassesIndex(5u, 4u)
               && !cci::cciCallPairPassesIndex(0u, 1u),
           "the CCI call's third argument is the index");
    expect(cci::cciCallPairAddsOne(1u, 0u)
               && cci::cciCallPairAddsOne(6u, 5u)
               && cci::cciCallPairAddsOne(0u, 0xffffffffu)
               && !cci::cciCallPairAddsOne(5u, 5u)
               && !cci::cciCallPairAddsOne(7u, 5u),
           "after the CCI call the word is increased by 1 and stored");
    expect(cci::cciCallPairRepeats(),
           "the CCI path returns to the compare");
    expect(cci::cciCallPairStores(0u)
               && !cci::cciCallPairStores(1u)
               && !cci::cciCallPairStores(0x20u)
               && !cci::cciCallPairStores(0xffffffffu),
           "the CCI leave path stores 0");
    expect(cci::cciCallPairResult(0u)
               && !cci::cciCallPairResult(1u)
               && !cci::cciCallPairResult(0x20u)
               && !cci::cciCallPairResult(0xffffffffu),
           "the CCI leave path returns 0");
    expect(cci::cciCallNonzeroSumContinues(3u, 2u, 5u)
               && cci::cciCallNonzeroSumContinues(3u, 2u, 4u)
               && cci::cciCallNonzeroSumContinues(0u, 0u, 0u)
               && cci::cciCallNonzeroSumContinues(1u, 0xffffffffu, 0u)
               && !cci::cciCallNonzeroSumContinues(3u, 2u, 6u)
               && !cci::cciCallNonzeroSumContinues(0u, 0u, 1u)
               && !cci::cciCallNonzeroSumContinues(1u, 0xffffffffu, 1u),
           "a nonzero CCI word continues when the sum covers the later word");
    expect(cci::cciCallNonzeroPasses(5u, 5u, 7u, 7u)
               && cci::cciCallNonzeroPasses(0u, 0u, 0u, 0u)
               && cci::cciCallNonzeroPasses(0xffffffffu, 0xffffffffu, 1u, 1u)
               && !cci::cciCallNonzeroPasses(4u, 5u, 7u, 7u)
               && !cci::cciCallNonzeroPasses(5u, 5u, 6u, 7u),
           "the covering nonzero CCI call passes the object and the third argument");
    expect(cci::cciCallNonzeroWordSkips(0u)
               && !cci::cciCallNonzeroWordSkips(1u)
               && !cci::cciCallNonzeroWordSkips(2u)
               && !cci::cciCallNonzeroWordSkips(0xffffffffu),
           "a zero word through the third CCI argument skips");
    expect(cci::cciCallZeroSubtracts(2u, 5u, 3u)
               && cci::cciCallZeroSubtracts(0u, 0u, 0u)
               && cci::cciCallZeroSubtracts(0xfffffffeu, 3u, 5u)
               && cci::cciCallZeroSubtracts(0xffffffffu, 0u, 1u)
               && !cci::cciCallZeroSubtracts(3u, 5u, 3u)
               && !cci::cciCallZeroSubtracts(0u, 1u, 0u),
           "the zero CCI word subtracts the second word from the first");
    expect(cci::cciCallZeroStoresDifference(2u, 3u, 5u, 3u)
               && cci::cciCallZeroStoresDifference(0u, 0u, 0u, 0u)
               && cci::cciCallZeroStoresDifference(0xfffffffeu, 5u, 3u, 5u)
               && !cci::cciCallZeroStoresDifference(2u, 4u, 5u, 3u)
               && !cci::cciCallZeroStoresDifference(3u, 3u, 5u, 3u),
           "the zero CCI path stores the difference and the second word");
    expect(cci::cciCallNextWordSkips(1u)
               && cci::cciCallNextWordSkips(2u)
               && cci::cciCallNextWordSkips(0xffffffffu)
               && !cci::cciCallNextWordSkips(0u),
           "a nonzero next CCI word skips");
    expect(cci::cciCallZeroNextStores(0u, 5u, 5u)
               && cci::cciCallZeroNextStores(0u, 0u, 0u)
               && cci::cciCallZeroNextStores(0u, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallZeroNextStores(1u, 5u, 5u)
               && !cci::cciCallZeroNextStores(0u, 4u, 5u),
           "a zero next CCI word stores 0 beside the other word");
    expect(cci::cciCallZeroNextRepeats(),
           "after that store the CCI path returns to the compare");
    expect(cci::cciCallNextPassesSecond(3u, 3u)
               && cci::cciCallNextPassesSecond(0u, 0u)
               && cci::cciCallNextPassesSecond(0xffffffffu, 0xffffffffu)
               && !cci::cciCallNextPassesSecond(4u, 3u)
               && !cci::cciCallNextPassesSecond(0u, 1u),
           "a nonzero next CCI word passes the second word");
    expect(cci::cciCallNextStoresOne(cci::kCciCallContinue)
               && !cci::cciCallNextStoresOne(0u)
               && !cci::cciCallNextStoresOne(0x20u)
               && !cci::cciCallNextStoresOne(0xffffffffu),
           "after the CCI call, 1 is stored");
    expect(cci::cciCallNextAddsByte(1u, 0u)
               && cci::cciCallNextAddsByte(2u, 1u)
               && cci::cciCallNextAddsByte(0x100u, 0xffu)
               && !cci::cciCallNextAddsByte(0xffu, 0xffu)
               && !cci::cciCallNextAddsByte(0u, 0xffu),
           "the CCI byte is then increased by 1");
    expect(cci::cciCallNextStoresByte(1u, 0u)
               && cci::cciCallNextStoresByte(2u, 1u)
               && cci::cciCallNextStoresByte(0u, 0xffu)
               && !cci::cciCallNextStoresByte(0x100u, 0xffu)
               && !cci::cciCallNextStoresByte(0xffu, 0xffu),
           "that CCI byte is stored back");
    expect(cci::cciCallNextEntersCompare(),
           "after the stored byte the CCI path continues into the compare");
    expect(cci::cciCallNonzeroReturns(1u, 1u)
               && cci::cciCallNonzeroReturns(0x20u, 0x20u)
               && cci::cciCallNonzeroReturns(0xffffffffu, 0xffffffffu)
               && !cci::cciCallNonzeroReturns(0u, 0u)
               && !cci::cciCallNonzeroReturns(0u, 1u)
               && !cci::cciCallNonzeroReturns(2u, 1u),
           "a nonzero CCI word is returned");
    expect(cci::cciCallSecondSkips(0u)
               && !cci::cciCallSecondSkips(1u)
               && !cci::cciCallSecondSkips(2u)
               && !cci::cciCallSecondSkips(0xffffffffu),
           "a zero word through the second CCI argument skips");
    expect(cci::cciCallSecondReturns(1u, 1u)
               && cci::cciCallSecondReturns(0x20u, 0x20u)
               && cci::cciCallSecondReturns(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSecondReturns(0u, 0u)
               && !cci::cciCallSecondReturns(0u, 1u)
               && !cci::cciCallSecondReturns(2u, 1u),
           "a nonzero word through the second CCI argument is returned");
    expect(cci::cciCallZeroFollowSkips(0u)
               && !cci::cciCallZeroFollowSkips(1u)
               && !cci::cciCallZeroFollowSkips(2u)
               && !cci::cciCallZeroFollowSkips(0xffffffffu),
           "on the zero CCI path a following word skips");
    expect(cci::cciCallZeroPathNextSkips(0u)
               && !cci::cciCallZeroPathNextSkips(1u)
               && !cci::cciCallZeroPathNextSkips(2u)
               && !cci::cciCallZeroPathNextSkips(0xffffffffu),
           "the next word on that CCI path skips");
    expect(cci::cciCallZeroScales(0u, 0u)
               && cci::cciCallZeroScales(5u, 1u)
               && cci::cciCallZeroScales(10u, 2u)
               && cci::cciCallZeroScales(0xfffffffbu, 0xffffffffu)
               && cci::cciCallZeroScales(0x40000000u, 0x40000000u)
               && !cci::cciCallZeroScales(4u, 1u)
               && !cci::cciCallZeroScales(0u, 1u),
           "the loaded CCI index is multiplied by 5");
    expect(cci::cciCallZeroStrides(0u, 0u, 0u)
               && cci::cciCallZeroStrides(4u, 0u, 1u)
               && cci::cciCallZeroStrides(20u, 0u, 5u)
               && cci::cciCallZeroStrides(5u, 1u, 1u)
               && cci::cciCallZeroStrides(3u, 0xffffffffu, 1u)
               && cci::cciCallZeroStrides(0u, 0u, 0x40000000u)
               && !cci::cciCallZeroStrides(1u, 0u, 1u)
               && !cci::cciCallZeroStrides(8u, 1u, 1u),
           "the CCI product is taken four bytes at a time");
    expect(cci::cciCallZeroPasses(0x10u, 0x10u, 3u, 3u)
               && cci::cciCallZeroPasses(0u, 0u, 0u, 0u)
               && cci::cciCallZeroPasses(0xffffffffu, 0xffffffffu, 1u, 1u)
               && !cci::cciCallZeroPasses(0x11u, 0x10u, 3u, 3u)
               && !cci::cciCallZeroPasses(0x10u, 0x10u, 4u, 3u),
           "the CCI call passes a pointer and then a word");
    expect(cci::cciCallZeroAdds(1u, 0u)
               && cci::cciCallZeroAdds(2u, 1u)
               && cci::cciCallZeroAdds(0x100u, 0xffu)
               && cci::cciCallZeroAdds(0u, 0xffffffffu)
               && !cci::cciCallZeroAdds(0xffu, 0xffu)
               && !cci::cciCallZeroAdds(0xffffffffu, 0xffffffffu),
           "after that CCI call a word is increased by 1");
    expect(cci::cciCallZeroBarrier(),
           "a system barrier runs before the increased CCI word is stored");
    expect(cci::cciCallZeroStores(1u, 1u)
               && cci::cciCallZeroStores(0u, 0u)
               && cci::cciCallZeroStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallZeroStores(0u, 1u)
               && !cci::cciCallZeroStores(2u, 1u),
           "the increased CCI word is stored through the pointer");
    expect(cci::cciCallZeroClears(0u)
               && !cci::cciCallZeroClears(1u)
               && !cci::cciCallZeroClears(0xffffffffu),
           "after the increased CCI word a zero is stored");
    expect(cci::cciCallZeroCopyBarrier(),
           "a system barrier runs before another CCI word is stored");
    expect(cci::cciCallZeroCopies(1u, 1u)
               && cci::cciCallZeroCopies(0u, 0u)
               && cci::cciCallZeroCopies(0xffffffffu, 0xffffffffu)
               && !cci::cciCallZeroCopies(0u, 1u)
               && !cci::cciCallZeroCopies(2u, 1u),
           "the loaded CCI word is stored through the pointer");
    expect(cci::cciCallZeroScalesAgain(0u, 0u)
               && cci::cciCallZeroScalesAgain(5u, 1u)
               && cci::cciCallZeroScalesAgain(10u, 2u)
               && cci::cciCallZeroScalesAgain(0xfffffffbu, 0xffffffffu)
               && cci::cciCallZeroScalesAgain(0x40000000u, 0x40000000u)
               && !cci::cciCallZeroScalesAgain(4u, 1u)
               && !cci::cciCallZeroScalesAgain(0u, 1u),
           "the loaded CCI index is multiplied by 5 again");
    expect(cci::cciCallZeroStridesAgain(0u, 0u, 0u)
               && cci::cciCallZeroStridesAgain(4u, 0u, 1u)
               && cci::cciCallZeroStridesAgain(20u, 0u, 5u)
               && cci::cciCallZeroStridesAgain(5u, 1u, 1u)
               && cci::cciCallZeroStridesAgain(3u, 0xffffffffu, 1u)
               && cci::cciCallZeroStridesAgain(0u, 0u, 0x40000000u)
               && !cci::cciCallZeroStridesAgain(1u, 0u, 1u)
               && !cci::cciCallZeroStridesAgain(8u, 1u, 1u),
           "the CCI product is the call's second argument");
    expect(cci::cciCallZeroStoresResult(1u, 1u)
               && cci::cciCallZeroStoresResult(0u, 0u)
               && cci::cciCallZeroStoresResult(0xffffffffu, 0xffffffffu)
               && !cci::cciCallZeroStoresResult(0u, 1u)
               && !cci::cciCallZeroStoresResult(2u, 1u),
           "the CCI call result is stored through the second argument");
    expect(!cci::cciCallZeroResultSkips(0u)
               && cci::cciCallZeroResultSkips(1u)
               && cci::cciCallZeroResultSkips(2u)
               && cci::cciCallZeroResultSkips(0xffffffffu),
           "after that store a nonzero CCI word skips");
    expect(cci::cciCallZeroStayClears(0u)
               && !cci::cciCallZeroStayClears(1u)
               && !cci::cciCallZeroStayClears(0xffffffffu),
           "on the CCI stay a zero is stored");
    expect(cci::cciCallZeroReloads(0u, 0u)
               && cci::cciCallZeroReloads(1u, 1u)
               && cci::cciCallZeroReloads(0xffffffffu, 0xffffffffu)
               && !cci::cciCallZeroReloads(0u, 1u)
               && !cci::cciCallZeroReloads(2u, 1u),
           "the CCI word is loaded again and returned");
    expect(cci::cciCallStoreBarrier(),
           "a system barrier runs before the CCI second argument is stored");
    expect(cci::cciCallStoresSecond(1u, 1u)
               && cci::cciCallStoresSecond(0u, 0u)
               && cci::cciCallStoresSecond(0xffffffffu, 0xffffffffu)
               && !cci::cciCallStoresSecond(0u, 1u)
               && !cci::cciCallStoresSecond(2u, 1u),
           "the CCI second argument is stored through the object");
    expect(cci::cciCallStoreBarrierAgain(),
           "the following CCI function runs a system barrier before the store");
    expect(cci::cciCallStoresSecondAgain(1u, 1u)
               && cci::cciCallStoresSecondAgain(0u, 0u)
               && cci::cciCallStoresSecondAgain(0xffffffffu, 0xffffffffu)
               && !cci::cciCallStoresSecondAgain(0u, 1u)
               && !cci::cciCallStoresSecondAgain(2u, 1u),
           "the CCI second argument is stored through the object again");
    expect(!cci::cciCallObjectWordSkips(0u)
               && cci::cciCallObjectWordSkips(1u)
               && cci::cciCallObjectWordSkips(2u)
               && cci::cciCallObjectWordSkips(0xffffffffu),
           "a nonzero word loaded from the CCI object skips");
    expect(cci::cciCallObjectStayReturns(),
           "on the CCI stay the path returns");
    expect(cci::cciCallSix(6u)
               && !cci::cciCallSix(0u)
               && !cci::cciCallSix(5u)
               && !cci::cciCallSix(7u),
           "the following CCI function calls with 6");
    expect(cci::cciCallSixStores(1u, 1u)
               && cci::cciCallSixStores(0u, 0u)
               && cci::cciCallSixStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixStores(0u, 1u)
               && !cci::cciCallSixStores(2u, 1u),
           "the CCI call result is stored through the object");
    expect(cci::cciCallSixStoresAgain(1u, 1u)
               && cci::cciCallSixStoresAgain(0u, 0u)
               && cci::cciCallSixStoresAgain(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixStoresAgain(0u, 1u)
               && !cci::cciCallSixStoresAgain(2u, 1u),
           "the CCI call result is stored again");
    expect(cci::cciCallSixAdds(0u, 0u, 0u)
               && cci::cciCallSixAdds(3u, 1u, 2u)
               && cci::cciCallSixAdds(0u, 0xffffffffu, 1u)
               && cci::cciCallSixAdds(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixAdds(2u, 1u, 2u)
               && !cci::cciCallSixAdds(1u, 0xffffffffu, 1u),
           "a word is added to the CCI call result");
    expect(cci::cciCallSixSumStores(1u, 1u)
               && cci::cciCallSixSumStores(0u, 0u)
               && cci::cciCallSixSumStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixSumStores(0u, 1u)
               && !cci::cciCallSixSumStores(2u, 1u),
           "the CCI sum is stored");
    expect(cci::cciCallSixAddsAgain(0u, 0u, 0u)
               && cci::cciCallSixAddsAgain(3u, 1u, 2u)
               && cci::cciCallSixAddsAgain(0u, 0xffffffffu, 1u)
               && cci::cciCallSixAddsAgain(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixAddsAgain(2u, 1u, 2u)
               && !cci::cciCallSixAddsAgain(1u, 0xffffffffu, 1u),
           "another word is added to the stored CCI result");
    expect(cci::cciCallSixLoopStores(1u, 1u)
               && cci::cciCallSixLoopStores(0u, 0u)
               && cci::cciCallSixLoopStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixLoopStores(0u, 1u)
               && !cci::cciCallSixLoopStores(2u, 1u),
           "that CCI sum is stored");
    expect(cci::cciCallSixGrows(0u, 0u, 0u)
               && cci::cciCallSixGrows(3u, 1u, 2u)
               && cci::cciCallSixGrows(0u, 0xffffffffu, 1u)
               && cci::cciCallSixGrows(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixGrows(2u, 1u, 2u)
               && !cci::cciCallSixGrows(1u, 0xffffffffu, 1u),
           "the running CCI word is increased by another word");
    expect(cci::cciCallSixCounts(1u, 0u)
               && cci::cciCallSixCounts(2u, 1u)
               && cci::cciCallSixCounts(0x100u, 0xffu)
               && cci::cciCallSixCounts(0u, 0xffffffffu)
               && !cci::cciCallSixCounts(0xffu, 0xffu)
               && !cci::cciCallSixCounts(0xffffffffu, 0xffffffffu),
           "the CCI count is increased by 1");
    expect(cci::cciCallSixCountByte(0u, 0u)
               && cci::cciCallSixCountByte(1u, 1u)
               && cci::cciCallSixCountByte(0u, 0x100u)
               && cci::cciCallSixCountByte(0xffu, 0xffu)
               && cci::cciCallSixCountByte(0xffu, 0x1ffu)
               && !cci::cciCallSixCountByte(0x100u, 0x100u)
               && !cci::cciCallSixCountByte(0u, 1u),
           "the increased CCI count keeps the low eight bits");
    expect(cci::cciCallSixCountContinues(0u)
               && cci::cciCallSixCountContinues(1u)
               && !cci::cciCallSixCountContinues(2u)
               && !cci::cciCallSixCountContinues(0xffu)
               && !cci::cciCallSixCountContinues(0x100u),
           "the CCI loop continues while the count is below 2");
    expect(cci::cciCallSixWordContinues(1u)
               && cci::cciCallSixWordContinues(2u)
               && cci::cciCallSixWordContinues(0x7fffffffu)
               && !cci::cciCallSixWordContinues(0u)
               && !cci::cciCallSixWordContinues(0xffffffffu)
               && !cci::cciCallSixWordContinues(0x80000000u),
           "after that CCI loop the path continues while the loaded word is positive");
    expect(cci::cciCallSixStayAdds(1u, 1u, 0u)
               && cci::cciCallSixStayAdds(3u, 1u, 2u)
               && cci::cciCallSixStayAdds(0u, 0xffffffffu, 1u)
               && cci::cciCallSixStayAdds(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixStayAdds(2u, 1u, 2u)
               && !cci::cciCallSixStayAdds(1u, 0xffffffffu, 1u),
           "on the CCI stay the stored result is increased by the other loaded word");
    expect(cci::cciCallSixStayStores(0u, 0u)
               && cci::cciCallSixStayStores(5u, 5u)
               && cci::cciCallSixStayStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixStayStores(1u, 0u)
               && !cci::cciCallSixStayStores(0u, 1u),
           "on the CCI stay that sum is stored");
    expect(cci::cciCallSixStayGrows(3u, 1u, 2u)
               && cci::cciCallSixStayGrows(1u, 1u, 0u)
               && cci::cciCallSixStayGrows(0u, 0xffffffffu, 1u)
               && cci::cciCallSixStayGrows(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixStayGrows(2u, 1u, 2u)
               && !cci::cciCallSixStayGrows(1u, 0xffffffffu, 1u),
           "after that CCI store the running word is increased by another loaded word");
    expect(cci::cciCallSixStayCounts(1u, 0u)
               && cci::cciCallSixStayCounts(2u, 1u)
               && cci::cciCallSixStayCounts(0x100u, 0xffu)
               && cci::cciCallSixStayCounts(0u, 0xffffffffu)
               && !cci::cciCallSixStayCounts(0xffu, 0xffu)
               && !cci::cciCallSixStayCounts(0xffffffffu, 0xffffffffu),
           "after that CCI add the count is increased by 1");
    expect(cci::cciCallSixStayCountByte(0u, 0u)
               && cci::cciCallSixStayCountByte(1u, 1u)
               && cci::cciCallSixStayCountByte(0u, 0x100u)
               && cci::cciCallSixStayCountByte(0xffu, 0xffu)
               && cci::cciCallSixStayCountByte(0xffu, 0x1ffu)
               && !cci::cciCallSixStayCountByte(0x100u, 0x100u)
               && !cci::cciCallSixStayCountByte(0u, 1u),
           "after that CCI increase the count keeps the low eight bits");
    expect(cci::cciCallSixStayIndex(0u, 0u)
               && cci::cciCallSixStayIndex(1u, 1u)
               && cci::cciCallSixStayIndex(0xffu, 0xffu)
               && !cci::cciCallSixStayIndex(1u, 0u)
               && !cci::cciCallSixStayIndex(0u, 1u)
               && !cci::cciCallSixStayIndex(0x100u, 0xffu),
           "that CCI byte is copied to the index");
    expect(cci::cciCallSixStayBelow(0u, 1u)
               && cci::cciCallSixStayBelow(1u, 2u)
               && cci::cciCallSixStayBelow(0xffu, 0x100u)
               && cci::cciCallSixStayBelow(5u, 0x7fffffffu)
               && !cci::cciCallSixStayBelow(1u, 1u)
               && !cci::cciCallSixStayBelow(2u, 1u)
               && !cci::cciCallSixStayBelow(0u, 0u)
               && !cci::cciCallSixStayBelow(0u, 0xffffffffu)
               && !cci::cciCallSixStayBelow(1u, 0x80000000u),
           "the CCI loop continues while the count is below the loaded word");
    expect(cci::cciCallSixLeaveSkips(0u)
               && !cci::cciCallSixLeaveSkips(1u)
               && !cci::cciCallSixLeaveSkips(2u)
               && !cci::cciCallSixLeaveSkips(0xffffffffu),
           "after the CCI loop leaves a loaded word skips when it is zero");
    expect(cci::cciCallSixLeaveAdds(1u, 1u, 0u)
               && cci::cciCallSixLeaveAdds(3u, 1u, 2u)
               && cci::cciCallSixLeaveAdds(0u, 0xffffffffu, 1u)
               && cci::cciCallSixLeaveAdds(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixLeaveAdds(2u, 1u, 2u)
               && !cci::cciCallSixLeaveAdds(1u, 0xffffffffu, 1u),
           "on the nonzero CCI stay the stored result is increased by the other loaded word");
    expect(cci::cciCallSixLeaveStores(0u, 0u)
               && cci::cciCallSixLeaveStores(5u, 5u)
               && cci::cciCallSixLeaveStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixLeaveStores(1u, 0u)
               && !cci::cciCallSixLeaveStores(0u, 1u),
           "on the nonzero CCI stay that sum is stored");
    expect(cci::cciCallSixLeaveGrows(3u, 1u, 2u)
               && cci::cciCallSixLeaveGrows(1u, 1u, 0u)
               && cci::cciCallSixLeaveGrows(0u, 0xffffffffu, 1u)
               && cci::cciCallSixLeaveGrows(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixLeaveGrows(2u, 1u, 2u)
               && !cci::cciCallSixLeaveGrows(1u, 0xffffffffu, 1u),
           "after that nonzero-stay CCI store the running word is increased by another loaded word");
    expect(cci::cciCallSixLeaveCounts(1u, 0u)
               && cci::cciCallSixLeaveCounts(2u, 1u)
               && cci::cciCallSixLeaveCounts(0x100u, 0xffu)
               && cci::cciCallSixLeaveCounts(0u, 0xffffffffu)
               && !cci::cciCallSixLeaveCounts(0xffu, 0xffu)
               && !cci::cciCallSixLeaveCounts(0xffffffffu, 0xffffffffu),
           "after that nonzero-stay CCI add the count is increased by 1");
    expect(cci::cciCallSixLeaveCountByte(0u, 0u)
               && cci::cciCallSixLeaveCountByte(1u, 1u)
               && cci::cciCallSixLeaveCountByte(0u, 0x100u)
               && cci::cciCallSixLeaveCountByte(0xffu, 0xffu)
               && cci::cciCallSixLeaveCountByte(0xffu, 0x1ffu)
               && !cci::cciCallSixLeaveCountByte(0x100u, 0x100u)
               && !cci::cciCallSixLeaveCountByte(0u, 1u),
           "after that nonzero-stay CCI increase the count keeps the low eight bits");
    expect(cci::cciCallSixLeaveIndex(0u, 0u)
               && cci::cciCallSixLeaveIndex(1u, 1u)
               && cci::cciCallSixLeaveIndex(0xffu, 0xffu)
               && !cci::cciCallSixLeaveIndex(1u, 0u)
               && !cci::cciCallSixLeaveIndex(0u, 1u)
               && !cci::cciCallSixLeaveIndex(0x100u, 0xffu),
           "on the nonzero CCI stay that byte is copied to the index");
    expect(cci::cciCallSixLeaveDiffers(0u, 1u)
               && cci::cciCallSixLeaveDiffers(1u, 0u)
               && cci::cciCallSixLeaveDiffers(0xffu, 0x100u)
               && cci::cciCallSixLeaveDiffers(0u, 0xffffffffu)
               && !cci::cciCallSixLeaveDiffers(0u, 0u)
               && !cci::cciCallSixLeaveDiffers(1u, 1u)
               && !cci::cciCallSixLeaveDiffers(0xffu, 0xffu),
           "the CCI loop continues while the count differs from the loaded word");
    expect(cci::cciCallSixNextSkips(0u)
               && !cci::cciCallSixNextSkips(1u)
               && !cci::cciCallSixNextSkips(2u)
               && !cci::cciCallSixNextSkips(0xffffffffu),
           "after that CCI loop a loaded word skips when it is zero");
    expect(cci::cciCallSixNextAdds(1u, 1u, 0u)
               && cci::cciCallSixNextAdds(3u, 1u, 2u)
               && cci::cciCallSixNextAdds(0u, 0xffffffffu, 1u)
               && cci::cciCallSixNextAdds(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixNextAdds(2u, 1u, 2u)
               && !cci::cciCallSixNextAdds(1u, 0xffffffffu, 1u),
           "on the next nonzero CCI stay the stored result is increased by the other loaded word");
    expect(cci::cciCallSixNextStores(0u, 0u)
               && cci::cciCallSixNextStores(5u, 5u)
               && cci::cciCallSixNextStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixNextStores(1u, 0u)
               && !cci::cciCallSixNextStores(0u, 1u),
           "on the next nonzero CCI stay that sum is stored");
    expect(cci::cciCallSixNextGrows(3u, 1u, 2u)
               && cci::cciCallSixNextGrows(1u, 1u, 0u)
               && cci::cciCallSixNextGrows(0u, 0xffffffffu, 1u)
               && cci::cciCallSixNextGrows(0xfffffffeu, 0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixNextGrows(2u, 1u, 2u)
               && !cci::cciCallSixNextGrows(1u, 0xffffffffu, 1u),
           "after that next-stay CCI store the running word is increased by another loaded word");
    expect(cci::cciCallSixNextCounts(1u, 0u)
               && cci::cciCallSixNextCounts(2u, 1u)
               && cci::cciCallSixNextCounts(0x100u, 0xffu)
               && cci::cciCallSixNextCounts(0u, 0xffffffffu)
               && !cci::cciCallSixNextCounts(0xffu, 0xffu)
               && !cci::cciCallSixNextCounts(0xffffffffu, 0xffffffffu),
           "after that next-stay CCI add the count is increased by 1");
    expect(cci::cciCallSixNextCountByte(0u, 0u)
               && cci::cciCallSixNextCountByte(1u, 1u)
               && cci::cciCallSixNextCountByte(0u, 0x100u)
               && cci::cciCallSixNextCountByte(0xffu, 0xffu)
               && cci::cciCallSixNextCountByte(0xffu, 0x1ffu)
               && !cci::cciCallSixNextCountByte(0x100u, 0x100u)
               && !cci::cciCallSixNextCountByte(0u, 1u),
           "after that next-stay CCI increase the count keeps the low eight bits");
    expect(cci::cciCallSixNextIndex(0u, 0u)
               && cci::cciCallSixNextIndex(1u, 1u)
               && cci::cciCallSixNextIndex(0xffu, 0xffu)
               && !cci::cciCallSixNextIndex(1u, 0u)
               && !cci::cciCallSixNextIndex(0u, 1u)
               && !cci::cciCallSixNextIndex(0x100u, 0xffu),
           "on the next nonzero CCI stay that byte is copied to the index");
    expect(cci::cciCallSixNextDiffers(0u, 1u)
               && cci::cciCallSixNextDiffers(1u, 0u)
               && cci::cciCallSixNextDiffers(0xffu, 0x100u)
               && cci::cciCallSixNextDiffers(0u, 0xffffffffu)
               && !cci::cciCallSixNextDiffers(0u, 0u)
               && !cci::cciCallSixNextDiffers(1u, 1u)
               && !cci::cciCallSixNextDiffers(0xffu, 0xffu),
           "the next CCI loop continues while the count differs from the loaded word");
    expect(cci::cciCallSixHighPath(0x10020001u)
               && cci::cciCallSixHighPath(0x10020002u)
               && cci::cciCallSixHighPath(0xffffffffu)
               && !cci::cciCallSixHighPath(0x10020000u)
               && !cci::cciCallSixHighPath(0u)
               && !cci::cciCallSixHighPath(1u),
           "after that CCI loop the loaded word takes the high path at or above 0x10020001");
    expect(cci::cciCallSixSelectedStores(0u, 0u)
               && cci::cciCallSixSelectedStores(5u, 5u)
               && cci::cciCallSixSelectedStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallSixSelectedStores(1u, 0u)
               && !cci::cciCallSixSelectedStores(0u, 1u),
           "the selected CCI word is stored");
    expect(cci::cciCallSixSelectedByte(0u)
               && !cci::cciCallSixSelectedByte(1u)
               && !cci::cciCallSixSelectedByte(0xffu)
               && !cci::cciCallSixSelectedByte(0x100u),
           "after the selected CCI word is stored a zero byte is stored");
    expect(cci::cciCallSixSelectedReturns(),
           "after that CCI byte the path returns");
    expect(cci::cciCallFirstZero(0u)
               && !cci::cciCallFirstZero(1u)
               && !cci::cciCallFirstZero(0xffu)
               && !cci::cciCallFirstZero(0x100u),
           "a zero is stored through the first CCI argument");
    expect(cci::cciCallFirstZeroAgain(0u)
               && !cci::cciCallFirstZeroAgain(1u)
               && !cci::cciCallFirstZeroAgain(0xffu)
               && !cci::cciCallFirstZeroAgain(0x100u),
           "the same CCI zero is stored again");
    expect(cci::cciCallFirstSkips(0u)
               && !cci::cciCallFirstSkips(1u)
               && !cci::cciCallFirstSkips(0xffu)
               && !cci::cciCallFirstSkips(0xffffffffu),
           "a word from the second CCI argument skips when it is zero");
    expect(cci::cciCallFirstStayZero(0u)
               && !cci::cciCallFirstStayZero(1u)
               && !cci::cciCallFirstStayZero(0xffu)
               && !cci::cciCallFirstStayZero(0x100u),
           "on the nonzero CCI stay the same zero is stored");
    expect(cci::cciCallFirstStayCounts(1u, 0u)
               && cci::cciCallFirstStayCounts(2u, 1u)
               && cci::cciCallFirstStayCounts(0x100u, 0xffu)
               && cci::cciCallFirstStayCounts(0u, 0xffffffffu)
               && !cci::cciCallFirstStayCounts(0xffu, 0xffu)
               && !cci::cciCallFirstStayCounts(0xffffffffu, 0xffffffffu),
           "after that CCI store the count grows by 1");
    expect(cci::cciCallFirstStayCountByte(0u, 0u)
               && cci::cciCallFirstStayCountByte(1u, 1u)
               && cci::cciCallFirstStayCountByte(0u, 0x100u)
               && cci::cciCallFirstStayCountByte(0xffu, 0xffu)
               && cci::cciCallFirstStayCountByte(0xffu, 0x1ffu)
               && !cci::cciCallFirstStayCountByte(0x100u, 0x100u)
               && !cci::cciCallFirstStayCountByte(0u, 1u),
           "after that CCI growth the count keeps the low eight bits");
    expect(cci::cciCallFirstStayIndex(0u, 0u)
               && cci::cciCallFirstStayIndex(1u, 1u)
               && cci::cciCallFirstStayIndex(0xffu, 0xffu)
               && !cci::cciCallFirstStayIndex(1u, 0u)
               && !cci::cciCallFirstStayIndex(0u, 1u)
               && !cci::cciCallFirstStayIndex(0x100u, 0xffu),
           "after that CCI growth that byte is copied to the index");
    expect(cci::cciCallFirstStayDiffers(0u, 1u)
               && cci::cciCallFirstStayDiffers(1u, 0u)
               && cci::cciCallFirstStayDiffers(0xffu, 0x100u)
               && cci::cciCallFirstStayDiffers(0u, 0xffffffffu)
               && !cci::cciCallFirstStayDiffers(0u, 0u)
               && !cci::cciCallFirstStayDiffers(1u, 1u)
               && !cci::cciCallFirstStayDiffers(0xffu, 0xffu),
           "after that CCI copy the loop continues while the count differs from the loaded word");
    expect(cci::cciCallFirstDifferSkips(0u)
               && !cci::cciCallFirstDifferSkips(1u)
               && !cci::cciCallFirstDifferSkips(0xffu)
               && !cci::cciCallFirstDifferSkips(0xffffffffu),
           "after that differing CCI loop a loaded word skips when it is zero");
    expect(cci::cciCallFollowStayZero(0u)
               && !cci::cciCallFollowStayZero(1u)
               && !cci::cciCallFollowStayZero(0xffu)
               && !cci::cciCallFollowStayZero(0x100u),
           "on the following nonzero CCI stay the same zero is stored");
    expect(cci::cciCallFollowStayCounts(1u, 0u)
               && cci::cciCallFollowStayCounts(2u, 1u)
               && cci::cciCallFollowStayCounts(0x100u, 0xffu)
               && cci::cciCallFollowStayCounts(0u, 0xffffffffu)
               && !cci::cciCallFollowStayCounts(0xffu, 0xffu)
               && !cci::cciCallFollowStayCounts(0xffffffffu, 0xffffffffu),
           "after that following CCI store the count grows by 1");
    expect(cci::cciCallFollowStayCountByte(0u, 0u)
               && cci::cciCallFollowStayCountByte(1u, 1u)
               && cci::cciCallFollowStayCountByte(0u, 0x100u)
               && cci::cciCallFollowStayCountByte(0xffu, 0xffu)
               && cci::cciCallFollowStayCountByte(0xffu, 0x1ffu)
               && !cci::cciCallFollowStayCountByte(0x100u, 0x100u)
               && !cci::cciCallFollowStayCountByte(0u, 1u),
           "after that following CCI growth the count keeps the low eight bits");
    expect(cci::cciCallFollowStayIndex(0u, 0u)
               && cci::cciCallFollowStayIndex(1u, 1u)
               && cci::cciCallFollowStayIndex(0xffu, 0xffu)
               && !cci::cciCallFollowStayIndex(1u, 0u)
               && !cci::cciCallFollowStayIndex(0u, 1u)
               && !cci::cciCallFollowStayIndex(0x100u, 0xffu),
           "after that following CCI growth that byte is copied to the index");
    expect(cci::cciCallFollowStayDiffers(0u, 1u)
               && cci::cciCallFollowStayDiffers(1u, 0u)
               && cci::cciCallFollowStayDiffers(0xffu, 0x100u)
               && cci::cciCallFollowStayDiffers(0u, 0xffffffffu)
               && !cci::cciCallFollowStayDiffers(0u, 0u)
               && !cci::cciCallFollowStayDiffers(1u, 1u)
               && !cci::cciCallFollowStayDiffers(0xffu, 0xffu),
           "after that following CCI copy the loop continues while the count differs from the loaded word");
    expect(cci::cciCallFollowLeaveZero(0u)
               && !cci::cciCallFollowLeaveZero(1u)
               && !cci::cciCallFollowLeaveZero(0xffu)
               && !cci::cciCallFollowLeaveZero(0x100u),
           "after that CCI loop the same zero is stored through the first argument");
    expect(cci::cciCallFollowLeaveZeroAgain(0u)
               && !cci::cciCallFollowLeaveZeroAgain(1u)
               && !cci::cciCallFollowLeaveZeroAgain(0xffu)
               && !cci::cciCallFollowLeaveZeroAgain(0x100u),
           "after that CCI store the same zero is stored again");
    expect(cci::cciCallFollowLeaveCounts(1u, 0u)
               && cci::cciCallFollowLeaveCounts(2u, 1u)
               && cci::cciCallFollowLeaveCounts(0x100u, 0xffu)
               && cci::cciCallFollowLeaveCounts(0u, 0xffffffffu)
               && !cci::cciCallFollowLeaveCounts(0xffu, 0xffu)
               && !cci::cciCallFollowLeaveCounts(0xffffffffu, 0xffffffffu),
           "after that repeated CCI store the count grows by 1");
    expect(cci::cciCallFollowLeaveCountByte(0u, 0u)
               && cci::cciCallFollowLeaveCountByte(1u, 1u)
               && cci::cciCallFollowLeaveCountByte(0u, 0x100u)
               && cci::cciCallFollowLeaveCountByte(0xffu, 0xffu)
               && cci::cciCallFollowLeaveCountByte(0xffu, 0x1ffu)
               && !cci::cciCallFollowLeaveCountByte(0x100u, 0x100u)
               && !cci::cciCallFollowLeaveCountByte(0u, 1u),
           "after that repeated CCI growth the count keeps the low eight bits");
    expect(cci::cciCallFollowLeaveCopied(0u, 0u)
               && cci::cciCallFollowLeaveCopied(1u, 1u)
               && cci::cciCallFollowLeaveCopied(0xffu, 0xffu)
               && !cci::cciCallFollowLeaveCopied(1u, 0u)
               && !cci::cciCallFollowLeaveCopied(0u, 1u)
               && !cci::cciCallFollowLeaveCopied(0x100u, 0xffu),
           "after that repeated CCI growth that byte is copied to the count");
    expect(cci::cciCallFollowLeaveBelow(0u)
               && cci::cciCallFollowLeaveBelow(1u)
               && !cci::cciCallFollowLeaveBelow(2u)
               && !cci::cciCallFollowLeaveBelow(0xffu)
               && !cci::cciCallFollowLeaveBelow(0x100u)
               && !cci::cciCallFollowLeaveBelow(0xffffffffu),
           "after that CCI copy the loop continues while the byte is below 2");
    expect(cci::cciCallFollowLeavePositive(1u)
               && cci::cciCallFollowLeavePositive(2u)
               && cci::cciCallFollowLeavePositive(0x7fffffffu)
               && !cci::cciCallFollowLeavePositive(0u)
               && !cci::cciCallFollowLeavePositive(0xffffffffu)
               && !cci::cciCallFollowLeavePositive(0x80000000u),
           "after the below-2 CCI loop the path continues while the loaded word is positive");
    expect(cci::cciCallFollowPositiveZero(0u)
               && !cci::cciCallFollowPositiveZero(1u)
               && !cci::cciCallFollowPositiveZero(0xffu)
               && !cci::cciCallFollowPositiveZero(0x100u),
           "on that positive CCI stay the same zero is stored");
    expect(cci::cciCallFollowPositiveCounts(1u, 0u)
               && cci::cciCallFollowPositiveCounts(2u, 1u)
               && cci::cciCallFollowPositiveCounts(0x100u, 0xffu)
               && cci::cciCallFollowPositiveCounts(0u, 0xffffffffu)
               && !cci::cciCallFollowPositiveCounts(0xffu, 0xffu)
               && !cci::cciCallFollowPositiveCounts(0xffffffffu, 0xffffffffu),
           "after that positive CCI store the count grows by 1");
    expect(cci::cciCallFollowPositiveCountByte(0u, 0u)
               && cci::cciCallFollowPositiveCountByte(1u, 1u)
               && cci::cciCallFollowPositiveCountByte(0u, 0x100u)
               && cci::cciCallFollowPositiveCountByte(0xffu, 0xffu)
               && cci::cciCallFollowPositiveCountByte(0xffu, 0x1ffu)
               && !cci::cciCallFollowPositiveCountByte(0x100u, 0x100u)
               && !cci::cciCallFollowPositiveCountByte(0u, 1u),
           "after that positive CCI growth the count keeps the low eight bits");
    expect(cci::cciCallFollowPositiveIndex(0u, 0u)
               && cci::cciCallFollowPositiveIndex(1u, 1u)
               && cci::cciCallFollowPositiveIndex(0xffu, 0xffu)
               && !cci::cciCallFollowPositiveIndex(1u, 0u)
               && !cci::cciCallFollowPositiveIndex(0u, 1u)
               && !cci::cciCallFollowPositiveIndex(0x100u, 0xffu),
           "after that positive CCI growth that byte is copied to the index");
    expect(cci::cciCallFollowPositiveBelow(0u, 1u)
               && cci::cciCallFollowPositiveBelow(1u, 2u)
               && cci::cciCallFollowPositiveBelow(0xffu, 0x100u)
               && cci::cciCallFollowPositiveBelow(5u, 0x7fffffffu)
               && !cci::cciCallFollowPositiveBelow(1u, 1u)
               && !cci::cciCallFollowPositiveBelow(2u, 1u)
               && !cci::cciCallFollowPositiveBelow(0u, 0u)
               && !cci::cciCallFollowPositiveBelow(0u, 0xffffffffu)
               && !cci::cciCallFollowPositiveBelow(1u, 0x80000000u),
           "after that positive CCI copy the loop continues while the count is below the loaded word");
    expect(cci::cciCallFollowPositiveReturns(),
           "after that CCI compare the path returns");
    expect(cci::cciCallTailZero(0u)
               && !cci::cciCallTailZero(1u)
               && !cci::cciCallTailZero(0xffu)
               && !cci::cciCallTailZero(0xffffffffu),
           "a zero is passed as the second CCI argument");
    expect(cci::cciCallTailContinues(),
           "after that CCI pass the path continues by a call");
    expect(cci::cciCallThirdStores(0u, 0u)
               && cci::cciCallThirdStores(1u, 1u)
               && cci::cciCallThirdStores(0xffffffffu, 0xffffffffu)
               && !cci::cciCallThirdStores(0u, 1u)
               && !cci::cciCallThirdStores(1u, 0u)
               && !cci::cciCallThirdStores(0xffu, 0x100u),
           "the third CCI argument is stored");
    expect(cci::cciCallFirstKept(0u, 0u)
               && cci::cciCallFirstKept(1u, 1u)
               && cci::cciCallFirstKept(0xffffffffu, 0xffffffffu)
               && !cci::cciCallFirstKept(0u, 1u)
               && !cci::cciCallFirstKept(1u, 0u)
               && !cci::cciCallFirstKept(0xffu, 0x100u),
           "the first CCI argument is kept");
    expect(cci::cciCallHighBitLimit(0x7fffffffu)
               && !cci::cciCallHighBitLimit(0x80000000u)
               && !cci::cciCallHighBitLimit(0u)
               && !cci::cciCallHighBitLimit(0xffffffffu),
           "the CCI limit is the bitwise not of the high bit");
    expect(cci::cciCallLimitSkips(0u)
               && !cci::cciCallLimitSkips(1u)
               && !cci::cciCallLimitSkips(0xffu)
               && !cci::cciCallLimitSkips(0xffffffffu),
           "after that CCI limit the second argument skips when it is zero");
    expect(cci::cciCallLimitHigh(0x80000000u)
               && cci::cciCallLimitHigh(0xffffffffu)
               && !cci::cciCallLimitHigh(0x7fffffffu)
               && !cci::cciCallLimitHigh(0u)
               && !cci::cciCallLimitHigh(1u),
           "after that CCI skip a value above the limit takes the high path");
    expect(cci::cciCallLimitLowDecreases(1u, 0u)
               && cci::cciCallLimitLowDecreases(2u, 1u)
               && cci::cciCallLimitLowDecreases(0u, 0xffffffffu)
               && cci::cciCallLimitLowDecreases(0x80000000u, 0x7fffffffu)
               && !cci::cciCallLimitLowDecreases(1u, 1u)
               && !cci::cciCallLimitLowDecreases(0u, 0u),
           "on the low CCI path the value is decreased by 1");
    expect(cci::cciCallLimitLowCopied(0u, 0u)
               && cci::cciCallLimitLowCopied(1u, 1u)
               && cci::cciCallLimitLowCopied(0xffffffffu, 0xffffffffu)
               && cci::cciCallLimitLowCopied(0x7fffffffu, 0x7fffffffu)
               && !cci::cciCallLimitLowCopied(0u, 1u)
               && !cci::cciCallLimitLowCopied(2u, 1u),
           "after that CCI decrease the decreased value is copied");
    expect(cci::cciCallLimitLowPrepares(),
           "after that CCI copy an address is prepared");
    expect(cci::cciCallLimitLowContinues(),
           "after that CCI preparation the path continues by a call");
    expect(cci::cciCallLimitLowNegative(0xffffffffu)
               && cci::cciCallLimitLowNegative(0x80000000u)
               && !cci::cciCallLimitLowNegative(0u)
               && !cci::cciCallLimitLowNegative(1u)
               && !cci::cciCallLimitLowNegative(0x7fffffffu),
           "after that CCI call a negative result takes the branch");
    expect(cci::cciCallLimitLowHigher(2u, 1u)
               && cci::cciCallLimitLowHigher(0xffffffffu, 0u)
               && cci::cciCallLimitLowHigher(0x80000000u, 0x7fffffffu)
               && !cci::cciCallLimitLowHigher(1u, 1u)
               && !cci::cciCallLimitLowHigher(0u, 0u)
               && !cci::cciCallLimitLowHigher(0u, 1u)
               && !cci::cciCallLimitLowHigher(1u, 0xffffffffu)
               && !cci::cciCallLimitLowHigher(0x7fffffffu, 0x80000000u),
           "on that CCI stay a result above the decreased value takes the high path");
    expect(cci::cciCallLimitLowDiffers(0u, 1u)
               && cci::cciCallLimitLowDiffers(1u, 2u)
               && cci::cciCallLimitLowDiffers(0xffffffffu, 0u)
               && !cci::cciCallLimitLowDiffers(0u, 0u)
               && !cci::cciCallLimitLowDiffers(1u, 1u)
               && !cci::cciCallLimitLowDiffers(0x7fffffffu, 0x7fffffffu),
           "on that low CCI path a differing result leaves");
    expect(cci::cciCallLimitLowEqualZero(0u)
               && !cci::cciCallLimitLowEqualZero(1u)
               && !cci::cciCallLimitLowEqualZero(0xffu)
               && !cci::cciCallLimitLowEqualZero(0xffffffffu),
           "on that equal CCI fall-through a zero byte is stored");
    expect(cci::cciCallLimitLowEqualContinues(),
           "after that stored CCI zero the path continues");
    expect(cci::cciCallLimitJoinSkips(0u)
               && !cci::cciCallLimitJoinSkips(1u)
               && !cci::cciCallLimitJoinSkips(0xffffffffu)
               && !cci::cciCallLimitJoinSkips(0x7fffffffu),
           "after that CCI continuation a missing kept argument skips");
    expect(cci::cciCallLimitJoinCopies(0u, 0u)
               && cci::cciCallLimitJoinCopies(~0x80000000u, ~0x80000000u)
               && cci::cciCallLimitJoinCopies(1u, 1u)
               && !cci::cciCallLimitJoinCopies(0u, 1u)
               && !cci::cciCallLimitJoinCopies(1u, 0u),
           "on that CCI stay the limit is copied");
    expect(cci::cciCallLimitJoinClears(0u)
               && !cci::cciCallLimitJoinClears(1u)
               && !cci::cciCallLimitJoinClears(0xffffffffu),
           "after that copied CCI limit a zero is set");
    expect(cci::cciCallLimitJoinSignByte(0u) == 0u
               && cci::cciCallLimitJoinSignByte(0x7fu) == 0x7fu
               && cci::cciCallLimitJoinSignByte(0x80u) == 0xffffff80u
               && cci::cciCallLimitJoinSignByte(0xffu) == 0xffffffffu
               && cci::cciCallLimitJoinSignByte(0x100u) == 0u,
           "after that set CCI zero a signed byte is loaded");
    expect(cci::cciCallLimitJoinByteSkips(0u)
               && !cci::cciCallLimitJoinByteSkips(1u)
               && !cci::cciCallLimitJoinByteSkips(0xffffffffu)
               && !cci::cciCallLimitJoinByteSkips(0xffffff80u),
           "a zero signed CCI byte skips the walk body");
    expect(cci::cciCallLimitJoinDecreases(5u, 4u)
               && cci::cciCallLimitJoinDecreases(1u, 0u)
               && cci::cciCallLimitJoinDecreases(0u, 0xffffffffu)
               && !cci::cciCallLimitJoinDecreases(5u, 5u)
               && !cci::cciCallLimitJoinDecreases(0u, 0u),
           "after that loaded CCI byte the limit is decreased by 1");
    expect(cci::cciCallLimitJoinWalkRepeats(1u)
               && cci::cciCallLimitJoinWalkRepeats(0xffffffffu)
               && !cci::cciCallLimitJoinWalkRepeats(0u),
           "while the CCI walk limit is nonzero the walk repeats");
    expect(cci::cciCallLimitJoinRemainderHigh(1u)
               && cci::cciCallLimitJoinRemainderHigh(0xffffffffu)
               && !cci::cciCallLimitJoinRemainderHigh(0u),
           "after the CCI walk a nonzero remaining limit takes the other path");
    expect(cci::cciCallLimitJoinExhaustZero(0u)
               && !cci::cciCallLimitJoinExhaustZero(1u)
               && !cci::cciCallLimitJoinExhaustZero(0xffffffffu),
           "on that exhausted CCI stay zero is set");
    expect(cci::cciCallLimitJoinRemainderDiff(0x7fffffffu, ~0x80000000u, 0u)
               && cci::cciCallLimitJoinRemainderDiff(0x7ffffffeu, ~0x80000000u, 1u)
               && cci::cciCallLimitJoinRemainderDiff(0u, 5u, 5u)
               && !cci::cciCallLimitJoinRemainderDiff(0u, ~0x80000000u, 0u)
               && !cci::cciCallLimitJoinRemainderDiff(1u, 5u, 5u),
           "on the other CCI path the limit minus the remainder is formed");
    expect(cci::cciCallLimitJoinRemainderContinues(),
           "after that CCI difference the path continues");
    expect(cci::cciCallLimitJoinRemainderCompares(0u)
               && !cci::cciCallLimitJoinRemainderCompares(1u)
               && !cci::cciCallLimitJoinRemainderCompares(0xffffffffu)
               && !cci::cciCallLimitJoinRemainderCompares(0x80000000u),
           "after that CCI continuation a register is compared with zero");
    expect(cci::cciCallLimitJoinRemainderKeeps(0x80000000u, 5u) == 0u
               && cci::cciCallLimitJoinRemainderKeeps(0xffffffffu, 5u) == 0u
               && cci::cciCallLimitJoinRemainderKeeps(0xffffffffu, 0u) == 0u
               && cci::cciCallLimitJoinRemainderKeeps(0u, 5u) == 5u
               && cci::cciCallLimitJoinRemainderKeeps(1u, 0xffffffffu) == 0xffffffffu
               && cci::cciCallLimitJoinRemainderKeeps(0x7fffffffu, 0u) == 0u,
           "a negative CCI compare stores zero and otherwise leaves the value");
    expect(cci::cciCallLimitJoinRemainderReturns(0u) == 0u
               && cci::cciCallLimitJoinRemainderReturns(5u) == 5u
               && cci::cciCallLimitJoinRemainderReturns(0xffffffffu) == 0xffffffffu
               && cci::cciCallLimitJoinRemainderReturns(0x80000000u) == 0x80000000u,
           "that stored CCI value moves into the return register before the epilogue");
    expect(cci::cciCallLimitJoinRemainderPops(),
           "the CCI epilogue pops the saved registers before the return");
    expect(cci::cciCallLimitJoinPathReturns(),
           "the path returns after the CCI epilogue pop");
    expect(cci::cciNextFunctionSavesFrame(),
           "the next function saves the frame and the link");
    cci::u32 group = 7u;
    cci::u32 obit = 7u;
    expect(cci::kOpcode3Group == 32u
               && cci::opcode3Group(0u, &group, &obit) && group == 0u && obit == 1u
               && cci::opcode3Group(31u, &group, &obit) && group == 0u && obit == 0x80000000u
               && cci::opcode3Group(32u, &group, &obit) && group == 1u && obit == 1u
               && cci::opcode3Group(0x3fffu, &group, &obit) && group == 511u && obit == 0x80000000u
               && !cci::opcode3Group(0x4000u, &group, &obit) && group == 0u && obit == 0u
               && !cci::opcode3Group(0u, 0, &obit)
               && !cci::opcode3Group(0u, &group, 0),
           "an opcode-3 index lands in groups of 32");
    cci::u32 stepWords[2] = {9u, 9u};
    cci::u32 stepCount = 9u;
    expect(cci::packStep8(1u, 1u, 0x11u, 0xaau, 0x22u, 0xbbu, stepWords, &stepCount)
               && stepCount == 1u && stepWords[0] == 0x00221129u && stepWords[1] == 0u
               && cci::packStep8(1u, 2u, 0x11u, 0xaau, 0x22u, 0xbbu, stepWords, &stepCount)
               && stepCount == 1u && stepWords[0] == 0x22bb1139u
               && cci::packStep8(2u, 1u, 0x11u, 0xaau, 0x22u, 0xbbu, stepWords, &stepCount)
               && stepCount == 1u && stepWords[0] == 0x2211aa39u && stepWords[1] == 0u
               && cci::packStep8(2u, 2u, 0x11u, 0xaau, 0x22u, 0xbbu, stepWords, &stepCount)
               && stepCount == 2u && stepWords[0] == 0xbb11aa49u && stepWords[1] == 0x22u
               && cci::packStep8(1u, 1u, 0x111u, 0u, 0x222u, 0u, stepWords, &stepCount)
               && stepCount == 1u && stepWords[0] == 0x00221129u
               && !cci::packStep8(0u, 1u, 0u, 0u, 0u, 0u, stepWords, &stepCount)
               && stepCount == 0u && stepWords[0] == 0u && stepWords[1] == 0u
               && !cci::packStep8(3u, 1u, 0u, 0u, 0u, 0u, stepWords, &stepCount)
               && !cci::packStep8(1u, 0u, 0u, 0u, 0u, 0u, stepWords, &stepCount)
               && !cci::packStep8(1u, 3u, 0u, 0u, 0u, 0u, stepWords, &stepCount)
               && !cci::packStep8(1u, 1u, 0u, 0u, 0u, 0u, 0, &stepCount)
               && !cci::packStep8(1u, 1u, 0u, 0u, 0u, 0u, stepWords, 0),
           "the step-switch type 8 packs one word, or two when the counts sum to 4");
    expect(cci::packType0x100(0u, 0u, &word) && word == 0x16u
               && cci::packType0x100(0u, 1u, &word) && word == 0x1016u
               && cci::packType0x100(1u, 1u, &word) && word == 0x2026u
               && cci::packType0x100(4u, 1u, &word) && word == 0x10106u
               && !cci::packType0x100(5u, 0u, &word) && word == 0u
               && !cci::packType0x100(0u, 2u, &word) && word == 0u
               && !cci::packType0x100(0u, 0u, 0),
           "a type-0x100 command sets bits 1 and 2 and clears bits 0 and 3");
    expect(cci::packFixed(5u, &word) && word == 5u
               && cci::packFixed(6u, &word) && word == 6u
               && cci::packFixed(7u, &word) && word == 7u
               && !cci::packFixed(0u, &word) && word == 0u
               && !cci::packFixed(4u, &word) && word == 0u
               && !cci::packFixed(8u, &word)
               && !cci::packFixed(6u, 0),
           "the builder stores 5, 6, and 7 as whole words");
    expect(cci::packChunk(1u, &word) && word == 0x1au
               && cci::packChunk(0x10u, &word) && word == 0x10au
               && cci::packChunk(0xffffu, &word) && word == 0xffffau
               && !cci::packChunk(0u, &word) && word == 0u
               && !cci::packChunk(0x10000u, &word) && word == 0u
               && !cci::packChunk(1u, 0),
           "a chunk word shifts the length and keeps low bits 0xA");
    expect(cci::packSelect4(1u, &word) && word == 0x14u
               && cci::packSelect4(5u, &word) && word == 0x14u
               && cci::packSelect5(1u, &word) && word == 0x15u
               && cci::packSelect5(2u, &word) && word == 0x25u
               && !cci::packSelect4(0u, 0) && !cci::packSelect5(0u, 0),
           "a select word keeps two field bits beside 4 or 5");
    expect(cci::packNibble(0u, &word) && word == 0x308u
               && cci::packNibble(0xfu, &word) && word == 0x3f8u
               && cci::packNibble(0x1fu, &word) && word == 0x3f8u
               && !cci::packNibble(0u, 0),
           "a nibble word keeps four bits beside 0x308");
    expect(cci::packType4(1u, 0u, &word) && word == 2u
               && cci::packType4(1u, 1u, &word) && word == 0x12u
               && cci::packType4(2u, 5u, &word) && word == 0xa2u
               && cci::packType4(1u, 0xc65d40u, &word) && word == 0xc65d402u
               && cci::packType4(0xffffffffu, 1u, &word) && word == 0xfffffff2u
               && !cci::packType4(0u, 1u, &word) && word == 0u
               && !cci::packType4(1u, 0xc65d41u, &word) && word == 0u
               && !cci::packType4(0x10001u, 0x10000u, &word) && word == 0u
               && !cci::packType4(1u, 0u, 0),
           "a type-4 command shifts a 32-bit product and keeps low bits 2");
    expect(cci::kType4Scale == 192u && cci::kCommandByteLimit == 16u
               && cci::packType4(cci::kType4Scale, 1u, &word) && word == 0xc02u
               && cci::packType4(cci::kType4Scale, 0xc65d40u, &word) && word == 0x4c5f0002u
               && !cci::packType1(16u, 0u, &word) && word == 0u
               && !cci::packType0x20(16u, &word) && word == 0u
               && cci::packType4(1u, 1u, &word) && word == 0x12u,
           "the open path stores scale 192 and refuses a byte at the limit 16");
    expect(cci::type4Quotient(0u) == 0u
               && cci::type4Quotient(1u) == 0u
               && cci::type4Quotient(9u) == 0u
               && cci::type4Quotient(10u) == 1u
               && cci::type4Quotient(1000u) == 100u
               && cci::type4Quotient(0xffffffffu) == 429496729u
               && cci::packType4(cci::kType4Scale, cci::type4Quotient(1u), &word)
               && word == 2u
               && cci::packType4(cci::kType4Scale, cci::type4Quotient(1000u), &word)
               && word == 0x4b002u,
           "flag 0x800 divides the stored type-4 value by 10");
    expect(cci::kChunkThreshold == 11u && cci::kChunkFactor == 10u
               && !cci::chunkSplits(1u, 10u)
               && !cci::chunkSplits(2u, 9u)
               && !cci::chunkSplits(0u, 11u)
               && cci::chunkSplits(1u, 11u)
               && cci::chunkSplits(2u, 10u)
               && !cci::chunkSplits(3u, 9u)
               && !cci::chunkSplits(1u, 0x10000u),
           "a start plus a length above 11 takes the camera-I2C split");
    expect(cci::splitBudget(4u) == 3u
               && cci::splitBudget(5u) == 7u
               && cci::splitBudget(6u) == 10u
               && cci::splitBudget(7u) == 13u
               && cci::splitBudget(8u) == 17u
               && cci::splitBudget(9u) == 20u
               && cci::splitBudget(3u) == 0u
               && cci::splitBudget(0u) == 0x5555554bu
               && cci::splitCovers(6u, 10u)
               && !cci::splitCovers(6u, 11u)
               && cci::splitCovers(5u, 7u)
               && !cci::splitCovers(5u, 8u)
               && !cci::splitCovers(9u, 0x10000u),
           "the split budget counts groups of 3, times 10, plus 3 or 7");
    cci::u32 limit = 7u;
    cci::u32 next = 7u;
    cci::u32 took = 7u;
    expect(cci::chunkPass(1u, 9u, 1u, &limit, &next, &took)
               && limit == 10u && next == 1u && took == 9u
               && cci::chunkPass(1u, 10u, 1u, &limit, &next, &took)
               && limit == 11u && next == 0u && took == 10u
               && cci::chunkPass(1u, 10u, 2u, &limit, &next, &took)
               && limit == 11u && next == 0u && took == 10u
               && cci::chunkPass(2u, 20u, 1u, &limit, &next, &took)
               && limit == 11u && next == 0u && took == 9u
               && cci::chunkPass(1u, 20u, 0u, &limit, &next, &took)
               && limit == 10u && next == 1u && took == 9u
               && cci::chunkPass(0u, 20u, 1u, &limit, &next, &took)
               && limit == 11u && next == 0u && took == 11u
               && cci::chunkPass(2u, 8u, 1u, &limit, &next, &took)
               && limit == 10u && next == 2u && took == 8u
               && !cci::chunkPass(3u, 1u, 1u, &limit, &next, &took)
               && limit == 0u && next == 0u && took == 0u
               && !cci::chunkPass(1u, 0x10000u, 1u, &limit, &next, &took)
               && !cci::chunkPass(1u, 1u, 1u, 0, &next, &took),
           "a long chunk raises the payload limit from 10 to 11");
    expect(cci::type4AppendAccepts(1u, 1u)
               && cci::type4AppendAccepts(2u, 0xffffffffu)
               && cci::type4AppendAccepts(3u, 1u)
               && cci::type4AppendAccepts(0u, 1u)
               && cci::type4AppendAccepts(0u, 10u)
               && !cci::type4AppendAccepts(0u, 11u)
               && !cci::type4AppendAccepts(1u, 0u)
               && !cci::type4AppendAccepts(0u, 0u)
               && !cci::type4AppendAccepts(0x100u, 1u),
           "a type-4 append allows a zero start only through 10 bytes");
    cci::u32 field = 7u;
    cci::u32 source = 7u;
    expect(cci::clockField(100u, 0u, &field, &source) && field == 1u && source == 0u
               && cci::clockField(400u, 0u, &field, &source) && field == 2u && source == 0u
               && cci::clockField(1000u, 0u, &field, &source) && field == 4u && source == 1u
               && cci::clockField(100u, 1u, &field, &source) && field == 8u && source == 0u
               && cci::clockField(400u, 1u, &field, &source) && field == 16u
               && cci::clockField(1000u, 2u, &field, &source) && field == 256u && source == 1u
               && cci::clockField(1000u, 9u, &field, &source) && field == 0x20000000u
               && !cci::clockField(200u, 0u, &field, &source) && field == 0u && source == 0u
               && !cci::clockField(400u, 10u, &field, &source)
               && !cci::clockField(100u, 0u, 0, &source)
               && !cci::clockField(100u, 0u, &field, 0),
           "the camera-I2C clock accepts 100, 400, and 1000");
    expect(cci::clockBusy(0u, 0x3u)
               && !cci::clockBusy(0u, 0x1u)
               && !cci::clockBusy(0u, 0x2u)
               && !cci::clockBusy(0u, 0u)
               && cci::clockBusy(1u, 0xcu)
               && !cci::clockBusy(1u, 0x4u)
               && !cci::clockBusy(1u, 0x8u)
               && !cci::clockBusy(1u, 0x3u)
               && cci::clockBusy(2u, 0x3u)
               && !cci::clockBusy(2u, 0xcu)
               && cci::clockBusy(9u, 0xffffffffu)
               && cci::clockBusy(10u, 0x3u)
               && !cci::clockBusy(10u, 0x1u),
           "master 1 is busy when bits 2 and 3 are both set");
    expect(cci::clockSkips(0u, 100u, 0u, 1u)
               && !cci::clockSkips(0u, 100u, 0u, 2u)
               && cci::clockSkips(0u, 400u, 0u, 2u)
               && cci::clockSkips(0u, 1000u, 0u, 4u)
               && !cci::clockSkips(0u, 1000u, 0u, 1u)
               && cci::clockSkips(0u, 100u, 1u, 8u)
               && cci::clockSkips(0u, 400u, 1u, 16u)
               && cci::clockSkips(0u, 1000u, 1u, 0x20u)
               && cci::clockSkips(0u, 1000u, 9u, 0x20000000u)
               && !cci::clockSkips(1u, 100u, 0u, 1u)
               && !cci::clockSkips(0u, 200u, 0u, 1u)
               && !cci::clockSkips(0u, 100u, 10u, 1u << 30)
               && !cci::clockSkips(0u, 100u, 0u, 0u)
               && cci::clockSkips(0u, 100u, 0u, 0xffffffffu),
           "an unforced clock skips when its own bits are already set");
    expect(cci::clockMerge(0u, 100u, 0u, &field) && field == 1u
               && cci::clockMerge(0u, 400u, 0u, &field) && field == 2u
               && cci::clockMerge(0u, 1000u, 0u, &field) && field == 4u
               && cci::clockMerge(0x20000000u, 400u, 0u, &field) && field == 0x20000002u
               && cci::clockMerge(2u, 100u, 1u, &field) && field == 0xau
               && cci::clockMerge(0x3fu, 1000u, 0u, &field) && field == 0x3cu
               && cci::clockMerge(7u, 100u, 0u, &field) && field == 1u
               && !cci::clockMerge(1u, 200u, 0u, &field) && field == 0u
               && !cci::clockMerge(1u, 100u, 10u, &field)
               && !cci::clockMerge(1u, 100u, 0u, 0),
           "an accepted clock replaces one master's three bits");
    {
        cci::u32 dataWords[3] = {0xaabbccddu, 0x11223344u, 0x55667788u};
        unsigned char got[8] = {};
        expect(cci::unpackRead(dataWords, 1u, 1u, got) && got[0] == 0xccu
                   && cci::unpackRead(dataWords, 1u, 3u, got)
                   && got[0] == 0xccu && got[1] == 0xbbu && got[2] == 0xaau
                   && cci::unpackRead(dataWords, 2u, 4u, got)
                   && got[3] == 0x44u
                   && cci::unpackRead(dataWords, 3u, 8u, got)
                   && got[4] == 0x33u && got[5] == 0x22u && got[6] == 0x11u
                   && got[7] == 0x88u
                   && !cci::unpackRead(dataWords, 1u, 4u, got)
                   && !cci::unpackRead(dataWords, 3u, 0u, got)
                   && !cci::unpackRead(dataWords, 3u, 16u, got)
                   && !cci::unpackRead(0, 3u, 1u, got)
                   && !cci::unpackRead(dataWords, 3u, 1u, 0),
               "a read copies three bytes from the first data word and four from each later word");
    }
    cci::u32 taken = 99u;
    expect(cci::kChunkCap == 15u
               && cci::clampChunk(1u, 1u, &taken) && taken == 1u
               && cci::clampChunk(2u, 15u, &taken) && taken == 15u
               && cci::clampChunk(1u, 16u, &taken) && taken == 15u
               && cci::clampChunk(2u, 0xffffu, &taken) && taken == 15u
               && cci::packChunk(taken, &word) && word == 0xfau
               && !cci::clampChunk(0u, 10u, &taken) && taken == 0u
               && !cci::clampChunk(3u, 10u, &taken)
               && !cci::clampChunk(1u, 0u, &taken)
               && !cci::clampChunk(1u, 0x10000u, &taken)
               && !cci::clampChunk(1u, 8u, 0),
           "a camera-I2C chunk takes at most 15 bytes of the length");
    {
        cci::u32 words[3] = {1u, 1u, 1u};
        cci::u32 nwords = 7u;
        cci::u32 used = 7u;
        const unsigned char five[] = {0xaau, 0xbbu, 0xccu, 0xddu, 0xeeu};
        const unsigned char one[] = {0x11u};
        const unsigned char two[] = {0x11u, 0x22u};
        unsigned char twenty[20];
        for (int i = 0; i < 20; ++i) {
            twenty[i] = (unsigned char)i;
        }
        expect(cci::packType8(0u, 0u, 0u, 0u, 0u, 0, 0u, words, &nwords, &used)
                   && nwords == 1u && used == 0u && words[0] == 0xbu
                   && cci::packType8(0xabu, 1u, 0u, 0u, 0u, 0, 0u, words, &nwords, &used)
                   && nwords == 1u && used == 0u && words[0] == 0xab1bu
                   && cci::packType8(0x1abu, 2u, 0u, 0u, 0u, 0, 0u, words, &nwords, &used)
                   && nwords == 1u && words[0] == 0xab012bu
                   && cci::packType8(0u, 0u, 5u, 0u, 0u, five, 5u, words, &nwords, &used)
                   && words[0] == 0xccbbaa59u && words[1] == 0xeeddu
                   && nwords == 2u && used == 5u
                   && cci::packType8(0u, 0u, 5u, 0u, 0u, one, 1u, words, &nwords, &used)
                   && words[0] == 0x1119u && nwords == 1u && used == 1u
                   && cci::packType8(0u, 0u, 5u, 0u, 1u, one, 1u, words, &nwords, &used)
                   && words[0] == 0x111bu && nwords == 1u && used == 1u
                   && cci::packType8(0u, 0u, 1u, 1u, 0u, two, 2u, words, &nwords, &used)
                   && words[0] == 0x11f9u && nwords == 1u && used == 1u
                   && !cci::packType8(0u, 0u, 20u, 0u, 0u, twenty, 20u, words, &nwords, &used)
                   && nwords == 0u && used == 0u && words[0] == 0u && words[1] == 0u
                   && !cci::packType8(0u, 12u, 0u, 0u, 0u, 0, 0u, words, &nwords, &used)
                   && !cci::packType8(0u, 0u, 0u, 0u, 0u, 0, 1u, words, &nwords, &used)
                   && !cci::packType8(0u, 0x100u, 0u, 0u, 0u, 0, 0u, words, &nwords, &used)
                   && !cci::packType8(0u, 0u, 0u, 0u, 0u, one, 1u, 0, &nwords, &used),
               "a type-8 payload fills at most three command words");
    }
    expect(cci::storedTiming(100u) == 100u
               && cci::storedTiming(400u) == 400u
               && cci::storedTiming(1000u) == 1000u
               && cci::storedTiming(99u) == 400u
               && cci::storedTiming(1001u) == 400u
               && cci::storedTiming(0u) == 400u
               && cci::storedTiming(0xffffffffu) == 400u,
           "the transfer timing stays inside 100 through 1000");
    {
        cci::u32 start = 9u;
        cci::u32 index = 9u;
        cci::u32 byte16 = 9u;
        expect(cci::selectType8(0u, 0x1abu, 3u, &start, &index, &byte16)
                   && start == 1u && index == 0xabu && byte16 == 0u
                   && cci::selectType8(2u, 0x1abu, 3u, &start, &index, &byte16)
                   && start == 2u && index == 0x1abu && byte16 == 0u
                   && cci::selectType8(0x40u, 0u, 0u, &start, &index, &byte16)
                   && start == 1u && index == 0u && byte16 == 1u
                   && cci::selectType8(0x42u, 0x10u, 1u, &start, &index, &byte16)
                   && start == 2u && byte16 == 1u
                   && !cci::selectType8(0u, 0x1abu, 0x10000u, &start, &index, &byte16)
                   && start == 0u && index == 0u && byte16 == 0u
                   && !cci::selectType8(0u, 0x10000u, 1u, &start, &index, &byte16)
                   && !cci::selectType8(0u, 0u, 0u, 0, &index, &byte16),
               "flag bit 1 widens the type-8 index and bit 0x40 forces low bits 0xB");
    }
    {
        unsigned char one[8] = {0x10, 0x00, 0xaa, 0xbb, 0, 0, 0, 0};
        unsigned char valued[8] = {0x02, 0x00, 0x11, 0x22, 5, 0, 0, 0};
        unsigned char pair[8] = {0x01, 0x00, 0xaa, 0xbb, 10, 0, 0, 0};
        unsigned char chain[24] = {
            0x00, 0x00, 0x11, 0x22, 0, 0, 0, 0,
            0x02, 0x00, 0x33, 0x44, 0, 0, 0, 0,
            0x09, 0x00, 0, 0, 0, 0, 0, 0,
        };
        cci::u32 index = 7u;
        cci::u32 type4 = 7u;
        cci::u32 count = 7u;
        unsigned char out[12];
        expect(cci::gatherShort(0u, 0u, 1u, one, 1u, &index, &type4, 0, &count)
                   && index == 0x10u && type4 == 1u && count == 0u
                   && cci::gatherShort(0u, 0u, 1u, valued, 1u, &index, &type4, 0, &count)
                   && index == 2u && type4 == 5u
                   && cci::gatherShort(2u, 0u, 1u, pair, 1u, &index, &type4, out, &count)
                   && index == 1u && type4 == 10u && count == 2u
                   && out[0] == 0xbbu && out[1] == 0xaau
                   && cci::gatherShort(1u, 0u, 1u, pair, 1u, &index, &type4, out, &count)
                   && count == 1u && out[0] == 0xaau
                   && cci::gatherShort(2u, 0x1000u, 5u, chain, 3u, &index, &type4, out, &count)
                   && count == 4u && out[0] == 0x22u && out[1] == 0x11u
                   && out[2] == 0x44u && out[3] == 0x33u
                   && !cci::gatherShort(3u, 0u, 1u, one, 1u, &index, &type4, out, &count)
                   && index == 0u && type4 == 0u && count == 0u
                   && !cci::gatherShort(2u, 0u, 5u, pair, 1u, &index, &type4, out, &count)
                   && !cci::gatherShort(0u, 0u, 1u, 0, 1u, &index, &type4, 0, &count),
               "a short transfer gathers at most twelve payload bytes");
    }
    cci::u32 left = 7u;
    expect(cci::savedCount(0u, 99u) == 1u
               && cci::savedCount(0x800u, 0u) == 0u
               && cci::savedCount(0x800u, 5u) == 5u
               && cci::savedCount(0x800u, 0x10005u) == 5u
               && cci::savedAfterPass(1u, 10u, 10u, &left) && left == 0u
               && cci::savedAfterPass(5u, 6u, 2u, &left) && left == 2u
               && cci::savedAfterPass(1u, 4u, 2u, &left) && left == 0xffffffffu
               && cci::savedAfterPass(4u, 12u, 1u, &left) && left == 0xfffffff8u
               && !cci::savedAfterPass(1u, 1u, 0u, &left) && left == 0u
               && !cci::savedAfterPass(1u, 0x10000u, 1u, &left)
               && !cci::savedAfterPass(1u, 1u, 0x10000u, &left)
               && !cci::savedAfterPass(1u, 1u, 1u, 0),
           "each write pass subtracts the record count from the saved count");
    expect(!cci::packFixed(0xau, &word) && !cci::packType1(0x20u, 0u, 0),
           "the packer does not accept a chunk opcode as a fixed word");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
