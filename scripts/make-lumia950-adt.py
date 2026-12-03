#!/usr/bin/env python3
"""Generate the MSM8992 Apple device tree (ADT) for the Lumia 950.

This is the board script named by `[payload.adt] tool` in board.toml. It writes
the sidecar DarwinBoot copies next to the kernel as `kernel.macho.adt` and the
tree ArmDTPlatform parses.

Two things are borrowed rather than invented:

  * The node encoding is Apple's, byte for byte the one in
    `scripts/qemu-entry/make-dt.py`: u32 property count, u32 child count, then
    for each property a 32-byte NUL-padded name, a u32 length and the value
    padded to four bytes, then the children.
  * The cell layout is that same fixture's: two address cells and two size
    cells at the root and under `arm-io`, with each address and size stored as
    a native-endian u64. That fixture is the only ADT this project has watched
    a real XNU platform expert accept (`scripts/test-armdt-platform.py`), so it
    is the layout to follow until a kernel here says otherwise.

What the tree says about the hardware is taken from the register map in
README.md and from the MSM8992 descriptions used by mainline Linux. What is
*not* known is recorded rather than papered over:

  * `intc` describes the real GICv2 (distributor `0xf9000000`, CPU interface
    `0xf9002000`). The measured kernel does not contain the v2 interrupt
    driver. `ci/hackios-gic-v2.patch` opens `/arm-io/intc` and then
    `/arm-io/gic`. The node stays `intc`: the controller is a GICv2.
  * `psci` says `arm,psci-1.0` because that is the compatible XNU's ARM
    platform expects, but MSM8992 implements a subset over HVC with no
    SYSTEM_OFF and no SYSTEM_RESET. See README.md, blocker 4.
  * The display node is emitted because a driver now reads it (`NativeMdss`,
    rung 1), including both Duke DSI controllers. The PHY windows are mapped
    and not read.
  * The GPU node is emitted because a driver now reads it (`NativeAdreno418`,
    rung 1). Its window and the MMSS window beside it are from Qualcomm's
    msm-3.10 device tree, not from mainline: see drivers/NativeAdreno418/
    BoardConstants.h for the sources of every value.
  * `reg` windows are described, but whether the firmware left them where the
    SoC map says is a question for the driver, not for this file.

The tree is deterministic except for `random-seed`, which is fresh on every run
(the payload contract wants that).
"""
from __future__ import annotations

import argparse
import os
import struct
import sys
import uuid
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# MSM8992 (Snapdragon 808) constants. README.md, "The ADT node" and the
# register table, carries the sources for the SDHCI windows.
DRAM_BASE = 0x80000000
TIMEBASE_FREQUENCY = 19_200_000
GIC_DISTRIBUTOR = (0xF9000000, 0x1000)
GIC_CPU_INTERFACE = (0xF9002000, 0x1000)
SDHCI_WINDOWS = ((0xF9824900, 0x1A0), (0xF9824000, 0x800))
SDHCI_INTERRUPTS = (123, 138)
# The GPU. Qualcomm's msm-3.10 device tree for this SoC (msm8992-gpu.dtsi and
# msm-gdsc.dtsi) is the source: kgsl-3d0@0xfdb00000, GIC SPI 33, and the OxiLi
# power domains in the MMSS clock controller at 0xfd8c0000. The driver maps both
# windows, so both are reg entries here.
KGSL_WINDOWS = ((0xFDB00000, 0x40000), (0xFD8C0000, 0x10000))
KGSL_INTERRUPT = 33
GPU_CHIP_ID = 0x04010800
# The display. Same tree: msm8992-mdss.dtsi gives mdp_phys, both DSI controllers
# and mmss_misc_phys; gdsc_mdss lives in the MMSS clock controller at 0xfd8c2304,
# which is why the second window is 64 KiB and not the 4 KiB of the GPU node.
# DSI1's regulator and mmss_misc entries repeat DSI0's, so they are not listed
# again. The driver maps all seven by index, so the order here is the driver's
# order. New windows are appended: indices 0-4 stay the ones rung 1 already used.
MDSS_WINDOWS = (
    (0xFD900000, 0x90000),   # mdp_phys
    (0xFD8C0000, 0x10000),   # MMSS clock controller (gdsc_mdss)
    (0xFD994000, 0x260),     # dsi0 ctrl
    (0xFD994500, 0x280),     # dsi0 phy
    (0xFD828000, 0x108),     # mmss_misc_phys
    (0xFD996000, 0x260),     # dsi1 ctrl
    (0xFD996500, 0x280),     # dsi1 phy
)
MDSS_INTERRUPT = 83
# The touch path. msm8992-chi.dtsi includes common/touch.dtsi: the BLSP QUP
# i2c@f9923000, 0x1000 bytes, GIC SPI 95, and a synaptics,rmi4 child at 0x4b.
# QUP_I2C_STATUS is 0x404, so the window has to cover that word. The reset and
# irq GPIOs are properties of the child, not the QUP interrupt.
QUP_WINDOW = (0xF9923000, 0x1000)
QUP_INTERRUPT = 95
TOUCH_ADDRESS = 0x4B
TOUCH_RESET_GPIO = 38
TOUCH_IRQ_GPIO = 77
# The loudspeaker bus. msm8992.dtsi i2c@f9924000, compatible
# qcom,i2c-msm-v2, GIC SPI 96, 100 kHz. audio.dtsi puts ti,tas2552 at
# address 0x40 on that bus and enables it with PM8994 GPIO 12, start
# low. The driver reads the QUP. It does not start a transfer.
SPEAKER_WINDOW = (0xF9924000, 0x1000)
SPEAKER_INTERRUPT = 96
SPEAKER_ADDRESS = 0x40
SPEAKER_ENABLE_GPIO = 12
# The PMIC arbiter. msm8992.dtsi names the node qcom,spmi@fc4c0000. The first
# reg is the core window at 0xfc4cf000, and PMIC_ARB_VERSION is offset 0 of
# that window. The intr and cnfg windows follow. This node does not declare
# the obsrvr or chnls windows, so they are not emitted.
SPMI_WINDOWS = (
    (0xFC4CF000, 0x1000),  # core
    (0xFC4CB000, 0x1000),  # intr
    (0xFC4CA000, 0x1000),  # cnfg
)
SPMI_INTERRUPT = 190
# The USB controller. msm8992.dtsi puts synopsys,dwc3 at 0xf9200000 / 0xfc000
# with GIC SPI 131. GSNPSID is offset 0xc120 in that window, so the window
# has to cover that word. Linux ioremaps from 0xc100 and then subtracts
# 0xc100; this node is the device-tree window, and the driver does not
# subtract. The parent scratch window at 0xfd4ab000 is not emitted.
DWC3_WINDOW = (0xF9200000, 0xFC000)
DWC3_INTERRUPT = 131
# The crypto engine. msm8992.dtsi qcrypto@fd440000, compatible qcom,qcrypto.
# CRYPTO_VERSION_REG is 0x1A000 in the first window, so that window has to
# cover the word. The second window is the BAM. qcedev@fd440000 names the
# same two addresses and is not a second node. The driver reads the version.
# It does not enable the clock and it does not write GOPROC.
QCE_WINDOWS = (
    (0xFD440000, 0x20000),  # crypto-base
    (0xFD444000, 0x9000),   # crypto-bam-base
)
QCE_INTERRUPT = 236
# The SLIMbus satellite controller. msm8992.dtsi slim@fe12f000, compatible
# qcom,slim-ngd. The version word is offset 0 of the first window. The
# second window is the BAM. The driver reads the version word. It does not
# read NGD_STATUS and it does not write NGD_CFG. The codec child and the
# TAS2552 loudspeaker are not nodes in this tree.
SLIM_WINDOWS = (
    (0xFE12F000, 0x2C000),  # slimbus_physical
    (0xFE104000, 0x20000),  # slimbus_bam_physical
)
SLIM_INTERRUPT = 163
# The CSI decoder. msm8992-camera.dtsi qcom,csid@fda08000, compatible
# qcom,csid-v3.1. The hardware version is offset 0. The driver reads that
# word. It does not write the reset at offset 0xC. CSID1, CSID2 and CSID3
# are not emitted. The rear sensor is not a node.
CSID_WINDOW = (0xFDA08000, 0x400)
CSID_INTERRUPT = 51
# The IPA. msm8992.dtsi qcom,ipa@fd4c0000, compatible qcom,ipa.
# qcom,ipa-hw-ver 3 is IPA_HW_v2_0 and selects register base 0x20000.
# The version word is offset 0x34 from that base, so 0x20034 in this
# window. The driver reads that word. It does not map bam-base and it
# does not write the soft reset at 0x2003c.
IPA_WINDOW = (0xFD4C0000, 0x29000)
IPA_INTERRUPT = 301
IPA_HW_VER = 3
# The BLSP2 BAM. msm8992.dtsi qcom,sps-dma@f9944000, compatible
# qcom,sps-dma. The window is 0xf9944000 / 0x19000. GIC SPI 239.
# qcom,msm_sps selects the NDP map and has no register window of its own.
# The NDP revision word is offset 0x4. The driver reads that word. It does
# not write CTRL at offset 0 and it does not write the summing threshold
# at offset 0x8. The UART core at 0xf995e000 is not emitted.
BLSP_BAM_WINDOW = (0xF9944000, 0x19000)
BLSP_BAM_INTERRUPT = 239
BLSP_BAM_THRESHOLD = 10
# The BLSP1 BAM. msm8992.dtsi qcom,sps-dma@f9904000, compatible
# qcom,sps-dma. The window is 0xf9904000 / 0x19000. GIC SPI 238.
# The NDP revision word is offset 0x4. The driver reads that word.
# It does not write CTRL and it does not write the summing threshold.
# The window ends at 0xf991d000. The UART at 0xf991e000 and the touch
# QUP at 0xf9923000 are outside it. BLSP2 remains a separate node.
BLSP1_BAM_WINDOW = (0xF9904000, 0x19000)
BLSP1_BAM_INTERRUPT = 238
BLSP1_BAM_THRESHOLD = 10
# The USB BAM. msm8992.dtsi qcom,usbbam@f9304000, compatible
# qcom,usb-bam-msm. The window is 0xf9304000 / 0x9000. GIC SPI 132.
# qcom,msm_sps selects the NDP map. The NDP revision word is offset 0x4.
# The driver reads that word. It does not write CTRL and it does not write
# the override threshold 0x4001 at offset 0x8. The DBM at 0xf92f8000 and
# the DWC3 window at 0xf9200000 are not emitted. The Linux flags cell is 0.
# This ADT uses Apple cell 4, the same cell as the other BAM nodes.
USB_BAM_WINDOW = (0xF9304000, 0x9000)
USB_BAM_INTERRUPT = 132
USB_BAM_THRESHOLD = 0x4001
# The PRNG. msm8992.dtsi qcom,msm-rng@f9bff000, compatible qcom,msm-rng.
# The window is 0xf9bff000 / 0x200. PRNG_CONFIG is offset 0x104.
# The driver reads that word. It does not enable the clock and it does
# not write the LFSR at offset 0x100.
PRNG_WINDOW = (0xF9BFF000, 0x200)
# The CoreSight ETF. msm8992-coresight.dtsi tmc@fc325000, compatible
# arm,coresight-tmc. The window is 0xfc325000 / 0x1000. DEVID is offset
# 0xFC8. The driver reads that word. It does not enable the clock and it
# does not write LAR at offset 0xFB0. The ETR at 0xfc326000 shares the
# compatible and is not emitted. Its BAM at 0xfc37c000 is not emitted.
TMC_WINDOW = (0xFC325000, 0x1000)
# The JTAG fuse. msm8992.dtsi jtagfuse@fc4be024, compatible
# qcom,jtag-fuse. The window is 0xfc4be024 / 0x8. OEM_CONFIG1 is offset
# 4. The driver reads that word and OEM_CONFIG0. It does not write the
# fuse. arm,coresight-fuse names the same address and is not emitted.
JTAG_FUSE_WINDOW = (0xFC4BE024, 0x8)
# The memory-mapped timer. msm8992.dtsi timer@f9020000, compatible
# arm,armv7-timer-mem. The control frame is 0xf9020000 / 0x1000.
# CNTTIDR is offset 0x08. The driver reads that word. It does not write
# CNTCR at offset 0. Frame 0 at 0xf9021000 and its second view at
# 0xf9022000 are not emitted. The device-tree clock is 19200000 Hz.
TIMER_WINDOW = (0xF9020000, 0x1000)
TIMER_CLOCK = 19200000
# The CoreSight TPDM. msm8992-coresight.dtsi tpdm@fbb90000, compatible
# qcom,coresight-tpdm. The window is 0xfbb90000 / 0x1000. PIDR0 is offset
# 0xFE0. The driver reads that word. It does not enable the clock and it
# does not write LAR at offset 0xFB0. The TPDA at 0xfbb91000 is not emitted.
TPDM_WINDOW = (0xFBB90000, 0x1000)
# The CCI SAW. msm8992-pm.dtsi qcom,spm@f9065000, compatible qcom,spm-v2.
# The window is 0xf9065000 / 0x1000. The version word is offset 0xFD0.
# The driver reads that word. It does not write SPM_CTL. The cluster SAW
# at 0xf9012000 has a second window and is not emitted. Its Q2S register
# at 0xf900d210 is not emitted.
SAW_WINDOW = (0xF9065000, 0x1000)
# The JPEG codec. msm8992-camera.dtsi qcom,jpeg@fda1c000, compatible
# qcom,jpeg. The window is 0xfda1c000 / 0x400. JPEG_HW_VERSION is offset 0.
# The driver reads that word. It does not write JPEG_RESET at offset 0x8.
# The VBIF window at 0xfda60000 and the DMA core at 0xfdaa0000 are not
# emitted.
JPEG_WINDOW = (0xFDA1C000, 0x400)
JPEG_INTERRUPT = 59
# The camera post-processor. msm8992-camera.dtsi qcom,cpp@fda04000,
# compatible qcom,cpp. The reg list is micro 0xfda04000/0x100, VBIF
# 0xfda80000/0x200, and the version window 0xfda18000/0x8. The version
# word is offset 0 of the third window. The driver reads that word. It
# does not write VBIF offset 4 and it does not write the micro window.
CPP_WINDOWS = ((0xFDA04000, 0x100), (0xFDA80000, 0x200), (0xFDA18000, 0x8))
CPP_INTERRUPT = 49
# The camera I2C block. msm8992-camera.dtsi qcom,cci@fda0c000, compatible
# qcom,cci. The window is 0xfda0c000 / 0x1000. The version word is offset 0.
# The driver reads that word. It does not write CCI_RESET_CMD at offset 4.
# The cache devfreq node named qcom,cci is not emitted. GPIO 17, 18, 19,
# and 20 are not emitted.
CCI_WINDOW = (0xFDA0C000, 0x1000)
CCI_INTERRUPT = 50
# MPIDR affinity values: two A57 cores in cluster 0, four A53 cores in cluster 1.
DEFAULT_CPU_REGS = "0,1,0x100,0x101,0x102,0x103"
NVRAM_BANK_SIZE = 8192
NVRAM_COMMON_DATA = 2048

CHRP_SIGNATURE = 0x70
CHRP_BLOCK = 0x10

OSENVIRONMENTS = ("main", "recoveryos", "ramdisk")
CRYPTO_HASH_METHODS = ("sha2-384", "sha1")


def node(name: str, properties=(), children=()) -> bytes:
    """Encode one Apple device tree node."""
    if not 0 < len(name.encode()) < 32:
        raise ValueError(f"node name {name!r} does not fit the 32-byte field")
    encoded = [("name", name.encode() + b"\0"), *properties]
    seen = set()
    for key, _ in encoded:
        if len(key.encode()) >= 32:
            raise ValueError(f"property name {key!r} does not fit the 32-byte field")
        if key in seen:
            raise ValueError(f"duplicate property {key!r} on node {name!r}")
        seen.add(key)
    result = struct.pack("<II", len(encoded), len(children))
    for key, data in encoded:
        result += struct.pack("<32sI", key.encode(), len(data))
        result += data + bytes(-len(data) % 4)
    return result + b"".join(children)


def u32(value: int) -> bytes:
    return struct.pack("<I", value & 0xFFFFFFFF)


def u64(value: int) -> bytes:
    return struct.pack("<Q", value & 0xFFFFFFFFFFFFFFFF)


def string(*values: str) -> bytes:
    """Apple property holding one NUL-terminated string per value."""
    return b"".join(value.encode() + b"\0" for value in values)


def chrp_header(name: bytes, size: int) -> bytearray:
    """A CHRP NVRAM header whose length covers `size` bytes in 16-byte blocks."""
    if size % CHRP_BLOCK:
        raise ValueError("CHRP partitions are a whole number of 16-byte blocks")
    raw = bytearray(struct.pack("<BBH12s", CHRP_SIGNATURE, 0, size // CHRP_BLOCK, name))
    checksum = sum(raw)
    while checksum > 0xFF:
        checksum = (checksum & 0xFF) + (checksum >> 8)
    raw[1] = checksum
    return raw


def empty_nvram_proxy() -> list[tuple[str, bytes]]:
    """A volatile CHRP bank: no controller, nothing persisted.

    The layout is XNU's (iokit/Kernel/IONVRAMCHRPHandler.cpp): a 16-byte
    `nvram` header, the 16-byte Apple header (Adler-32 over everything from the
    generation field, then a generation and padding), a `common` partition with
    2 KiB of data, and a `free` partition filling the rest of the bank.
    """
    image = bytearray(NVRAM_BANK_SIZE)
    image[:16] = chrp_header(b"nvram", 32)
    image[32:48] = chrp_header(b"common", 16 + NVRAM_COMMON_DATA)
    free_at = 32 + 16 + NVRAM_COMMON_DATA
    image[free_at:free_at + 16] = chrp_header(b"free", len(image) - free_at)
    struct.pack_into("<I", image, 16, zlib.adler32(image[20:]) & 0xFFFFFFFF)
    return [
        ("nvram-bank-size", u32(len(image))),
        ("nvram-bank-count", u32(1)),
        ("nvram-current-bank", u32(0)),
        ("nvram-proxy-data", bytes(image)),
    ]


def parse_cpu_regs(value: str) -> list[int]:
    try:
        regs = [int(item, 0) for item in value.split(",") if item.strip()]
    except ValueError as error:
        raise SystemExit(f"--cpu-regs expects comma-separated integers: {error}") from None
    if not regs:
        raise SystemExit("--cpu-regs needs at least one affinity value")
    if len(regs) != len(set(regs)):
        raise SystemExit("--cpu-regs repeats an affinity value")
    if any(not 0 <= reg < 1 << 24 for reg in regs):
        raise SystemExit("--cpu-regs values must fit the 32-bit reg property")
    return regs


def cpu_node(index: int, reg: int) -> bytes:
    cluster = reg >> 8
    return node(
        f"cpu{index}",
        [
            ("state", string("running" if index == 0 else "waiting")),
            ("reg", u32(reg)),
            ("device_type", string("cpu")),
            ("compatible", string("arm,cortex-a57" if cluster == 0 else "arm,cortex-a53")),
            ("timebase-frequency", u32(TIMEBASE_FREQUENCY)),
        ],
    )


def build_tree(
    *,
    dram_size: int,
    dram_base: int = DRAM_BASE,
    cpu_regs: list[int] | None = None,
    unique_chip_id: int | None = None,
    chip_id: int | None = None,
    owned_memory_size: int | None = None,
    root_match_volume_uuid: uuid.UUID | None = None,
    psci_method: str = "hvc",
    osenvironment: str = "main",
    crypto_hash_method: str = "sha2-384",
    data_ramdisk: bool = False,
    packed_data_ramdisk: bool = False,
    trust_cache: bool = False,
    persistent_data: bool = False,
    text_fixups: tuple[str, ...] = (),
    seed: bytes | None = None,
) -> bytes:
    """Encode the whole tree. Every input is explicit so a test can pin it."""
    if osenvironment not in OSENVIRONMENTS:
        raise SystemExit(f"--osenvironment must be one of {', '.join(OSENVIRONMENTS)}")
    if crypto_hash_method not in CRYPTO_HASH_METHODS:
        raise SystemExit(f"--crypto-hash-method must be one of {', '.join(CRYPTO_HASH_METHODS)}")
    if data_ramdisk and packed_data_ramdisk:
        raise SystemExit("--data-ramdisk and --packed-data-ramdisk are alternatives")
    if persistent_data and not (data_ramdisk or packed_data_ramdisk):
        raise SystemExit("--persistent-data describes a Data seed; pass --data-ramdisk or --packed-data-ramdisk")
    regs = cpu_regs if cpu_regs is not None else parse_cpu_regs(DEFAULT_CPU_REGS)

    chosen: list[tuple[str, bytes]] = [
        ("dram-base", u64(dram_base)),
        ("dram-size", u64(dram_size)),
        ("random-seed", seed if seed is not None else os.urandom(64)),
        ("osenvironment", string(osenvironment)),
        ("crypto-hash-method", string(crypto_hash_method)),
    ]
    if chip_id is not None:
        chosen.append(("chip-id", u32(chip_id)))
    if unique_chip_id is not None:
        chosen.append(("unique-chip-id", u64(unique_chip_id)))
    chosen.extend(empty_nvram_proxy())
    if owned_memory_size is not None:
        chosen.append(("darwinboot-memory-size", u64(owned_memory_size)))
    if root_match_volume_uuid is not None:
        xml = (
            "<dict><key>IOProviderClass</key><string>IOMedia</string>"
            "<key>IOPropertyMatch</key><dict><key>UUID</key><string>"
            + str(root_match_volume_uuid).upper()
            + "</string></dict></dict>\0"
        )
        chosen.append(("root-matching", xml.encode()))
    if (data_ramdisk or packed_data_ramdisk) and not persistent_data:
        chosen.append(("ephemeral-storage", u32(1)))
    if text_fixups:
        chosen.append(("text-fixups", b"".join(item.encode() + b"\0" for item in text_fixups)))

    placeholders: list[tuple[str, bytes]] = []
    if data_ramdisk:
        placeholders.append(("RAMDisk", bytes(16)))
    if packed_data_ramdisk:
        placeholders.append(("PackedRAMDisk", bytes(16)))
    if trust_cache:
        placeholders.append(("TrustCache", bytes(16)))
    chosen_children = [node("memory-map", placeholders)] if placeholders else []

    intc = node(
        "intc",
        [
            ("compatible", string("qcom,msm-qgic2", "arm,gic-2")),
            ("interrupt-controller", b""),
            ("#interrupt-cells", u32(3)),
            ("reg", b"".join(u64(address) + u64(size) for address, size in (GIC_DISTRIBUTOR, GIC_CPU_INTERFACE))),
        ],
    )
    sdhci = node(
        "sdhci@f9824900",
        [
            ("compatible", string("qcom,msm8994-sdhci", "qcom,sdhci-msm-v4")),
            ("reg", b"".join(u64(address) + u64(size) for address, size in SDHCI_WINDOWS)),
            # Apple's three-cell interrupt encoding, as README.md records it.
            ("interrupts", b"".join(u32(0) + u32(irq) + u32(4) for irq in SDHCI_INTERRUPTS)),
            ("clock-frequency", u32(TIMEBASE_FREQUENCY)),
        ],
    )
    kgsl = node(
        "kgsl@fdb00000",
        [
            ("compatible", string("qcom,kgsl-3d0", "qcom,kgsl-3d")),
            ("reg", b"".join(u64(address) + u64(size) for address, size in KGSL_WINDOWS)),
            ("interrupts", u32(0) + u32(KGSL_INTERRUPT) + u32(4)),
            # The device tree's qcom,chipid: generation 4 (a4xx) is what the
            # driver's register database and command stream cover.
            ("chip-id", u32(GPU_CHIP_ID)),
        ],
    )
    mdss = node(
        "mdss@fd900000",
        [
            ("compatible", string("qcom,mdss_mdp", "qcom,mdp")),
            ("reg", b"".join(u64(address) + u64(size) for address, size in MDSS_WINDOWS)),
            ("interrupts", u32(0) + u32(MDSS_INTERRUPT) + u32(4)),
            # The panel the firmware's GOP mode describes, so a driver that has
            # the ADT but not the firmware still knows what it is driving.
            ("panel-width", u32(1440)),
            ("panel-height", u32(2560)),
        ],
    )
    qup = node(
        "i2c@f9923000",
        [
            ("compatible", string("qcom,i2c-msm-v2")),
            ("reg", u64(QUP_WINDOW[0]) + u64(QUP_WINDOW[1])),
            ("interrupts", u32(0) + u32(QUP_INTERRUPT) + u32(4)),
            ("clock-frequency", u32(400000)),
            ("touch-compatible", string("synaptics,rmi4")),
            ("touch-address", u32(TOUCH_ADDRESS)),
            ("touch-reset-gpio", u32(TOUCH_RESET_GPIO)),
            ("touch-irq-gpio", u32(TOUCH_IRQ_GPIO)),
            ("touch-x1", u32(1439)),
            ("touch-y1", u32(2559)),
        ],
    )
    speaker = node(
        "i2c@f9924000",
        [
            ("compatible", string("qcom,i2c-msm-v2")),
            ("reg", u64(SPEAKER_WINDOW[0]) + u64(SPEAKER_WINDOW[1])),
            ("interrupts", u32(0) + u32(SPEAKER_INTERRUPT) + u32(4)),
            ("clock-frequency", u32(100000)),
            ("speaker-compatible", string("ti,tas2552")),
            ("speaker-address", u32(SPEAKER_ADDRESS)),
            ("speaker-enable-gpio", u32(SPEAKER_ENABLE_GPIO)),
        ],
    )
    blsp_bam = node(
        "qcom,sps-dma@f9944000",
        [
            ("compatible", string("qcom,sps-dma")),
            ("reg", u64(BLSP_BAM_WINDOW[0]) + u64(BLSP_BAM_WINDOW[1])),
            ("interrupts", u32(0) + u32(BLSP_BAM_INTERRUPT) + u32(4)),
            ("summing-threshold", u32(BLSP_BAM_THRESHOLD)),
            ("register-map", string("ndp")),
        ],
    )
    prng = node(
        "rng@f9bff000",
        [
            ("compatible", string("qcom,msm-rng")),
            ("reg", u64(PRNG_WINDOW[0]) + u64(PRNG_WINDOW[1])),
            ("clock-name", string("iface_clk")),
        ],
    )
    tmc = node(
        "tmc@fc325000",
        [
            ("compatible", string("arm,coresight-tmc")),
            ("reg", u64(TMC_WINDOW[0]) + u64(TMC_WINDOW[1])),
            ("clock-names", string("core_clk", "core_a_clk")),
        ],
    )
    jtag_fuse = node(
        "jtagfuse@fc4be024",
        [
            ("compatible", string("qcom,jtag-fuse")),
            ("reg", u64(JTAG_FUSE_WINDOW[0]) + u64(JTAG_FUSE_WINDOW[1])),
        ],
    )
    mem_timer = node(
        "timer@f9020000",
        [
            ("compatible", string("arm,armv7-timer-mem")),
            ("reg", u64(TIMER_WINDOW[0]) + u64(TIMER_WINDOW[1])),
            ("clock-frequency", u32(TIMER_CLOCK)),
        ],
    )
    tpdm = node(
        "tpdm@fbb90000",
        [
            ("compatible", string("qcom,coresight-tpdm")),
            ("reg", u64(TPDM_WINDOW[0]) + u64(TPDM_WINDOW[1])),
            ("clock-names", string("core_clk", "core_a_clk")),
        ],
    )
    saw = node(
        "qcom,spm@f9065000",
        [
            ("compatible", string("qcom,spm-v2")),
            ("reg", u64(SAW_WINDOW[0]) + u64(SAW_WINDOW[1])),
            ("saw-name", string("system-cci")),
            ("saw2-ver-reg", u32(0xFD0)),
        ],
    )
    jpeg = node(
        "qcom,jpeg@fda1c000",
        [
            ("compatible", string("qcom,jpeg")),
            ("reg", u64(JPEG_WINDOW[0]) + u64(JPEG_WINDOW[1])),
            ("interrupts", u32(0) + u32(JPEG_INTERRUPT) + u32(0)),
            ("cell-index", u32(0)),
        ],
    )
    cpp = node(
        "qcom,cpp@fda04000",
        [
            ("compatible", string("qcom,cpp")),
            ("reg", b"".join(u64(address) + u64(size) for address, size in CPP_WINDOWS)),
            ("interrupts", u32(0) + u32(CPP_INTERRUPT) + u32(4)),
            ("cell-index", u32(0)),
        ],
    )
    cci = node(
        "qcom,cci@fda0c000",
        [
            ("compatible", string("qcom,cci")),
            ("reg", u64(CCI_WINDOW[0]) + u64(CCI_WINDOW[1])),
            ("interrupts", u32(0) + u32(CCI_INTERRUPT) + u32(0)),
            ("cell-index", u32(0)),
        ],
    )
    blsp1_bam = node(
        "qcom,sps-dma@f9904000",
        [
            ("compatible", string("qcom,sps-dma")),
            ("reg", u64(BLSP1_BAM_WINDOW[0]) + u64(BLSP1_BAM_WINDOW[1])),
            ("interrupts", u32(0) + u32(BLSP1_BAM_INTERRUPT) + u32(4)),
            ("summing-threshold", u32(BLSP1_BAM_THRESHOLD)),
            ("register-map", string("ndp")),
        ],
    )
    usb_bam = node(
        "qcom,usbbam@f9304000",
        [
            ("compatible", string("qcom,usb-bam-msm")),
            ("reg", u64(USB_BAM_WINDOW[0]) + u64(USB_BAM_WINDOW[1])),
            ("interrupts", u32(0) + u32(USB_BAM_INTERRUPT) + u32(4)),
            ("override-threshold", u32(USB_BAM_THRESHOLD)),
            ("register-map", string("ndp")),
        ],
    )
    spmi = node(
        "spmi@fc4cf000",
        [
            ("compatible", string("qcom,spmi-pmic-arb")),
            ("reg", b"".join(u64(address) + u64(size) for address, size in SPMI_WINDOWS)),
            ("interrupts", u32(0) + u32(SPMI_INTERRUPT) + u32(4)),
        ],
    )
    dwc3 = node(
        "dwc3@f9200000",
        [
            ("compatible", string("synopsys,dwc3")),
            ("reg", u64(DWC3_WINDOW[0]) + u64(DWC3_WINDOW[1])),
            ("interrupts", u32(0) + u32(DWC3_INTERRUPT) + u32(4)),
            ("maximum-speed", string("high-speed")),
        ],
    )
    qce = node(
        "qcrypto@fd440000",
        [
            ("compatible", string("qcom,qcrypto")),
            ("reg", b"".join(u64(address) + u64(size) for address, size in QCE_WINDOWS)),
            ("interrupts", u32(0) + u32(QCE_INTERRUPT) + u32(4)),
            ("ce-instance", u32(1)),
        ],
    )
    slim = node(
        "slim@fe12f000",
        [
            ("compatible", string("qcom,slim-ngd")),
            ("reg", b"".join(u64(address) + u64(size) for address, size in SLIM_WINDOWS)),
            ("interrupts", u32(0) + u32(SLIM_INTERRUPT) + u32(4)),
            ("cell-index", u32(1)),
        ],
    )
    csid = node(
        "csid@fda08000",
        [
            ("compatible", string("qcom,csid-v3.1", "qcom,csid")),
            ("reg", u64(CSID_WINDOW[0]) + u64(CSID_WINDOW[1])),
            ("interrupts", u32(0) + u32(CSID_INTERRUPT) + u32(4)),
            ("cell-index", u32(0)),
            ("sensor-name", string("mot_imx230")),
        ],
    )
    ipa = node(
        "ipa@fd4c0000",
        [
            ("compatible", string("qcom,ipa")),
            ("reg", u64(IPA_WINDOW[0]) + u64(IPA_WINDOW[1])),
            ("interrupts", u32(0) + u32(IPA_INTERRUPT) + u32(4)),
            ("hw-ver", u32(IPA_HW_VER)),
        ],
    )
    arm_io = node(
        "arm-io",
        [
            ("device_type", string("arm-io")),
            ("#address-cells", u32(2)),
            ("#size-cells", u32(2)),
            # Identity window over the whole 4 GiB peripheral space. Children
            # use absolute SoC addresses, so an offset is the address.
            ("ranges", u64(0) + u64(0) + u64(1 << 32)),
        ],
        [intc, sdhci, kgsl, mdss, qup, spmi, dwc3, qce, slim, csid, ipa, speaker, blsp_bam, prng, tmc, jtag_fuse, mem_timer, tpdm, saw, jpeg, cpp, cci, blsp1_bam, usb_bam],
    )

    children = [
        node("chosen", chosen, chosen_children),
        node("cpus", children=[cpu_node(index, reg) for index, reg in enumerate(regs)]),
    ]
    if len(regs) > 1 and psci_method != "none":
        children.append(node("psci", [("compatible", string("arm,psci-1.0")), ("method", string(psci_method))]))
    children += [
        node("defaults", [("sleep-disabled", u32(1))]),
        node("options"),
        node(
            "product",
            [
                ("product-name", string("Lumia 950")),
                ("model", string("microsoft,lumia950")),
            ],
        ),
        arm_io,
    ]
    return node(
        "device-tree",
        [
            ("model", string("Microsoft Lumia 950")),
            ("compatible", string("microsoft,lumia950", "qcom,msm8992")),
            ("#address-cells", u32(2)),
            ("#size-cells", u32(2)),
        ],
        children,
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--output", type=Path, default=ROOT / "build/lumia950.adt")
    parser.add_argument("--dram-size", type=lambda value: int(value, 0), required=True,
                        help="DRAM the firmware reports to the OS, not the 3 GiB marketing figure")
    parser.add_argument("--dram-base", type=lambda value: int(value, 0), default=DRAM_BASE)
    parser.add_argument("--cpu-regs", default=DEFAULT_CPU_REGS,
                        help="comma-separated MPIDR affinity values, boot CPU first")
    parser.add_argument("--unique-chip-id", type=lambda value: int(value, 16),
                        help="64-bit platform seed in hex; XNU blocks gethostuuid() without it")
    parser.add_argument("--chip-id", type=lambda value: int(value, 0),
                        help="32-bit platform identity seed")
    parser.add_argument("--owned-memory-size", type=lambda value: int(value, 0),
                        help="contiguous window request, 256 MiB to 8 GiB in 2 MiB steps")
    parser.add_argument("--root-match-volume-uuid", type=uuid.UUID)
    parser.add_argument("--psci-method", choices=["hvc", "smc", "none"], default="hvc")
    parser.add_argument("--osenvironment", choices=OSENVIRONMENTS, default="main")
    parser.add_argument("--crypto-hash-method", choices=CRYPTO_HASH_METHODS, default="sha2-384")
    parser.add_argument("--data-ramdisk", action="store_true")
    parser.add_argument("--packed-data-ramdisk", action="store_true")
    parser.add_argument("--trust-cache", action="store_true")
    parser.add_argument("--owner-trust-cache", action="store_true",
                        help="accepted from the payload contract; it still only reserves TrustCache")
    parser.add_argument("--gpu-addon", action="store_true",
                        help="accepted from the payload contract; no ADT property is defined for it")
    parser.add_argument("--ipad-identity", action="store_true",
                        help="accepted from the payload contract; this board is not an iPad")
    parser.add_argument("--persistent-data", action="store_true")
    parser.add_argument("--text-fixup", action="append", default=[])
    args = parser.parse_args()

    if args.data_ramdisk and args.packed_data_ramdisk:
        parser.error("--data-ramdisk and --packed-data-ramdisk are alternatives")
    if args.persistent_data and not (args.data_ramdisk or args.packed_data_ramdisk):
        parser.error("--persistent-data needs --data-ramdisk or --packed-data-ramdisk")
    if args.owned_memory_size is not None and not (
            0x10000000 <= args.owned_memory_size <= 0x200000000 and args.owned_memory_size % 0x200000 == 0):
        parser.error("--owned-memory-size is 256 MiB to 8 GiB in 2 MiB steps")
    if args.chip_id is not None and not 0 <= args.chip_id < 1 << 32:
        parser.error("--chip-id is a 32-bit value")
    if args.unique_chip_id is not None and not 0 <= args.unique_chip_id < 1 << 64:
        parser.error("--unique-chip-id is a 64-bit value")

    if args.gpu_addon:
        print("note: --gpu-addon has no ADT property; nothing is emitted for it", file=sys.stderr)
    if args.ipad_identity:
        print("note: --ipad-identity does not apply to MSM8992; the product node stays the Lumia", file=sys.stderr)

    tree = build_tree(
        dram_size=args.dram_size,
        dram_base=args.dram_base,
        cpu_regs=parse_cpu_regs(args.cpu_regs),
        unique_chip_id=args.unique_chip_id,
        chip_id=args.chip_id,
        owned_memory_size=args.owned_memory_size,
        root_match_volume_uuid=args.root_match_volume_uuid,
        psci_method=args.psci_method,
        osenvironment=args.osenvironment,
        crypto_hash_method=args.crypto_hash_method,
        data_ramdisk=args.data_ramdisk,
        packed_data_ramdisk=args.packed_data_ramdisk,
        trust_cache=args.trust_cache or args.owner_trust_cache,
        persistent_data=args.persistent_data,
        text_fixups=tuple(args.text_fixup),
    )
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(tree)

    cpus = len(parse_cpu_regs(args.cpu_regs))
    print(f"lumia950 ADT: {len(tree)} bytes, {cpus} CPUs, dram {args.dram_size:#x} at {args.dram_base:#x}")
    if args.unique_chip_id is None or args.chip_id is None:
        print("warning: no chip identity; XNU seeds IOPlatformUUID from it and gethostuuid() blocks without it",
              file=sys.stderr)
    print("note: intc is a GICv2; the v2 driver patch opens /arm-io/intc (README blocker 2)", file=sys.stderr)
    if cpus > 1 and args.psci_method != "none":
        print("note: MSM8992 PSCI is a subset over HVC with no SYSTEM_OFF/SYSTEM_RESET (README blocker 4)",
              file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
