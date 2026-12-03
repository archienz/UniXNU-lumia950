#!/usr/bin/env python3
"""Paint a blue band from the kernel's first instruction.

DarwinBoot paints the top sixteenth of the framebuffer green and then
branches to _start with the MMU off. _start is one branch followed by
zero words. This replaces that branch with a stub that stores a blue
band in the next sixteenth of the same frame, then takes the original
branch. A blue band means the kernel entry ran.
"""

import argparse
import pathlib
import struct
import sys

ENTRY_VA = 0xFFFFFFF0073E4488
ENTRY_FILE = 0x3E0488
FRAME = 0x400000
ROW_BYTES = 4320
BLUE_ROW = 120  # directly under DarwinBoot's top sixteenth
BLUE_ROWS = 120
BLUE = 0xFF0000FF  # BGRA blue, also blue if the low byte is blue

# Instruction words from the arm64 assembler. The last word is a nop
# replaced with the branch back to the original target.
STUB_WORDS = (
    0xD2800009,  # movz x9, #0
    0xF2A00809,  # movk x9, #0x40, lsl #16
    0xD29D200A,  # movz x10, #0xe900
    0xF2A000EA,  # movk x10, #7, lsl #16
    0x8B0A0129,  # add x9, x9, x10
    0xD2801FEB,  # movz x11, #0xff
    0xF2BFE00B,  # movk x11, #0xff00, lsl #16
    0xD2800F0C,  # movz x12, #120
    0xD280870D,  # movz x13, #1080
    0xAA0903EE,  # mov x14, x9
    0xB80045CB,  # str w11, [x14], #4
    0xF10005AD,  # subs x13, x13, #1
    0x54FFFFC1,  # b.ne .-8
    0xAA0E03E9,  # mov x9, x14
    0xF100058C,  # subs x12, x12, #1
    0x54FFFF21,  # b.ne .-16
    0xD503201F,  # nop, replaced with the branch back
)
STUB = b"".join(struct.pack("<I", word) for word in STUB_WORDS)
ORIGINAL = 0x140006F5
REAL_VA = 0xFFFFFFF0073E605C
REAL_FILE = 0x3E205C
REAL_FIRST = 0xD510109F
MAGENTA_WORDS = (
    0xD2800009,  # movz x9, #0
    0xF2A00809,  # movk x9, #0x40, lsl #16
    0xD29A400A,  # movz x10, #0xd200
    0xF2A001EA,  # movk x10, #0xf, lsl #16
    0x8B0A0129,  # add x9, x9, x10
    0xD2801FEB,  # movz x11, #0xff
    0xF2BFFFEB,  # movk x11, #0xffff, lsl #16
    0xD2800F0C,  # movz x12, #120
    0xD280870D,  # movz x13, #1080
    0xAA0903EE,  # mov x14, x9
    0xB80045CB,  # str w11, [x14], #4
    0xF10005AD,  # subs x13, x13, #1
    0x54FFFFC1,  # b.ne .-8
    0xAA0E03E9,  # mov x9, x14
    0xF100058C,  # subs x12, x12, #1
    0x54FFFF21,  # b.ne .-16
    REAL_FIRST,  # the displaced first instruction of the real start
    0xD503201F,  # nop, replaced with the branch back
)


def branch(here: int, target: int) -> int:
    delta = target - here
    if delta % 4 or not -(1 << 27) <= delta < (1 << 27):
        raise SystemExit(f"branch from {here:#x} to {target:#x} does not fit")
    return 0x14000000 | ((delta // 4) & 0x03FFFFFF)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("kernel")
    args = parser.parse_args()
    path = pathlib.Path(args.kernel)
    data = bytearray(path.read_bytes())
    word = struct.unpack_from("<I", data, ENTRY_FILE)[0]
    if word != ORIGINAL:
        raise SystemExit(f"{path}: entry is {word:#x}, expected {ORIGINAL:#x}")
    zeros = data[ENTRY_FILE + 4 : ENTRY_FILE + 4 + len(STUB)]
    if any(zeros):
        raise SystemExit(f"{path}: the entry padding is not empty")

    stub_va = ENTRY_VA + 4
    back_va = stub_va + len(STUB) - 4
    original_target = ENTRY_VA + ((ORIGINAL & 0x03FFFFFF) << 2)
    stub = bytearray(STUB)
    struct.pack_into("<I", stub, len(stub) - 4, branch(back_va, original_target))
    data[ENTRY_FILE : ENTRY_FILE + 4] = struct.pack("<I", branch(ENTRY_VA, stub_va))
    data[ENTRY_FILE + 4 : ENTRY_FILE + 4 + len(stub)] = stub

    magenta = bytearray(b"".join(struct.pack("<I", word) for word in MAGENTA_WORDS))
    magenta_file = ENTRY_FILE + 4 + len(stub)
    magenta_va = ENTRY_VA + 4 + len(stub)
    if any(data[magenta_file : magenta_file + len(magenta)]):
        raise SystemExit(f"{path}: no empty room for the second band")
    back_va = magenta_va + len(magenta) - 4
    struct.pack_into("<I", magenta, len(magenta) - 4, branch(back_va, REAL_VA + 4))
    real = struct.unpack_from("<I", data, REAL_FILE)[0]
    if real != REAL_FIRST:
        raise SystemExit(f"{path}: real start is {real:#x}, expected {REAL_FIRST:#x}")
    data[REAL_FILE : REAL_FILE + 4] = struct.pack("<I", branch(REAL_VA, magenta_va))
    data[magenta_file : magenta_file + len(magenta)] = magenta
    path.write_bytes(data)
    print(f"blue band at physical {FRAME:#x}, row {BLUE_ROW}, {BLUE_ROWS} rows")
    print(f"magenta band under it, then the real start at {REAL_VA:#x}")
    print(f"blue stub returns to {original_target:#x}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
