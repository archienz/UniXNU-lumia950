// SPDX-License-Identifier: BSD-2-Clause-Patent
#ifndef GOP_CORE_H
#define GOP_CORE_H

#include <stdint.h>

// The frame DarwinBoot handed this phone: physical 0x400000, 1080 by 1920,
// 32 bits per pixel, 4320 bytes per row. The panel is already scanning it.
namespace gop {

using u32 = uint32_t;

constexpr u32 kFramePhys = 0x400000u;
constexpr u32 kWidth = 1080u;
constexpr u32 kHeight = 1920u;
constexpr u32 kBytesPerPixel = 4u;
constexpr u32 kStride = 4320u;
// Green with the alpha byte set. The two middle bytes are the green channel
// in both BGRA and RGBA, so the colour does not depend on the channel order.
constexpr u32 kGreen = 0xff00ff00u;

constexpr u32 frameBytes()
{
    return kHeight * kStride;
}

// Fill the first `rows` of a 32-bit frame. `stride` is in bytes and may be
// wider than the pixels. A request that would write past `bytes` stores nothing.
bool paintRows(volatile u32 *frame, u32 bytes, u32 stride, u32 width, u32 rows, u32 color);

}

#endif
