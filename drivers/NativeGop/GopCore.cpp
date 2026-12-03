// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "GopCore.h"

namespace gop {

bool paintRows(volatile u32 *frame, u32 bytes, u32 stride, u32 width, u32 rows, u32 color)
{
    if (!frame || width == 0u || rows == 0u || stride < width * kBytesPerPixel) {
        return false;
    }
    if (stride % kBytesPerPixel != 0u) {
        return false;
    }
    const uint64_t need = static_cast<uint64_t>(rows) * stride;
    if (need > bytes) {
        return false;
    }

    const u32 step = stride / kBytesPerPixel;
    for (u32 row = 0; row < rows; ++row) {
        volatile u32 *pixel = frame + static_cast<uint64_t>(row) * step;
        for (u32 column = 0; column < width; ++column) {
            pixel[column] = color;
        }
    }
    return true;
}

}
