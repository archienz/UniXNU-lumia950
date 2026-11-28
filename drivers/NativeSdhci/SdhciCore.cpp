// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "SdhciCore.h"
#include "SdhciRegs.h"

namespace sdhci {

bool decodeCsd(const u32 csd[4], CsdInfo *out)
{
    if (!csd || !out) return false;

    const u32 structure   = csd[0] >> 30;
    const u32 readBlockLen = (csd[1] >> 16) & 0xF;
    const u32 cSize        = ((csd[1] & 0x3FF) << 2) | (csd[2] >> 30);
    const u32 cSizeMult    = (csd[2] >> 15) & 0x7;

    if (structure > 2 || readBlockLen > 14) return false;

    CsdInfo info = {};
    info.structure    = structure;
    info.readBlockLen = readBlockLen;
    info.cSize        = cSize;
    info.cSizeMult    = cSizeMult;

    if (structure == 2) {
        // eMMC: capacity counts 512 KiB units, and a 12-bit C_SIZE saturates at
        // 2 GiB. Anything larger is described by EXT_CSD SEC_COUNT instead.
        info.saturated = cSize == 0xFFF;
        info.capacityBytes = info.saturated ? 0 : (static_cast<u64>(cSize) + 1) << 19;
    } else {
        // v1.0/v2.0: (C_SIZE + 1) * 2^(C_SIZE_MULT + 2) * 2^READ_BL_LEN bytes.
        const u64 blocks = static_cast<u64>(cSize) + 1;
        const u64 mult   = static_cast<u64>(1) << (cSizeMult + 2);
        const u64 length = static_cast<u64>(1) << readBlockLen;
        info.capacityBytes = blocks * mult * length;
        info.saturated = false;
    }

    *out = info;
    return true;
}

u64 parseExtCsdSectorCount(const u8 extCsd[512])
{
    if (!extCsd) return 0;
    const u32 sectors = static_cast<u32>(extCsd[212]) |
                             (static_cast<u32>(extCsd[213]) << 8) |
                             (static_cast<u32>(extCsd[214]) << 16) |
                             (static_cast<u32>(extCsd[215]) << 24);
    return static_cast<u64>(sectors) * 512;
}

u32 clockDivider(u32 baseHz, u32 targetHz)
{
    if (!baseHz || !targetHz) return 0;

    // The card clock is base / (2 * divider), so round the divider up to keep
    // the result at or below the target.
    const u64 denominator = static_cast<u64>(targetHz) * 2;
    u64 divider = (static_cast<u64>(baseHz) + denominator - 1) / denominator;
    if (divider < 1) divider = 1;
    if (divider > 1023) return 0;
    return static_cast<u32>(divider);
}

u16 encodeDivider(u32 divider)
{
    divider &= 0x3FF;
    return static_cast<u16>((((divider >> 8) & 0x3) << 6) | ((divider & 0xFF) << 8));
}

u32 decodeDivider(u16 clockControl)
{
    return ((static_cast<u32>(clockControl) >> 6) & 0x3) << 8 |
           ((static_cast<u32>(clockControl) >> 8) & 0xFF);
}

u32 buildAdma2(const Adma2Chunk *chunks, u32 count, u64 *table, u32 tableEntries)
{
    if (!chunks || !count || !table || count > tableEntries) return 0;

    for (u32 index = 0; index < count; ++index) {
        const Adma2Chunk &chunk = chunks[index];
        if (!chunk.length || chunk.length > 0x10000 || (chunk.length & 3)) return 0;
        if (chunk.phys & 3) return 0;
        // ADMA2 descriptors carry a 32-bit address; the Lumia eMMC controller
        // has no SMMU context, so every buffer must be reachable below 4 GiB.
        if (chunk.phys > 0xFFFFFFFFULL) return 0;

        u16 attributes = kAdma2AttrValid | kAdma2AttrActTransfer;
        if (index + 1 == count) attributes |= kAdma2AttrEnd;

        // A length of 65536 is encoded as zero, which the controller reads as
        // the full 64 KiB.
        const u64 length = chunk.length & 0xFFFF;
        table[index] = static_cast<u64>(attributes) | (length << 16) | (chunk.phys << 32);
    }
    return count;
}

u64 maxValidLba(u64 capacityBytes)
{
    return capacityBytes >= 512 ? capacityBytes / 512 - 1 : 0;
}

HostCapabilities decodeCapabilities(u32 capabilities)
{
    HostCapabilities caps = {};
    caps.width8 = (capabilities & kCapSupport8Bit) != 0;
    caps.adma2 = (capabilities & kCapSupportAdma2) != 0;
    caps.adma1 = (capabilities & kCapSupportAdma1) != 0;
    caps.highSpeed = (capabilities & kCapSupportHighSpeed) != 0;
    caps.sdma = (capabilities & kCapSupportSdma) != 0;
    caps.bus64 = (capabilities & kCapSupport64Bit) != 0;
    return caps;
}

DmaSelect decodeDmaSelect(u8 hostControl1)
{
    switch (hostControl1 & kHostDmaSelectMask) {
    case kHostDmaSelectAdma1:  return DmaSelect::Adma1;
    case kHostDmaSelectAdma2:  return DmaSelect::Adma2;
    case kHostDmaSelectAdma64: return DmaSelect::Adma64;
    default:                   return DmaSelect::Sdma;
    }
}

bool programAdma2Read(u32 capabilities, u8 hostControl1, u64 tablePhys,
                      u16 blockBytes, u16 blockCount, Adma2Program *out)
{
    if (out) { *out = Adma2Program{}; }
    if (!out || !blockCount || !blockBytes || blockBytes > 0x0fffu) { return false; }
    if ((capabilities & kCapSupportAdma2) == 0) { return false; }
    // The descriptor this core builds is 8 bytes, and the table pointer the
    // controller walks has to be 32-bit: there is no SMMU on this window.
    // 0xffffffff is refused with every other non-aligned address: it is a dead
    // window, and it is not 8-byte aligned either.
    if (tablePhys == 0 || tablePhys > 0xffffffffu || (tablePhys & 7) != 0) { return false; }

    out->address = static_cast<u32>(tablePhys);
    out->addressHigh = 0;
    out->hostControl1 = static_cast<u8>((hostControl1 & ~kHostDmaSelectMask) | kHostDmaSelectAdma2);
    out->transferMode = static_cast<u16>(kModeDmaEnable | kModeBlockCountEnable | kModeDirectionRead);
    if (blockCount > 1) { out->transferMode = static_cast<u16>(out->transferMode | kModeMultiBlock); }
    out->blockSize = blockBytes;
    out->blockCount = blockCount;
    return true;
}

namespace {

void put8(u8 *window, u32 offset, u8 value)
{
    window[offset] = value;
}

void put16(u8 *window, u32 offset, u16 value)
{
    window[offset] = static_cast<u8>(value & 0xff);
    window[offset + 1] = static_cast<u8>((value >> 8) & 0xff);
}

void put32(u8 *window, u32 offset, u32 value)
{
    window[offset] = static_cast<u8>(value & 0xff);
    window[offset + 1] = static_cast<u8>((value >> 8) & 0xff);
    window[offset + 2] = static_cast<u8>((value >> 16) & 0xff);
    window[offset + 3] = static_cast<u8>((value >> 24) & 0xff);
}

} // namespace

bool applyAdma2Program(u8 *window, u32 windowBytes, const Adma2Program &program)
{
    // 0x5C holds the high half, so the image has to cover that word.
    if (!window || windowBytes < kRegAdmaAddressHigh + 4) { return false; }
    if (program.address == 0 || program.addressHigh != 0 || program.blockCount == 0) {
        return false;
    }

    put16(window, kRegBlockSize, program.blockSize);
    put16(window, kRegBlockCount, program.blockCount);
    put32(window, kRegAdmaAddress, program.address);
    put32(window, kRegAdmaAddressHigh, program.addressHigh);
    put8(window, kRegHostControl1, program.hostControl1);
    put16(window, kRegTransferMode, program.transferMode);
    return true;
}

} // namespace sdhci
