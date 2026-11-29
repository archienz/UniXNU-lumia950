// SPDX-License-Identifier: BSD-2-Clause-Patent
#include "CciStatus.h"

namespace cci {

struct StatusCode {
    u32 value;
    const char *name;
};

// Compared as a whole word. A value with more than one bit set is not named.
static const StatusCode kI2cStatus[] = {
    {0x00000001u, "M0_RD_DONE"},
    {0x00000002u, "M0_RD_UNDERFLOW"},
    {0x00000004u, "M0_RD_OVERFLOW"},
    {0x00000010u, "M0_Q0_REPORT"},
    {0x00000020u, "M0_Q0_UNDERFLOW"},
    {0x00000040u, "M0_Q0_OVERFLOW"},
    {0x00000080u, "M0_Q0_CMD_ERR"},
    {0x00000100u, "M0_Q1_REPORT"},
    {0x00000200u, "M0_Q1_UNDERFLOW"},
    {0x00000400u, "M0_Q1_OVERFLOW"},
    {0x00000800u, "M0_Q1_CMD_ERR"},
    {0x00001000u, "M1_RD_DONE"},
    {0x00002000u, "M1_RD_UNDERFLOW"},
    {0x00004000u, "M1_RD_OVERFLOW"},
    {0x00010000u, "M1_Q0_REPORT"},
    {0x00020000u, "M1_Q0_UNDERFLOW"},
    {0x00040000u, "M1_Q0_OVERFLOW"},
    {0x00080000u, "M1_Q0_CMD_ERR"},
    {0x00100000u, "M1_Q1_REPORT"},
    {0x00200000u, "M1_Q1_UNDERFLOW"},
    {0x00400000u, "M1_Q1_OVERFLOW"},
    {0x00800000u, "M1_Q1_CMD_ERR"},
    {0x01000000u, "CCI_RST_DONE_ACK"},
    {0x02000000u, "M0_Q0Q1_HALT_ACK"},
    {0x04000000u, "M1_Q0Q1_HALT_ACK"},
    {0x08000000u, "M0_Q0_NACK_ERR"},
    {0x10000000u, "M0_Q1_NACK_ERR"},
    {0x20000000u, "M1_Q0_NACK_ERR"},
    {0x40000000u, "M1_Q1_NACK_ERR"},
};

bool i2cStatus(u32 value, const char **name)
{
    if (!name) {
        return false;
    }
    *name = 0;
    for (u32 i = 0; i < sizeof(kI2cStatus) / sizeof(kI2cStatus[0]); ++i) {
        if (kI2cStatus[i].value == value) {
            *name = kI2cStatus[i].name;
            return true;
        }
    }
    return false;
}

} // namespace cci
