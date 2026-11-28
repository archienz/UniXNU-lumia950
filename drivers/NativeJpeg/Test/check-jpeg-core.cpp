// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeJpeg
//       drivers/NativeJpeg/Test/check-jpeg-core.cpp
//       drivers/NativeJpeg/JpegCore.cpp -o build/check-jpeg-core
//   ./build/check-jpeg-core
#include <cstdio>
#include <cstring>

#include "JpegCore.h"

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
    jpeg::u32 version = 99u;

    expect(jpeg::registerInWindow(jpeg::kRegVersion), "the version word is inside the codec window");
    expect(jpeg::kRegVersion == 0u, "the version word is offset 0");
    expect(jpeg::kRegVersion + 4u <= jpeg::kCodecSize, "the window covers the version word");
    expect(!jpeg::registerInWindow(jpeg::kCodecSize), "the end of the window is not a register");
    expect(!jpeg::registerInWindow(1u), "an unaligned offset is refused");
    expect(jpeg::registerInWindow(jpeg::kRegReset) && jpeg::kRegReset == 0x8u
               && jpeg::kRegReset != jpeg::kRegVersion,
           "JPEG_RESET is offset 0x8 and is not this read");

    expect(!jpeg::windowAnswers(jpeg::kEmptyRegister), "all ones is an empty window");
    expect(!jpeg::versionWord(jpeg::kEmptyRegister, &version), "all ones is not a version");
    expect(!jpeg::versionWord(0u, 0), "a null version pointer is refused");
    expect(jpeg::windowAnswers(0u), "zero is a value the window returned");
    expect(jpeg::versionWord(0u, &version) && version == 0u && !jpeg::versionKnown(version),
           "a zero word is not a published version");
    expect(jpeg::versionWord(jpeg::kJpeg8974V1, &version) && version == 0x10000000u
               && jpeg::versionKnown(version),
           "0x10000000 is JPEG 8974 v1");
    expect(jpeg::versionWord(jpeg::kJpeg8974V2, &version) && version == 0x10010000u
               && jpeg::versionKnown(version),
           "0x10010000 is JPEG 8974 v2");
    expect(jpeg::versionWord(jpeg::kJpeg8994, &version) && version == 0x10020000u
               && jpeg::versionKnown(version),
           "0x10020000 is JPEG 8994");
    expect(jpeg::versionWord(0x10030000u, &version) && version == 0x10030000u
               && !jpeg::versionKnown(version),
           "0x10030000 is not a published version");
    expect(!jpeg::versionKnown(jpeg::kEmptyRegister), "all ones is not a published version");
    expect(jpeg::kJpeg8974V1 == 0x10000000u && jpeg::kJpeg8974V2 == 0x10010000u
               && jpeg::kJpeg8994 == 0x10020000u,
           "the published versions are 8974 v1, 8974 v2, and 8994");

    expect(jpeg::kCodecPhys == 0xFDA1C000u && jpeg::kCodecSize == 0x400u,
           "the codec window is 0xfda1c000/0x400");
    expect(jpeg::kVbifPhys == 0xFDA60000u && jpeg::kVbifSize == 0xC30u
               && jpeg::kVbifPhys != jpeg::kCodecPhys,
           "the VBIF window is 0xfda60000/0xc30 and is not mapped");
    expect(jpeg::kDmaPhys == 0xFDAA0000u && jpeg::kDmaSize == 0x400u
               && jpeg::kDmaPhys != jpeg::kCodecPhys,
           "the DMA core is 0xfdaa0000/0x400 and is not mapped");
    expect(std::strcmp(jpeg::kMatch, "qcom,jpeg@fda1c000") == 0,
           "the match string is the codec node name");
    expect(std::strcmp(jpeg::kCompatible, "qcom,jpeg") == 0,
           "the compatible is qcom,jpeg");
    expect(jpeg::kWrittenRung == jpeg::Rung::Identity, "the written rung is identity");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
