// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeQce
//       drivers/NativeQce/Test/check-qce-core.cpp
//       drivers/NativeQce/QceCore.cpp -o build/check-qce-core
//   ./build/check-qce-core
#include <cstdio>
#include <cstring>

#include "QceCore.h"

using qce::u32;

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
    expect(qce::registerInWindow(qce::kRegVersion), "the version is inside the core window");
    expect(qce::kRegVersion == 0x1A000u, "CRYPTO_VERSION_REG is 0x1a000");
    expect(qce::kRegVersion + 4u <= qce::kCoreSize, "the window covers the version word");
    expect(0x1A000u < qce::kRegVersion + 4u, "a 0x1a000 window does not cover the version word");
    expect(qce::registerInWindow(qce::kRegEngines), "the engines word is inside the core window");
    expect(qce::kRegEngines == 0x1A108u, "CRYPTO_ENGINES_AVAIL is 0x1a108");
    expect(qce::registerInWindow(qce::kRegGoproc), "GOPROC is inside the core window");
    expect(qce::kRegGoproc == 0x1A120u && qce::kRegGoproc != qce::kRegVersion,
           "GOPROC is not the version register");
    expect(!qce::registerInWindow(qce::kCoreSize), "the end of the window is not a register");
    expect(!qce::registerInWindow(1u), "an unaligned offset is refused");

    expect(!qce::windowAnswers(qce::kEmptyRegister), "all ones is an empty window");
    expect(qce::windowAnswers(0u), "zero is a value the window returned");
    expect(!qce::crypto5(qce::kEmptyRegister), "all ones is not crypto 5");
    expect(!qce::crypto5(0u), "zero is not crypto 5");
    expect(!qce::crypto5(0x04010002u), "major 4 is not crypto 5");
    expect(qce::crypto5(0x05010002u), "major 5 is crypto 5");

    u32 major = 0xFFFFFFFFu;
    u32 minor = 0xFFFFFFFFu;
    u32 step = 0xFFFFFFFFu;
    expect(qce::revisionOf(0x05010002u, major, minor, step)
               && major == 5u && minor == 1u && step == 2u,
           "minor and step are published for crypto 5");
    major = 9u;
    minor = 9u;
    step = 9u;
    expect(qce::revisionOf(0x05000000u, major, minor, step)
               && major == 5u && minor == 0u && step == 0u,
           "minor 0 and step 0 are a revision");
    major = 0xFFFFFFFFu;
    minor = 0xFFFFFFFFu;
    step = 0xFFFFFFFFu;
    expect(!qce::revisionOf(qce::kEmptyRegister, major, minor, step)
               && major == 0xFFFFFFFFu && minor == 0xFFFFFFFFu && step == 0xFFFFFFFFu,
           "all ones does not publish a revision");
    expect(!qce::revisionOf(0x04010002u, major, minor, step)
               && major == 0xFFFFFFFFu,
           "major 4 does not publish a revision");

    expect(qce::kCorePhys == 0xFD440000u && qce::kCoreSize == 0x20000u,
           "the core window is 0xfd440000/0x20000");
    expect(qce::kBamPhys == 0xFD444000u && qce::kBamSize == 0x9000u && qce::kBamPhys != qce::kCorePhys,
           "the BAM window is 0xfd444000/0x9000");
    expect(qce::kCoreIrq == 236u, "the engine interrupt is SPI 236");
    expect(qce::kCeInstance == 1u && qce::kCeInstance != qce::kQseeInstance,
           "this node is HLOS instance 1");
    expect(qce::kBamPipePair == 2u, "the recorded pipe pair is 2");
    expect(std::strcmp(qce::kCompatible, "qcom,qcrypto") == 0, "the match string is qcom,qcrypto");
    expect(qce::kWrittenRung == qce::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d of %d checks failed\n", failures, checks);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
