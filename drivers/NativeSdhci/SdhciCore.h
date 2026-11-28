// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Host-testable part of the Lumia 950 eMMC driver: the arithmetic and the
// table decoding. Nothing here touches hardware, IOKit or XNU, so it compiles
// and runs on the build host (drivers/NativeSdhci/Test/check-sdhci-core.cpp).
#ifndef NATIVE_SDHCI_CORE_H
#define NATIVE_SDHCI_CORE_H

#include "SdhciTypes.h"

namespace sdhci {

// Decoded CSD. eMMC parts above 2 GiB report a saturated CSD, so capacity for
// those comes from EXT_CSD (parseExtCsdSectorCount) instead.
struct CsdInfo {
    u32 structure;       // 0: v1.0, 1: v2.0 (SD), 2: v3.0 (eMMC)
    u32 readBlockLen;    // log2 of the block length
    u32 cSize;
    u32 cSizeMult;
    u64 capacityBytes;   // from the CSD alone; 0 when it cannot express it
    bool     saturated;       // structure 2 with C_SIZE at its 12-bit maximum
};

// Decodes a 128-bit CSD as four big-endian words, csd[0] holding bits 127..96.
bool decodeCsd(const u32 csd[4], CsdInfo *out);

// Reads SEC_COUNT (offset 212, little-endian, 512-byte units) from a 512-byte
// EXT_CSD image. Returns 0 when the image cannot describe a usable capacity.
u64 parseExtCsdSectorCount(const u8 extCsd[512]);

// SDHCI 3.0 clock arithmetic: the card clock is base / (2 * divider), with a
// 10-bit divider and 1 as its minimum. Returns 0 when targetHz is unreachable.
u32 clockDivider(u32 baseHz, u32 targetHz);

// Encodes a 10-bit divider into Clock Control bits [7:6] (high two bits) and
// [15:8] (low eight bits), and decodes it back.
u16 encodeDivider(u32 divider);
u32 decodeDivider(u16 clockControl);

// One ADMA2 transfer chunk: a physical address and a length of at most 64 KiB
// in a multiple of 4 bytes.
struct Adma2Chunk {
    u64 phys;
    u32 length;
};

// Writes an ADMA2 descriptor table for the chunks and marks the last descriptor
// as the end. Returns the descriptor count, or 0 on a malformed chunk or when
// the table is too small. Descriptors are 8 bytes each in the host's byte order.
u32 buildAdma2(const Adma2Chunk *chunks, u32 count, u64 *table, u32 tableEntries);

// Capabilities (0x40). The bits are the SDHCI 3.0 set Linux's sdhci.h uses.
struct HostCapabilities {
    bool width8;
    bool adma2;
    bool adma1;
    bool highSpeed;
    bool sdma;
    bool bus64;
};

HostCapabilities decodeCapabilities(u32 capabilities);

// Host Control 1 bits [4:3], the DMA mode the controller will use once a
// transfer sets the DMA bit in Transfer Mode.
enum class DmaSelect {
    Sdma,
    Adma1,
    Adma2,
    Adma64,
};

DmaSelect decodeDmaSelect(u8 hostControl1);

// The standard-register half of an ADMA2 read. addressHigh is always 0: the
// descriptors this driver builds carry 32-bit addresses. Nothing here is a
// QSDCC vendor register.
struct Adma2Program {
    u32 address;
    u32 addressHigh;
    u8  hostControl1;
    u16 transferMode;
    u16 blockSize;
    u16 blockCount;
};

// Builds the register values for a 32-bit ADMA2 read of `blockCount` blocks of
// `blockBytes`, using the descriptor table at `tablePhys`. Refuses a controller
// that does not advertise ADMA2, a table that is not an 8-byte-aligned 32-bit
// address, a zero block count, and a block size outside the 12-bit field. The
// caller's other Host Control 1 bits (bus width, high speed)
// are kept; only the DMA-select field changes.
bool programAdma2Read(u32 capabilities, u8 hostControl1, u64 tablePhys,
                      u16 blockBytes, u16 blockCount, Adma2Program *out);

// Writes that program into an image of the HC window: block size, block count,
// the ADMA system address, Host Control 1 and Transfer Mode. Clock, power and
// the command register are left alone. A zero address, a non-zero high half or
// a window that does not cover 0x5C writes nothing.
bool applyAdma2Program(u8 *window, u32 windowBytes, const Adma2Program &program);

// Last valid 512-byte LBA of a medium, or 0 for an empty one.
u64 maxValidLba(u64 capacityBytes);

} // namespace sdhci

#endif // NATIVE_SDHCI_CORE_H
