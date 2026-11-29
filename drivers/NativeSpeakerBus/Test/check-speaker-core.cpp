// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSpeakerBus
//       drivers/NativeSpeakerBus/Test/check-speaker-core.cpp
//       drivers/NativeSpeakerBus/SpeakerCore.cpp -o build/check-speaker-core
//   ./build/check-speaker-core
#include <cstdio>
#include <cstring>

#include "SpeakerCore.h"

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
    expect(speaker::registerInWindow(speaker::kRegQupHwVersion), "the version is inside the window");
    expect(speaker::kRegQupHwVersion == 0x30u, "the version word is offset 0x30");
    expect(speaker::registerInWindow(speaker::kRegQupConfig) && speaker::kRegQupConfig == 0u,
           "QUP_CONFIG is offset 0");
    expect(speaker::registerInWindow(speaker::kRegQupState) && speaker::kRegQupState == 4u,
           "QUP_STATE is offset 4");
    expect(speaker::registerInWindow(speaker::kRegQupI2cStatus), "I2C status is inside the window");
    expect(speaker::kRegQupI2cStatus == 0x404u && speaker::kRegQupI2cStatus + 4u <= speaker::kQupSize,
           "I2C status is offset 0x404");
    expect(!speaker::registerInWindow(speaker::kQupSize), "the end of the window is not a register");
    expect(!speaker::registerInWindow(1u), "an unaligned offset is refused");
    expect(speaker::kRegQupI2cStatus >= 0x400u, "I2C status sits past a 0x400 window");

    expect(!speaker::windowAnswers(speaker::kEmptyRegister), "all ones is an empty window");
    expect(speaker::windowAnswers(0u), "zero is a value the window returned");
    expect(speaker::miniCoreIsI2c(speaker::kQupMiniCoreI2c), "mini-core 2 is I2C");
    expect(!speaker::miniCoreIsI2c(0u), "a clear mini-core field is not I2C");
    expect(speaker::miniCoreIsI2c(speaker::kQupMiniCoreI2c | 0xFF000u)
               && !speaker::miniCoreIsI2c(speaker::kQupMiniCoreI2c | 0x100u)
               && !speaker::miniCoreIsI2c(0xF00u),
           "bits outside the mini-core field do not change an I2C match");

    expect(speaker::kQupPhys == 0xF9924000u && speaker::kQupSize == 0x1000u,
           "the loudspeaker bus is 0xf9924000/0x1000");
    expect(speaker::kTouchQupPhys == 0xF9923000u && speaker::kTouchQupPhys != speaker::kQupPhys,
           "the touch QUP is a different window");
    expect(speaker::kQupIrq == 96u, "the controller interrupt is SPI 96");
    expect(speaker::kQupClockHz == 100000u, "the bus clock is 100 kHz");
    expect(speaker::kSpeakerAddress == 0x40u, "the amplifier address is 0x40 and this rung does not use it");
    expect(speaker::kSpeakerEnableGpio == 12u && speaker::kSchematicEnableGpio == 144u
               && speaker::kSpeakerEnableGpio != speaker::kSchematicEnableGpio,
           "the enable is PM8994 GPIO 12 and this rung does not raise it");
    expect(speaker::kSpeakerPga == 0x16u, "PGA 0x16 is recorded and this rung does not write it");
    expect(std::strcmp(speaker::kCompatible, "qcom,i2c-msm-v2") == 0,
           "the controller compatible is qcom,i2c-msm-v2");
    expect(std::strcmp(speaker::kSpeakerCompatible, "ti,tas2552") == 0,
           "the amplifier compatible is ti,tas2552");
    expect(speaker::kWrittenRung == speaker::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
