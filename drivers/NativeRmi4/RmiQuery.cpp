// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "RmiQuery.h"

namespace rmi {

bool functionRecord(const u8 bytes[6], FunctionRecord *out)
{
    if (!bytes || !out) {
        return false;
    }
    const u32 number = bytes[5];
    out->queryBase = bytes[0];
    out->commandBase = bytes[1];
    out->controlBase = bytes[2];
    out->dataBase = bytes[3];
    out->irqCount = bytes[4] & 7u;
    out->functionVersion = (bytes[4] >> 5) & 3u;
    out->number = number;
    out->present = number != 0u && number != 0xFFu;
    return out->present;
}

bool productQuery(const u8 *bytes, u32 length, ProductQuery *out)
{
    if (!out) {
        return false;
    }
    out->manufacturer = 0;
    out->id[0] = 0;
    out->present = false;
    if (!bytes || length < kRmiF01QueryBytes) {
        return false;
    }
    if (bytes[0] == 0xFFu) {
        return false;
    }
    out->manufacturer = bytes[0];
    u32 stored = 0;
    for (u32 i = 0; i < kRmiProductBytes; ++i) {
        const u8 ch = bytes[kRmiProductOffset + i];
        if (ch < 0x20u || ch > 0x7eu) {
            break;
        }
        out->id[stored++] = static_cast<char>(ch);
    }
    out->id[stored] = 0;
    out->present = stored != 0u;
    return out->present;
}

} // namespace rmi
