// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Command words from the MSM8992 camera-I2C platform builder.
// Nothing here touches hardware or submits a queue. This file is not in
// the kernel archive: the linked driver reads the version word and stops.
#ifndef NATIVE_CCI_COMMAND_H
#define NATIVE_CCI_COMMAND_H

#include "BoardConstants.h"

namespace cci {

// Type field 1. Both values are the bytes the builder loads.
// Bit 0 of the word is set. Bit 0 of the second byte is dropped.
// Bits 1..7 of the second byte land in bits 4..10.
// The low two bits of the first byte land in bits 18..19.
// A value above 255 is not a byte the builder loaded.
bool packType1(u32 first, u32 second, u32 *word);

// Type field 0x20. The low two bits of value land in bits 4..5.
// Bit 0 of the word is set. The builder also refuses a value that is
// not below a limit filled at runtime. This packer does not know that limit.
bool packType0x20(u32 value, u32 *word);

// Type field 0x100. selector is 0..4 and flag is 0 or 1.
// Bits 1 and 2 of the word are set. Bits 0 and 3 are clear.
bool packType0x100(u32 selector, u32 flag, u32 *word);

// Whole words the builder stores on their own: 5, 6, and 7.
bool packFixed(u32 code, u32 *word);

// Chunk word. The low four bits are 0xA. length is 1..65535.
bool packChunk(u32 length, u32 *word);

// Low two bits of field land in bits 4..5. The low bits of the word are 4.
bool packSelect4(u32 field, u32 *word);

// Low two bits of field land in bits 4..5. The low bits of the word are 5.
bool packSelect5(u32 field, u32 *word);

// Low four bits of nibble land in bits 4..7. The low bits of the word are 0x308.
bool packNibble(u32 nibble, u32 *word);

// Type field 4. scale is the builder field at offset 0x18, not a byte of the step.
// value is the step's second word and must be at most 13000000.
// A zero scale is refused. The Windows builder traps on that scale.
// scale * value must fit in 32 bits. The word is the low 32 bits of that
// product shifted left by 4, with the low bits set to 2.
bool packType4(u32 scale, u32 value, u32 *word);

} // namespace cci

#endif
