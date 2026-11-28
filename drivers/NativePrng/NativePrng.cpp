// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads PRNG_CONFIG. msm_rng_enable_hw writes the LFSR and the
// enable bit after that read when bit 1 is clear. This rung does not.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativePrng.h"
#include "BoardConstants.h"
#include "PrngCore.h"

using namespace prng;

OSDefineMetaClassAndStructors(NativePrng, IOService)

extern "C" {
volatile uint32_t native_prng_stage = 0;
volatile uint32_t native_prng_config = 0;
volatile uint32_t native_prng_enabled = 0;
volatile uint32_t native_prng_window_alive = 0;
}

bool NativePrng::mapWindow(IOService *provider)
{
    coreMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!coreMap) {
        IOLog("NativePrng: core window did not map\n");
        return false;
    }
    core = reinterpret_cast<volatile uint8_t *>(coreMap->getVirtualAddress());
    if (!core) {
        IOLog("NativePrng: core mapping returned no virtual address\n");
        return false;
    }
    return true;
}

uint32_t NativePrng::readWindow(uint32_t offset) const
{
    if (!core || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(core) + offset, sizeof value);
    return value;
}

bool NativePrng::observe()
{
    const uint32_t config = readWindow(kRegConfig);
    native_prng_config = config;
    if (!windowAnswers(config)) {
        IOLog("NativePrng: config is all ones. The LFSR was not written.\n");
        native_prng_window_alive = 0;
        return false;
    }
    native_prng_window_alive = 1;
    const bool enabled = hardwareEnabled(config);
    native_prng_enabled = enabled ? 1u : 0u;
    IOLog("NativePrng: config %08x enable %u\n", config, native_prng_enabled);
    IOLog("NativePrng: the clock was not enabled. The LFSR was not written.\n");
    native_prng_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativePrng::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!observe()) {
        IOLog("NativePrng: rung 1 (%s) did not complete. The LFSR was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativePrng: rung 1 (%s) read the config. The LFSR was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativePrng::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativePrng::free()
{
    if (coreMap) {
        coreMap->release();
        coreMap = nullptr;
        core = nullptr;
    }
    IOService::free();
}
