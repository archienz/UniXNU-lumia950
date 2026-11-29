// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "CciCommand.h"

namespace cci {

namespace {

bool ready(u32 *word)
{
    if (!word) {
        return false;
    }
    *word = 0;
    return true;
}

} // namespace

bool packType1(u32 first, u32 second, u32 *word)
{
    if (!ready(word) || first > 0xffu || second > 0xffu) {
        return false;
    }
    u32 packed = second | ((first & 3u) << 15);
    packed &= ~1u;
    *word = 1u | (packed << 3);
    return true;
}

bool packType0x20(u32 value, u32 *word)
{
    if (!ready(word)) {
        return false;
    }
    *word = 1u | ((value & 3u) << 4);
    return true;
}

bool packType0x100(u32 selector, u32 flag, u32 *word)
{
    if (!ready(word) || selector > 4u || flag > 1u) {
        return false;
    }
    u32 packed = (1u << (selector + 4u)) | (flag << (selector + 12u));
    *word = (packed & ~9u) | 6u;
    return true;
}

bool packFixed(u32 code, u32 *word)
{
    if (!ready(word) || (code != 5u && code != 6u && code != 7u)) {
        return false;
    }
    *word = code;
    return true;
}

bool packChunk(u32 length, u32 *word)
{
    if (!ready(word) || length == 0u || length > 0xffffu) {
        return false;
    }
    *word = (length << 4) | 0xau;
    return true;
}

bool packSelect4(u32 field, u32 *word)
{
    if (!ready(word)) {
        return false;
    }
    *word = ((field & 3u) << 4) | 4u;
    return true;
}

bool packSelect5(u32 field, u32 *word)
{
    if (!ready(word)) {
        return false;
    }
    *word = ((field & 3u) << 4) | 5u;
    return true;
}

bool packNibble(u32 nibble, u32 *word)
{
    if (!ready(word)) {
        return false;
    }
    *word = ((nibble & 0xfu) << 4) | 0x308u;
    return true;
}

bool packType4(u32 scale, u32 value, u32 *word)
{
    if (!ready(word) || scale == 0u || value > 0xc65d40u) {
        return false;
    }
    unsigned long long product = (unsigned long long)scale * value;
    if (product > 0xffffffffull) {
        return false;
    }
    *word = ((u32)product << 4) | 2u;
    return true;
}

} // namespace cci
