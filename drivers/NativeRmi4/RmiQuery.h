// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Decode of an RMI4 function descriptor and the F01 query block. Nothing
// here touches hardware. This file is not in the kernel archive: the
// page-select that precedes the query is a write, and the linked driver
// does not issue it.
#ifndef NATIVE_RMI4_QUERY_H
#define NATIVE_RMI4_QUERY_H

#include "BoardConstants.h"

namespace rmi {

typedef unsigned char u8;
static_assert(sizeof(u8) == 1, "u8 must be one byte");

struct FunctionRecord {
    u32 queryBase;
    u32 commandBase;
    u32 controlBase;
    u32 dataBase;
    u32 irqCount;
    u32 functionVersion;
    u32 number;
    bool present;
};

// Six bytes: query, command, control, data, version/irq, function number.
// A number of 0 or 0xFF is not a function.
bool functionRecord(const u8 bytes[6], FunctionRecord *out);

struct ProductQuery {
    u32 manufacturer;
    char id[10];
    bool present;
};

// `length` bytes from the F01 query base. The manufacturer at byte 0 being
// 0xFF is an empty answer. The product characters are the nine bytes the
// Windows sample reads, and they stop at the first character that is not
// a printable ASCII byte.
bool productQuery(const u8 *bytes, u32 length, ProductQuery *out);

} // namespace rmi

#endif
