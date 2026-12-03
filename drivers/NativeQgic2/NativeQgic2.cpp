// SPDX-License-Identifier: BSD-2-Clause-Patent
//
// Rung 1 reads GIC_DIST_CTR. gic_dist_init writes GIC_DIST_CTRL after
// that read. This rung does not write the distributor control register.
#include <IOKit/IOLib.h>
#include <libkern/libkern.h>
#include <string.h>

#include "NativeQgic2.h"
#include "BoardConstants.h"
#include "GicCore.h"

using namespace qgic2;

OSDefineMetaClassAndStructors(NativeQgic2, IOService)

extern "C" {
volatile uint32_t native_qgic2_stage = 0;
volatile uint32_t native_qgic2_typer = 0;
volatile uint32_t native_qgic2_lines = 0;
volatile uint32_t native_qgic2_window_alive = 0;
volatile uint32_t native_qgic2_cpu_iidr = 0;
volatile uint32_t native_qgic2_cpu_v2 = 0;
}

bool NativeQgic2::mapWindow(IOService *provider)
{
    distMap = provider->mapDeviceMemoryWithIndex(0, 0);
    if (!distMap) {
        IOLog("NativeQgic2: distributor window did not map\n");
        return false;
    }
    dist = reinterpret_cast<volatile uint8_t *>(distMap->getVirtualAddress());
    if (!dist) {
        IOLog("NativeQgic2: distributor mapping returned no virtual address\n");
        return false;
    }
    return true;
}

bool NativeQgic2::mapCpu(IOService *provider)
{
    cpuMap = provider->mapDeviceMemoryWithIndex(1, 0);
    if (!cpuMap) {
        IOLog("NativeQgic2: CPU interface window did not map. GIC_CPU_CTRL was not written.\n");
        return false;
    }
    cpu = reinterpret_cast<volatile uint8_t *>(cpuMap->getVirtualAddress());
    if (!cpu) {
        IOLog("NativeQgic2: CPU interface mapping returned no virtual address. GIC_CPU_CTRL was not written.\n");
        return false;
    }
    return true;
}

uint32_t NativeQgic2::readWindow(uint32_t offset) const
{
    if (!dist || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(dist) + offset, sizeof value);
    return value;
}

uint32_t NativeQgic2::readCpu(uint32_t offset) const
{
    if (!cpu || !registerInWindow(offset)) {
        return kEmptyRegister;
    }
    uint32_t value = 0;
    memcpy(&value, const_cast<uint8_t *>(cpu) + offset, sizeof value);
    return value;
}

bool NativeQgic2::observe()
{
    const uint32_t word = readWindow(kRegTyper);
    native_qgic2_typer = word;
    if (!windowAnswers(word)) {
        IOLog("NativeQgic2: type word is all ones. GIC_DIST_CTRL was not written.\n");
        native_qgic2_window_alive = 0;
        return false;
    }
    uint32_t lines = 0;
    if (!irqLines(word, &lines)) {
        IOLog("NativeQgic2: type word %08x was not decoded. GIC_DIST_CTRL was not written.\n",
              word);
        return false;
    }
    native_qgic2_window_alive = 1;
    native_qgic2_lines = lines;
    IOLog("NativeQgic2: type %08x lines %u\n", word, lines);
    const uint32_t iidr = readCpu(kRegCpuIidr);
    native_qgic2_cpu_iidr = iidr;
    native_qgic2_cpu_v2 = cpuIidrIsV2(iidr) ? 1u : 0u;
    IOLog("NativeQgic2: CPU interface id %08x v2 %u. GIC_CPU_CTRL was not written.\n",
          iidr, native_qgic2_cpu_v2);
    IOLog("NativeQgic2: GIC_DIST_CTRL was not written.\n");
    native_qgic2_stage = static_cast<uint32_t>(Rung::Identity);
    return true;
}

bool NativeQgic2::start(IOService *provider)
{
    if (!IOService::start(provider)) { return false; }
    if (!mapWindow(provider)) { return false; }
    if (!mapCpu(provider)) {
        IOLog("NativeQgic2: distributor stayed mapped. GIC_CPU_CTRL was not written.\n");
    }
    if (!observe()) {
        IOLog("NativeQgic2: rung 1 (%s) did not complete. GIC_DIST_CTRL was not written.\n",
              rungName(Rung::Identity));
        return false;
    }
    IOLog("NativeQgic2: rung 1 (%s) read the type word. GIC_DIST_CTRL was not written.\n",
          rungName(kWrittenRung));
    return true;
}

void NativeQgic2::stop(IOService *provider)
{
    IOService::stop(provider);
}

void NativeQgic2::free()
{
    if (cpuMap) {
        cpuMap->release();
        cpuMap = nullptr;
        cpu = nullptr;
    }
    if (distMap) {
        distMap->release();
        distMap = nullptr;
        dist = nullptr;
    }
    IOService::free();
}
