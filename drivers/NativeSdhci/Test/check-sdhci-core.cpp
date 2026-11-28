// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Host test for SdhciCore. Build and run on the development machine:
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I drivers/NativeSdhci
//       drivers/NativeSdhci/Test/check-sdhci-core.cpp
//       drivers/NativeSdhci/SdhciCore.cpp -o build/check-sdhci-core
//   ./build/check-sdhci-core
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "../SdhciCore.h"
#include "../SdhciRegs.h"

using sdhci::u8;
using sdhci::u16;
using sdhci::u32;
using sdhci::u64;

static int failures = 0;

static void expect(bool condition, const char *what)
{
    if (condition) {
        std::printf("ok   %s\n", what);
    } else {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

static void expectEq(u64 actual, u64 expected, const char *what)
{
    if (actual == expected) {
        std::printf("ok   %s (%llu)\n", what, static_cast<unsigned long long>(actual));
    } else {
        std::printf("FAIL %s: got %llu, expected %llu\n", what,
                    static_cast<unsigned long long>(actual), static_cast<unsigned long long>(expected));
        ++failures;
    }
}

// A CSD v1.0 image describing exactly 1 GiB.
// C_SIZE [73:62] = 4095 spans csd[1] bits 9..0 and csd[2] bits 31..30,
// C_SIZE_MULT [49:47] = 7, READ_BL_LEN [83:80] = 9 (512 bytes).
static const u32 kCsd1GiB[4] = { 0x00000000u, 0x000903FFu, 0xC0038000u, 0x00000000u };

// A saturated eMMC CSD v3.0 image: structure 2, C_SIZE at its 12-bit maximum.
static const u32 kCsdSaturated[4] = { 0x80000000u, 0x000903FFu, 0xC0038000u, 0x00000000u };

int main()
{
    // --- clock divider ---------------------------------------------------
    expectEq(sdhci::clockDivider(200000000u, 100000000u), 1, "200 MHz base reaches 100 MHz with divider 1");
    expectEq(sdhci::clockDivider(200000000u, 52000000u), 2, "200 MHz base rounds up for 52 MHz");
    expectEq(sdhci::clockDivider(200000000u, 400000u), 250, "200 MHz base reaches 400 kHz");
    expectEq(sdhci::clockDivider(1000000u, 100000000u), 1, "an unreachable target clamps to the fastest clock");
    expectEq(sdhci::clockDivider(0, 1000000u), 0, "no base clock is a failure");
    expectEq(sdhci::clockDivider(4000000000u, 1u), 0, "an out-of-range divider is refused");

    for (u32 divider : { 1u, 2u, 255u, 256u, 257u, 1023u }) {
        char what[64];
        std::snprintf(what, sizeof what, "divider %u survives encode/decode", divider);
        expectEq(sdhci::decodeDivider(sdhci::encodeDivider(divider)), divider, what);
    }
    expectEq(sdhci::encodeDivider(1023) & 0xFFC0, 0xFFC0, "1023 sets both divider fields");

    // --- CSD -------------------------------------------------------------
    sdhci::CsdInfo info = {};
    expect(sdhci::decodeCsd(kCsd1GiB, &info), "1 GiB CSD decodes");
    expectEq(info.capacityBytes, 1ULL << 30, "1 GiB capacity");
    expectEq(info.readBlockLen, 9, "read block length 512");
    expect(!info.saturated, "a 1 GiB CSD is not saturated");

    expect(sdhci::decodeCsd(kCsdSaturated, &info), "saturated eMMC CSD decodes");
    expect(info.saturated, "a 12-bit C_SIZE maximum is reported as saturated");
    expectEq(info.capacityBytes, 0, "a saturated CSD reports no capacity");
    expectEq(info.structure, 2, "saturated CSD is structure 2");

    u32 bad[4] = { 0xC0000000u, 0, 0, 0 };   // structure 3 does not exist
    expect(!sdhci::decodeCsd(bad, &info), "an unknown CSD structure is refused");
    u32 badLen[4] = { 0, 0x000F0000u, 0, 0 };  // READ_BL_LEN = 15
    expect(!sdhci::decodeCsd(badLen, &info), "an impossible block length is refused");
    expect(!sdhci::decodeCsd(nullptr, &info), "a null CSD is refused");

    // --- EXT_CSD ---------------------------------------------------------
    u8 extCsd[512];
    std::memset(extCsd, 0, sizeof extCsd);
    const u32 sectors = 0x04000000u;   // 32 GiB in 512-byte units
    extCsd[212] = sectors & 0xFF;
    extCsd[213] = (sectors >> 8) & 0xFF;
    extCsd[214] = (sectors >> 16) & 0xFF;
    extCsd[215] = (sectors >> 24) & 0xFF;
    expectEq(sdhci::parseExtCsdSectorCount(extCsd), 32ULL << 30, "EXT_CSD SEC_COUNT gives 32 GiB");
    std::memset(extCsd, 0xFF, sizeof extCsd);
    expectEq(sdhci::parseExtCsdSectorCount(extCsd), 0xFFFFFFFFULL * 512ULL, "EXT_CSD is little-endian");

    // --- ADMA2 -----------------------------------------------------------
    sdhci::Adma2Chunk chunks[2] = { { 0x80000000ULL, 4096 }, { 0x80001000ULL, 8192 } };
    u64 table[4] = {};
    expectEq(sdhci::buildAdma2(chunks, 2, table, 4), 2, "two chunks build two descriptors");
    expectEq(table[0] & 0xFFFF, sdhci::kAdma2AttrValid | sdhci::kAdma2AttrActTransfer, "first descriptor is a valid transfer");
    expectEq((table[0] >> 16) & 0xFFFF, 4096, "first descriptor carries its length");
    expectEq(table[0] >> 32, 0x80000000ULL, "first descriptor carries its address");
    expectEq(table[1] & 0xFFFF, sdhci::kAdma2AttrValid | sdhci::kAdma2AttrActTransfer | sdhci::kAdma2AttrEnd,
             "last descriptor ends the table");
    expectEq(sdhci::buildAdma2(chunks, 2, table, 1), 0, "a short table is refused");

    sdhci::Adma2Chunk unaligned[1] = { { 0x80000003ULL, 4096 } };
    expectEq(sdhci::buildAdma2(unaligned, 1, table, 4), 0, "an unaligned address is refused");
    sdhci::Adma2Chunk oddLength[1] = { { 0x80000000ULL, 4095 } };
    expectEq(sdhci::buildAdma2(oddLength, 1, table, 4), 0, "a length that is not a multiple of 4 is refused");
    sdhci::Adma2Chunk above4G[1] = { { 0x100000000ULL, 4096 } };
    expectEq(sdhci::buildAdma2(above4G, 1, table, 4), 0, "a 64-bit address is refused");
    sdhci::Adma2Chunk full[1] = { { 0x80000000ULL, 0x10000 } };
    expectEq(sdhci::buildAdma2(full, 1, table, 4), 1, "a 64 KiB chunk is accepted");
    expectEq((table[0] >> 16) & 0xFFFF, 0, "64 KiB is encoded as a zero length field");

    // --- ADMA2 register program ------------------------------------------
    const u32 caps = sdhci::kCapSupportAdma2 | sdhci::kCapSupport8Bit | sdhci::kCapSupport64Bit;
    sdhci::HostCapabilities decoded = sdhci::decodeCapabilities(caps);
    expect(decoded.adma2, "bit 19 is ADMA2");
    expect(decoded.width8, "bit 18 is 8-bit");
    expect(decoded.bus64, "bit 28 is a 64-bit system address");
    expect(!decoded.sdma, "SDMA is a different bit");
    expect(sdhci::decodeDmaSelect(sdhci::kHostDmaSelectAdma2 | sdhci::kHostDataWidth8) ==
               sdhci::DmaSelect::Adma2,
           "DMA select ignores the bus-width bit");
    expect(sdhci::decodeDmaSelect(sdhci::kHostDmaSelectAdma64) == sdhci::DmaSelect::Adma64,
           "bits 4:3 of 11 are 64-bit ADMA2");

    sdhci::Adma2Program program = {};
    const u8 hostControl = sdhci::kHostDataWidth8 | sdhci::kHostHighSpeed;
    expect(sdhci::programAdma2Read(caps, hostControl, 0x80001000ull, 512, 1, &program),
           "one block at an aligned table programs");
    expectEq(program.address, 0x80001000u, "the table address is the low 32 bits");
    expectEq(program.addressHigh, 0, "32-bit ADMA2 leaves the high half zero");
    expectEq(program.blockSize, 512, "the block size is the one asked for");
    expectEq(program.blockCount, 1, "one block");
    expectEq(program.hostControl1,
             sdhci::kHostDataWidth8 | sdhci::kHostHighSpeed | sdhci::kHostDmaSelectAdma2,
             "DMA select becomes ADMA2 and the bus width stays");
    expectEq(program.transferMode,
             sdhci::kModeDmaEnable | sdhci::kModeBlockCountEnable | sdhci::kModeDirectionRead,
             "a single-block read sets DMA and not multi-block");
    expect((program.transferMode & sdhci::kModeAutoCmd12) == 0, "auto CMD12 is not set");

    expect(sdhci::programAdma2Read(caps, hostControl, 0x80001000ull, 512, 4, &program),
           "four blocks program");
    expect((program.transferMode & sdhci::kModeMultiBlock) != 0, "more than one block sets multi");

    expect(!sdhci::programAdma2Read(sdhci::kCapSupportSdma, hostControl, 0x80001000ull, 512, 1,
                                    &program),
           "a controller without ADMA2 is refused");
    expectEq(program.address, 0, "and the refused program holds no address");
    expect(!sdhci::programAdma2Read(caps, hostControl, 0x100000000ull, 512, 1, &program),
           "a table above 4 GiB is refused");
    expect(!sdhci::programAdma2Read(caps, hostControl, 0x80001004ull, 512, 1, &program),
           "a table that is not 8-byte aligned is refused");
    expect(!sdhci::programAdma2Read(caps, hostControl, 0, 512, 1, &program),
           "a zero table address is refused");
    expect(!sdhci::programAdma2Read(caps, hostControl, 0x80001000ull, 0, 1, &program),
           "a zero block size is refused");
    expect(!sdhci::programAdma2Read(caps, hostControl, 0x80001000ull, 512, 0, &program),
           "a zero block count is refused");
    expect(!sdhci::programAdma2Read(caps, hostControl, 0x80001000ull, 512, 1, nullptr),
           "no destination is no program");

    u8 window[0x100];
    std::memset(window, 0xa5, sizeof window);
    expect(sdhci::programAdma2Read(caps, hostControl, 0x80001000ull, 512, 1, &program),
           "the program for the window test");
    expect(sdhci::applyAdma2Program(window, sizeof window, program), "the program lands in the window");
    expectEq(window[sdhci::kRegAdmaAddress], 0x00, "ADMA address byte 0");
    expectEq(window[sdhci::kRegAdmaAddress + 1], 0x10, "ADMA address byte 1");
    expectEq(window[sdhci::kRegAdmaAddress + 2], 0x00, "ADMA address byte 2");
    expectEq(window[sdhci::kRegAdmaAddress + 3], 0x80, "ADMA address byte 3");
    expectEq(window[sdhci::kRegAdmaAddressHigh], 0, "the high half is written as zero");
    expectEq(window[sdhci::kRegHostControl1], program.hostControl1, "host control is the programmed byte");
    expectEq(window[sdhci::kRegTransferMode], program.transferMode & 0xff, "transfer mode low byte");
    expectEq(window[sdhci::kRegTransferMode + 1], 0, "transfer mode high byte");
    expectEq(window[sdhci::kRegBlockSize], 0x00, "block size low byte");
    expectEq(window[sdhci::kRegBlockSize + 1], 0x02, "block size high byte");
    expectEq(window[sdhci::kRegBlockCount], 1, "block count low byte");
    expectEq(window[0], 0xa5, "the SDMA address register is not written");
    expectEq(window[sdhci::kRegCommand], 0xa5, "the command register is not written");
    expectEq(window[sdhci::kRegClockControl], 0xa5, "the clock register is not written");
    expectEq(window[sdhci::kRegPowerControl], 0xa5, "the power register is not written");

    std::memset(window, 0xa5, sizeof window);
    sdhci::Adma2Program empty = {};
    expect(!sdhci::applyAdma2Program(window, sizeof window, empty), "an empty program is not applied");
    expectEq(window[sdhci::kRegAdmaAddress], 0xa5, "and it writes nothing");
    expect(!sdhci::applyAdma2Program(window, sdhci::kRegAdmaAddressHigh, program),
           "a window that stops short of the high half is refused");
    expectEq(window[sdhci::kRegBlockSize], 0xa5, "the short window is not partially written");

    // --- capacity --------------------------------------------------------
    expectEq(sdhci::maxValidLba(32ULL << 30), (32ULL << 21) - 1, "last LBA of 32 GiB");
    expectEq(sdhci::maxValidLba(0), 0, "an empty medium has no valid LBA");

    if (failures) {
        std::printf("\n%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("\nall checks passed\n");
    return 0;
}
