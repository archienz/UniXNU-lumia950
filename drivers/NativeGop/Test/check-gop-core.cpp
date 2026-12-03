// SPDX-License-Identifier: BSD-2-Clause-Patent
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeGop
//       drivers/NativeGop/Test/check-gop-core.cpp
//       drivers/NativeGop/GopCore.cpp -o build/check-gop-core
#include <cstdint>
#include <cstdio>
#include <vector>

#include "GopCore.h"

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
    expect(gop::kWidth * gop::kBytesPerPixel == gop::kStride,
           "the measured row is exactly 1080 pixels");
    expect(gop::kFramePhys == 0x400000u && gop::frameBytes() == 1920u * 4320u,
           "the measured frame is 0x400000 and 1920 rows");
    expect((gop::kGreen & 0x0000ff00u) == 0x0000ff00u
               && (gop::kGreen & 0x00ff0000u) == 0u
               && (gop::kGreen & 0x000000ffu) == 0u,
           "the stored word is green in either channel order");

    constexpr gop::u32 kWidth = 4;
    constexpr gop::u32 kStride = 24;
    constexpr gop::u32 kRows = 3;
    std::vector<gop::u32> frame((kRows * kStride) / sizeof(gop::u32), 0x11111111u);
    expect(gop::paintRows(frame.data(), static_cast<gop::u32>(frame.size() * sizeof(gop::u32)),
                          kStride, kWidth, 2u, gop::kGreen),
           "two rows fit in the buffer");
    bool painted = true;
    bool spared = true;
    for (gop::u32 row = 0; row < 2; ++row) {
        for (gop::u32 column = 0; column < kWidth; ++column) {
            painted = painted && frame[row * (kStride / 4u) + column] == gop::kGreen;
        }
        spared = spared && frame[row * (kStride / 4u) + kWidth] == 0x11111111u;
    }
    expect(painted, "each painted pixel is the green word");
    expect(spared && frame[2u * (kStride / 4u)] == 0x11111111u,
           "the row padding and the next row stay unchanged");
    expect(!gop::paintRows(frame.data(), kStride, kStride, kWidth, 2u, gop::kGreen),
           "a second row past the buffer stores nothing");

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return 1;
    }
    std::printf("%d checks passed\n", checks);
    return 0;
}
