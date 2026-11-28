#!/usr/bin/env python3
"""Check an Apple device tree (ADT) for the Lumia 950 before DarwinBoot gets it.

The checker does not trust the generator. It parses the bytes with the encoding
XNU reads, then checks the things a kernel would trip over:

  * the structural encoding: counts, 32-byte names, 4-byte value padding;
  * the nodes ArmDTPlatform requires, and the properties it reads;
  * the CHRP NVRAM proxy against the layout in
    iokit/Kernel/IONVRAMCHRPHandler.cpp, including the Adler-32 XNU panics on;
  * the memory-map placeholders DarwinBoot fills, and their 16-byte shape;
  * the identity properties, because `gethostuuid()` waits forever without
    `unique-chip-id` and `chip-id`;
  * the cell layout this repository's generator uses (2 address cells and 2
    size cells, u64 values), the one the QEMU fixture proved to the platform
    expert.

`--self-test` mutates a known-good tree into specific defects and requires the
checker to reject each one, because a checker that only ever sees good input is
not a checker.

usage:
  python3 scripts/check-adt.py build/lumia950.adt
  python3 scripts/check-adt.py build/lumia950.adt --dump
  python3 scripts/check-adt.py --self-test
"""
from __future__ import annotations

import argparse
import importlib.util
import struct
import sys
import zlib
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GENERATOR = ROOT / "scripts" / "make-lumia950-adt.py"

REQUIRED_TOP_LEVEL = ("chosen", "cpus", "arm-io", "defaults", "options")
OSENVIRONMENTS = ("main", "recoveryos", "ramdisk")
CHRP_SIGNATURE = 0x70
CHRP_BLOCK = 0x10
MAX_COUNT = 4096


class Error(Exception):
    pass


@dataclass
class Prop:
    name: str
    value: bytes
    value_offset: int
    padding: bytes


@dataclass
class Node:
    name: str
    props: list[Prop] = field(default_factory=list)
    children: list["Node"] = field(default_factory=list)
    offset: int = 0

    def prop(self, name: str) -> Prop | None:
        for item in self.props:
            if item.name == name:
                return item
        return None

    def value(self, name: str) -> bytes | None:
        item = self.prop(name)
        return item.value if item else None

    def child(self, name: str) -> "Node" | None:
        for item in self.children:
            if item.name == name:
                return item
        return None

    def find(self, path: str) -> "Node" | None:
        node = self
        for part in [part for part in path.split("/") if part]:
            node = node.child(part)
            if node is None:
                return None
        return node


def parse(data: bytes) -> Node:
    """Parse the whole blob, rejecting anything ambiguous."""
    node, cursor = _parse_node(data, 0, ())
    if cursor != len(data):
        raise Error(f"{len(data) - cursor} trailing bytes after the root node")
    return node


def _parse_node(data: bytes, offset: int, path: tuple[str, ...]) -> tuple[Node, int]:
    if offset + 8 > len(data):
        raise Error(f"truncated node header at offset {offset}")
    count, child_count = struct.unpack_from("<II", data, offset)
    if count > MAX_COUNT or child_count > MAX_COUNT:
        raise Error(f"implausible counts {count}/{child_count} at offset {offset}")
    cursor = offset + 8
    props: list[Prop] = []
    names = set()
    for _ in range(count):
        if cursor + 36 > len(data):
            raise Error(f"truncated property header at offset {cursor}")
        raw = data[cursor:cursor + 32]
        terminator = raw.find(b"\0")
        if terminator <= 0:
            raise Error(f"property name at offset {cursor} is empty or unterminated")
        if any(raw[terminator + 1:]):
            raise Error(f"property name at offset {cursor} has bytes after its terminator")
        try:
            name = raw[:terminator].decode("ascii")
        except UnicodeDecodeError:
            raise Error(f"property name at offset {cursor} is not ASCII") from None
        if name in names:
            raise Error(f"duplicate property {name!r} in a node at offset {offset}")
        names.add(name)
        (length,) = struct.unpack_from("<I", data, cursor + 32)
        cursor += 36
        if length > len(data) - cursor:
            raise Error(f"property {name!r} claims {length} bytes past the end of the file")
        value_offset = cursor
        value = data[cursor:cursor + length]
        pad_length = -length % 4
        cursor += length
        if pad_length > len(data) - cursor:
            raise Error(f"property {name!r} has no room for its padding")
        padding = data[cursor:cursor + pad_length]
        if any(padding):
            raise Error(f"property {name!r} at offset {value_offset} has nonzero padding")
        cursor += pad_length
        props.append(Prop(name, value, value_offset, padding))

    name_prop = next((item for item in props if item.name == "name"), None)
    if name_prop is None:
        raise Error(f"node at offset {offset} has no name property")
    if not name_prop.value.endswith(b"\0") or b"\0" in name_prop.value[:-1]:
        raise Error(f"node name at offset {offset} is not one NUL-terminated string")
    name = name_prop.value[:-1].decode("ascii", "replace")
    if not name:
        raise Error(f"node at offset {offset} has an empty name")
    if name in path:
        raise Error(f"node {name!r} repeats an ancestor name")
    here = (*path, name)

    children: list[Node] = []
    child_names = set()
    for _ in range(child_count):
        child, cursor = _parse_node(data, cursor, here)
        if child.name in child_names:
            raise Error(f"duplicate child {child.name!r} under /{'/'.join(here)}")
        child_names.add(child.name)
        children.append(child)
    return Node(name, props, children, offset), cursor


def encode(node: Node) -> bytes:
    """Re-encode a parsed node. Used by the self-test to build mutants."""
    props = [("name", node.name.encode() + b"\0")]
    props += [(item.name, item.value) for item in node.props if item.name != "name"]
    body = struct.pack("<II", len(props), len(node.children))
    for name, value in props:
        body += struct.pack("<32sI", name.encode(), len(value))
        body += value + bytes(-len(value) % 4)
    return body + b"".join(encode(child) for child in node.children)


def describe(value: bytes) -> str:
    if value.endswith(b"\0"):
        parts = value[:-1].split(b"\0")
        if all(parts) and all(all(32 <= byte < 127 for byte in part) for part in parts):
            return " | ".join(repr(part.decode()) for part in parts)
    if len(value) == 4:
        return f"{struct.unpack('<I', value)[0]:#x}"
    if len(value) == 8:
        return f"{struct.unpack('<Q', value)[0]:#x}"
    return f"{len(value)} bytes"


def validate(root: Node, *, allow_missing_identity: bool = False) -> list[str]:
    """Raise Error on a defect; return the notes a human should still read."""
    errors: list[str] = []
    notes: list[str] = []

    if root.name != "device-tree":
        errors.append(f"root node is {root.name!r}, not 'device-tree'")
    for name in REQUIRED_TOP_LEVEL:
        if root.child(name) is None:
            errors.append(f"missing required node /{name}")
    if root.child("product") is None:
        notes.append("/product is absent: MobileGestalt and the platform code read it for identity")

    arm_io = root.child("arm-io")
    chosen = root.child("chosen")
    cpus = root.child("cpus")

    if chosen is not None:
        _check_chosen(chosen, errors, notes, allow_missing_identity)
    if cpus is not None:
        _check_cpus(cpus, errors)
        if len(cpus.children) > 1 and root.child("psci") is None:
            errors.append(f"/cpus has {len(cpus.children)} CPUs but there is no /psci node")
    psci = root.child("psci")
    if psci is not None:
        _check_psci(psci, errors)
    if arm_io is not None:
        _check_arm_io(arm_io, errors, notes)

    if errors:
        raise Error("\n".join(errors))
    return notes


def _check_chosen(chosen: Node, errors: list[str], notes: list[str], allow_missing_identity: bool) -> None:
    for name, length in (("dram-base", 8), ("dram-size", 8)):
        value = chosen.value(name)
        if value is None:
            errors.append(f"/chosen has no {name}")
        elif len(value) != length:
            errors.append(f"/chosen/{name} is {len(value)} bytes, expected {length}")
        elif struct.unpack("<Q", value)[0] == 0:
            errors.append(f"/chosen/{name} is zero")

    seed = chosen.value("random-seed")
    if seed is None:
        errors.append("/chosen has no random-seed (the kernel wants 64 bytes of entropy)")
    elif len(seed) != 64:
        errors.append(f"/chosen/random-seed is {len(seed)} bytes, expected 64")

    environment = chosen.value("osenvironment")
    if environment is not None:
        text = environment[:-1].decode("ascii", "replace") if environment.endswith(b"\0") else None
        if text not in OSENVIRONMENTS:
            errors.append(f"/chosen/osenvironment is {environment!r}, expected one of {OSENVIRONMENTS}")

    method = chosen.value("crypto-hash-method")
    if method is None:
        notes.append("/chosen has no crypto-hash-method: Image4 policy work will have to name one")
    elif not method.endswith(b"\0"):
        errors.append("/chosen/crypto-hash-method is not NUL-terminated")

    chip_id = chosen.value("chip-id")
    unique = chosen.value("unique-chip-id")
    missing = []
    if chip_id is None or len(chip_id) != 4:
        missing.append("chip-id (4 bytes)")
    if unique is None or len(unique) != 8:
        missing.append("unique-chip-id (8 bytes)")
    if missing:
        message = "/chosen lacks " + " and ".join(missing) + ": gethostuuid() waits forever without them"
        if allow_missing_identity:
            notes.append(message)
        else:
            errors.append(message)

    window = chosen.value("darwinboot-memory-size")
    if window is not None:
        if len(window) != 8:
            errors.append("/chosen/darwinboot-memory-size is not 8 bytes")
        else:
            size = struct.unpack("<Q", window)[0]
            if not 0x10000000 <= size <= 0x200000000 or size % 0x200000:
                errors.append(f"/chosen/darwinboot-memory-size {size:#x} is not 256 MiB..8 GiB in 2 MiB steps")

    root_matching = chosen.value("root-matching")
    if root_matching is not None and (not root_matching.endswith(b"\0") or b"IOMedia" not in root_matching):
        errors.append("/chosen/root-matching is not a NUL-terminated IOMedia dictionary")

    bank_size = chosen.value("nvram-bank-size")
    bank_count = chosen.value("nvram-bank-count")
    current = chosen.value("nvram-current-bank")
    image = chosen.value("nvram-proxy-data")
    present = [name for name, value in (("nvram-bank-size", bank_size), ("nvram-bank-count", bank_count),
                                        ("nvram-current-bank", current), ("nvram-proxy-data", image)) if value is not None]
    if present and len(present) != 4:
        errors.append("/chosen NVRAM proxy is incomplete: " + ", ".join(sorted(present)))
    elif present:
        _check_nvram(bank_size, bank_count, current, image, errors)

    for child in chosen.children:
        if child.name == "memory-map":
            for placeholder in child.props:
                if placeholder.name == "name":
                    continue
                if len(placeholder.value) != 16:
                    errors.append(f"/chosen/memory-map/{placeholder.name} is {len(placeholder.value)} bytes, expected 16")


def _check_nvram(bank_size: bytes, bank_count: bytes, current: bytes, image: bytes, errors: list[str]) -> None:
    for name, value in (("nvram-bank-size", bank_size), ("nvram-bank-count", bank_count),
                        ("nvram-current-bank", current)):
        if len(value) != 4:
            errors.append(f"/chosen/{name} is not 4 bytes")
            return
    size, count, index = struct.unpack("<I", bank_size)[0], struct.unpack("<I", bank_count)[0], struct.unpack("<I", current)[0]
    if size * count != len(image):
        errors.append(f"/chosen NVRAM is {len(image)} bytes, expected bank size {size} x {count}")
        return
    if count == 0 or index >= count:
        errors.append(f"/chosen NVRAM current bank {index} is outside {count} banks")
        return
    if len(image) < 32:
        errors.append("/chosen NVRAM image is too small for an Apple header")
        return
    adler = struct.unpack_from("<I", image, 16)[0]
    calculated = zlib.adler32(image[20:]) & 0xFFFFFFFF
    if adler != calculated:
        errors.append(f"/chosen NVRAM header adler {adler:#010x} != calculated {calculated:#010x} (XNU panics on this)")
    offset = 0
    names = []
    while offset < len(image):
        if offset + 16 > len(image):
            errors.append(f"/chosen NVRAM partition at {offset} is truncated")
            return
        header = image[offset:offset + 16]
        if header[0] != CHRP_SIGNATURE:
            errors.append(f"/chosen NVRAM partition at {offset} has signature {header[0]:#x}, expected {CHRP_SIGNATURE:#x}")
            return
        blocks = struct.unpack_from("<H", header, 2)[0]
        length = blocks * CHRP_BLOCK
        if length < 16 or offset + length > len(image):
            errors.append(f"/chosen NVRAM partition at {offset} has an impossible length {length}")
            return
        checksum = sum(header[:1] + header[2:16])
        while checksum > 0xFF:
            checksum = (checksum & 0xFF) + (checksum >> 8)
        if checksum != header[1]:
            errors.append(f"/chosen NVRAM partition at {offset} has checksum {header[1]:#x}, expected {checksum:#x}")
            return
        names.append(header[4:16].split(b"\0")[0].decode("ascii", "replace"))
        offset += length
    if offset != len(image):
        errors.append("/chosen NVRAM partitions do not fill the bank exactly")
    if "common" not in names:
        errors.append(f"/chosen NVRAM has no common partition: {names}")


def _check_cpus(cpus: Node, errors: list[str]) -> None:
    if not cpus.children:
        errors.append("/cpus has no CPU nodes")
        return
    running = 0
    for index, cpu in enumerate(cpus.children):
        expected = f"cpu{index}"
        if cpu.name != expected:
            errors.append(f"/cpus child {cpu.name!r} is not {expected!r}")
        reg = cpu.value("reg")
        if reg is None or len(reg) != 4:
            errors.append(f"/cpus/{cpu.name}/reg is not one 32-bit affinity value")
        state = cpu.value("state")
        if state is None:
            errors.append(f"/cpus/{cpu.name} has no state")
        else:
            text = state[:-1].decode("ascii", "replace") if state.endswith(b"\0") else None
            if text not in ("running", "waiting"):
                errors.append(f"/cpus/{cpu.name}/state is {state!r}, expected running or waiting")
            elif text == "running":
                running += 1
        if cpu.value("timebase-frequency") is None or len(cpu.value("timebase-frequency")) != 4:
            errors.append(f"/cpus/{cpu.name} has no 32-bit timebase-frequency")
        if cpu.value("compatible") is None:
            errors.append(f"/cpus/{cpu.name} has no compatible")
    if running != 1:
        errors.append(f"/cpus has {running} running CPUs, expected exactly one (the boot CPU)")
    first = cpus.children[0]
    if first.value("state") != b"running\0":
        errors.append(f"the boot CPU is /cpus/{first.name}, but its state is not running")


def _check_psci(psci: Node, errors: list[str]) -> None:
    compatible = psci.value("compatible")
    if compatible is None or b"arm,psci" not in compatible:
        errors.append("/psci has no arm,psci compatible string")
    method = psci.value("method")
    if method is None or method.split(b"\0")[0] not in (b"hvc", b"smc"):
        errors.append(f"/psci/method is {method!r}, expected hvc or smc")


def _check_arm_io(arm_io: Node, errors: list[str], notes: list[str]) -> None:
    for name, expected in (("#address-cells", 2), ("#size-cells", 2)):
        value = arm_io.value(name)
        if value is None or len(value) != 4 or struct.unpack("<I", value)[0] != expected:
            errors.append(f"/arm-io/{name} must be {expected} (one 64-bit value per address or size)")
    ranges = arm_io.value("ranges")
    if ranges is None:
        errors.append("/arm-io has no ranges")
    elif len(ranges) % 24 or len(ranges) < 24:
        errors.append(f"/arm-io/ranges is {len(ranges)} bytes; each entry is a 24-byte child/parent/size triple")

    if not arm_io.children:
        errors.append("/arm-io has no device children")

    for child in arm_io.children:
        reg = child.value("reg")
        if reg is None:
            errors.append(f"/arm-io/{child.name} has no reg")
        elif len(reg) % 16 or len(reg) < 16:
            errors.append(f"/arm-io/{child.name}/reg is {len(reg)} bytes; each window is a 16-byte address/size pair")

    # The GPU driver maps both of its windows by index, so the node has to carry
    # exactly the two the driver expects, and the identity the driver checks has
    # to be the one the device tree states.
    kgsl = next((child for child in arm_io.children
                 if (child.value("compatible") or b"").find(b"qcom,kgsl-3d0") >= 0), None)
    if kgsl is None:
        errors.append("/arm-io has no node compatible with qcom,kgsl-3d0")
    else:
        reg = kgsl.value("reg")
        if reg is None or len(reg) != 32:
            errors.append(f"/arm-io/{kgsl.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected two 16-byte windows (KGSL and MMSS)")
        interrupts = kgsl.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{kgsl.name}/interrupts must be three 32-bit cells")
        chip = kgsl.value("chip-id")
        if chip is None or len(chip) != 4:
            errors.append(f"/arm-io/{kgsl.name}/chip-id must be one 32-bit value")
        elif struct.unpack("<I", chip)[0] >> 24 != 4:
            errors.append(f"/arm-io/{kgsl.name}/chip-id is not an a4xx generation")

    # The display driver maps seven windows by index — mdp, the MMSS clock
    # controller, DSI0's two windows, mmss_misc, then DSI1's two windows — and
    # reads gdsc_mdss at 0x2304 in the second, so a window shorter than that is
    # a read past the end: the register has to be inside the mapping, not
    # merely near it. DSI1 is appended so indices 0-4 stay put.
    mdss = next((child for child in arm_io.children
                 if (child.value("compatible") or b"").find(b"qcom,mdss_mdp") >= 0), None)
    if mdss is None:
        errors.append("/arm-io has no node compatible with qcom,mdss_mdp")
    else:
        reg = mdss.value("reg")
        if reg is None or len(reg) != 7 * 16:
            errors.append(f"/arm-io/{mdss.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected seven 16-byte windows "
                          "(mdp, mmss, dsi0 ctrl, dsi0 phy, misc, dsi1 ctrl, dsi1 phy)")
        else:
            windows = [struct.unpack("<QQ", reg[at:at + 16]) for at in range(0, len(reg), 16)]
            if windows[0][0] != 0xFD900000:
                errors.append(f"/arm-io/{mdss.name}: the first window is the MDP at 0xfd900000")
            if windows[1][0] != 0xFD8C0000 or windows[1][1] < 0x2308:
                errors.append(f"/arm-io/{mdss.name}: the second window must be the MMSS clock "
                              "controller, big enough for gdsc_mdss at 0x2304")
            if windows[2][0] != 0xFD994000:
                errors.append(f"/arm-io/{mdss.name}: the third window is DSI0's ctrl at 0xfd994000")
            if windows[3][0] != 0xFD994500:
                errors.append(f"/arm-io/{mdss.name}: the fourth window is DSI0's phy at 0xfd994500")
            if windows[4][0] != 0xFD828000:
                errors.append(f"/arm-io/{mdss.name}: the fifth window is mmss misc at 0xfd828000")
            if windows[5] != (0xFD996000, 0x260):
                errors.append(f"/arm-io/{mdss.name}: the sixth window is DSI1's ctrl at 0xfd996000")
            if windows[6] != (0xFD996500, 0x280):
                errors.append(f"/arm-io/{mdss.name}: the seventh window is DSI1's phy at 0xfd996500")
        interrupts = mdss.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{mdss.name}/interrupts must be three 32-bit cells")
        for name, want in (("panel-width", 1440), ("panel-height", 2560)):
            value = mdss.value(name)
            if value is None or len(value) != 4 or struct.unpack("<I", value)[0] != want:
                errors.append(f"/arm-io/{mdss.name}/{name} must be {want}")

    intc = arm_io.child("intc")
    if intc is None:
        errors.append("/arm-io has no intc")
    else:
        compatible = intc.value("compatible") or b""
        if b"gic" not in compatible.lower():
            errors.append(f"/arm-io/intc/compatible is {compatible!r}, expected a GIC")
        cells = intc.value("#interrupt-cells")
        if cells is None or len(cells) != 4 or struct.unpack("<I", cells)[0] != 3:
            errors.append("/arm-io/intc/#interrupt-cells must be 3 (Apple's encoding)")
        reg = intc.value("reg")
        if reg is None or len(reg) % 16 or len(reg) < 16:
            errors.append("/arm-io/intc/reg does not describe whole address/size windows")
        else:
            address, size = struct.unpack("<QQ", reg[:16])
            if address != 0xF9000000 or size < 8:
                errors.append("/arm-io/intc: the window must cover GICD_TYPER at 0x4")
        if b"gic-2" in compatible or b"qgic2" in compatible:
            notes.append("/arm-io/intc is a GICv2; ArmCpu's interrupt path in this tree is GICv3-only (blocker 2)")

    sdhci = next((child for child in arm_io.children
                  if (child.value("compatible") or b"").find(b"qcom,sdhci-msm-v4") >= 0), None)
    if sdhci is None:
        errors.append("/arm-io has no node compatible with qcom,sdhci-msm-v4")
        return
    compatible = sdhci.value("compatible") or b""
    if b"qcom,msm8994-sdhci" not in compatible:
        errors.append("/arm-io/sdhci compatible list does not name qcom,msm8994-sdhci")
    reg = sdhci.value("reg")
    if reg is None or len(reg) != 32:
        errors.append(f"/arm-io/{sdhci.name}/reg is {0 if reg is None else len(reg)} bytes, expected two 16-byte windows")
    interrupts = sdhci.value("interrupts")
    if interrupts is None or not interrupts:
        errors.append(f"/arm-io/{sdhci.name} has no interrupts")
    elif len(interrupts) % 12:
        errors.append(f"/arm-io/{sdhci.name}/interrupts is {len(interrupts)} bytes; each interrupt is three 32-bit cells")
    clock = sdhci.value("clock-frequency")
    if clock is None or len(clock) != 4:
        errors.append(f"/arm-io/{sdhci.name} has no 32-bit clock-frequency")
    if sdhci.name.startswith("sdhci@") and sdhci.value("reg") is not None:
        address = struct.unpack("<Q", reg[:8])[0]
        if f"@{address:x}" != sdhci.name[len("sdhci"):]:
            errors.append(f"/arm-io/{sdhci.name} disagrees with its own reg address {address:#x}")

    # NativeRmi4 reads QUP_I2C_STATUS at 0x404 through the one QUP window. A
    # size of 0x400 ends on the word before that register.
    qup = next((child for child in arm_io.children
                if (child.value("compatible") or b"").find(b"qcom,i2c-msm-v2") >= 0), None)
    if qup is None:
        errors.append("/arm-io has no node compatible with qcom,i2c-msm-v2")
    else:
        reg = qup.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{qup.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9923000 or size < 0x408:
                errors.append(f"/arm-io/{qup.name}: the window must cover I2C status at 0x404")
        interrupts = qup.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{qup.name}/interrupts must be three 32-bit cells")
        elif struct.unpack("<III", interrupts)[1] != 95:
            errors.append(f"/arm-io/{qup.name}/interrupts must name SPI 95")
        touch = qup.value("touch-compatible") or b""
        if b"synaptics,rmi4" not in touch:
            errors.append(f"/arm-io/{qup.name}/touch-compatible must name synaptics,rmi4")
        for name, want in (("touch-address", 0x4B), ("touch-reset-gpio", 38), ("touch-irq-gpio", 77)):
            value = qup.value(name)
            if value is None or len(value) != 4 or struct.unpack("<I", value)[0] != want:
                errors.append(f"/arm-io/{qup.name}/{name} must be {want}")

    # NativeSpeakerBus reads QUP_I2C_STATUS at 0x404 of the loudspeaker bus.
    # A size of 0x400 ends on the word before that register. This is not
    # the touch QUP at 0xf9923000.
    speaker = next((child for child in arm_io.children
                    if child.name == "i2c@f9924000"), None)
    if speaker is None:
        errors.append("/arm-io has no i2c@f9924000 node")
    else:
        compatible = speaker.value("compatible") or b""
        if b"qcom,i2c-msm-v2" not in compatible:
            errors.append(f"/arm-io/{speaker.name}/compatible must name qcom,i2c-msm-v2")
        reg = speaker.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{speaker.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9924000 or size < 0x408:
                errors.append(f"/arm-io/{speaker.name}: the window must cover speaker I2C status at 0x404")
        interrupts = speaker.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{speaker.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 96 or cells[2] != 4:
                errors.append(f"/arm-io/{speaker.name}/interrupts must name SPI 96 with Apple cell 4")
        clock = speaker.value("clock-frequency")
        if clock is None or len(clock) != 4 or struct.unpack("<I", clock)[0] != 100000:
            errors.append(f"/arm-io/{speaker.name}/clock-frequency must be 100000")
        amp = speaker.value("speaker-compatible") or b""
        if b"ti,tas2552" not in amp:
            errors.append(f"/arm-io/{speaker.name}/speaker-compatible must name ti,tas2552")
        address_prop = speaker.value("speaker-address")
        if address_prop is None or len(address_prop) != 4 or struct.unpack("<I", address_prop)[0] != 0x40:
            errors.append(f"/arm-io/{speaker.name}/speaker-address must be 0x40")
        enable = speaker.value("speaker-enable-gpio")
        if enable is None or len(enable) != 4 or struct.unpack("<I", enable)[0] != 12:
            errors.append(f"/arm-io/{speaker.name}/speaker-enable-gpio must be 12")

    # NativeBlspBam reads the NDP revision at offset 0x4. A 4-byte window
    # stops on that word. The node name keeps BLSP1 off this match.
    bam = next((child for child in arm_io.children
                if child.name == "qcom,sps-dma@f9944000"), None)
    if bam is None:
        errors.append("/arm-io has no qcom,sps-dma@f9944000 node")
    else:
        compatible = bam.value("compatible") or b""
        if b"qcom,sps-dma" not in compatible:
            errors.append(f"/arm-io/{bam.name}/compatible must name qcom,sps-dma")
        reg = bam.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{bam.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9944000 or size < 8:
                errors.append(f"/arm-io/{bam.name}: the window must cover the BAM revision at 0x4")
        interrupts = bam.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{bam.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 239 or cells[2] != 4:
                errors.append(f"/arm-io/{bam.name}/interrupts must name SPI 239 with Apple cell 4")
        threshold = bam.value("summing-threshold")
        if threshold is None or len(threshold) != 4 or struct.unpack("<I", threshold)[0] != 10:
            errors.append(f"/arm-io/{bam.name}/summing-threshold must be 10")
        register_map = bam.value("register-map") or b""
        if b"ndp" not in register_map:
            errors.append(f"/arm-io/{bam.name}/register-map must name ndp")

    # NativeBlsp1Bam reads the NDP revision at offset 0x4 of a different
    # window. A 4-byte window stops on that word. The node name keeps
    # this match off the BLSP2 node.
    bam1 = next((child for child in arm_io.children
                 if child.name == "qcom,sps-dma@f9904000"), None)
    if bam1 is None:
        errors.append("/arm-io has no qcom,sps-dma@f9904000 node")
    else:
        compatible = bam1.value("compatible") or b""
        if b"qcom,sps-dma" not in compatible:
            errors.append(f"/arm-io/{bam1.name}/compatible must name qcom,sps-dma")
        reg = bam1.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{bam1.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9904000 or size < 8:
                errors.append(f"/arm-io/{bam1.name}: the window must cover the BLSP1 revision at 0x4")
        interrupts = bam1.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{bam1.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 238 or cells[2] != 4:
                errors.append(f"/arm-io/{bam1.name}/interrupts must name SPI 238 with Apple cell 4")
        threshold = bam1.value("summing-threshold")
        if threshold is None or len(threshold) != 4 or struct.unpack("<I", threshold)[0] != 10:
            errors.append(f"/arm-io/{bam1.name}/summing-threshold must be 10")
        register_map = bam1.value("register-map") or b""
        if b"ndp" not in register_map:
            errors.append(f"/arm-io/{bam1.name}/register-map must name ndp")

    # NativeUsbBam reads the NDP revision at offset 0x4 of the USB BAM.
    # A 4-byte window stops on that word. The node name keeps this match
    # off BLSP1 and BLSP2.
    usb_bam = next((child for child in arm_io.children
                    if child.name == "qcom,usbbam@f9304000"), None)
    if usb_bam is None:
        errors.append("/arm-io has no qcom,usbbam@f9304000 node")
    else:
        compatible = usb_bam.value("compatible") or b""
        if b"qcom,usb-bam-msm" not in compatible:
            errors.append(f"/arm-io/{usb_bam.name}/compatible must name qcom,usb-bam-msm")
        reg = usb_bam.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{usb_bam.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9304000 or size < 8:
                errors.append(f"/arm-io/{usb_bam.name}: the window must cover the USB BAM revision at 0x4")
        interrupts = usb_bam.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{usb_bam.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 132 or cells[2] != 4:
                errors.append(f"/arm-io/{usb_bam.name}/interrupts must name SPI 132 with Apple cell 4")
        threshold = usb_bam.value("override-threshold")
        if threshold is None or len(threshold) != 4 or struct.unpack("<I", threshold)[0] != 0x4001:
            errors.append(f"/arm-io/{usb_bam.name}/override-threshold must be 0x4001")
        register_map = usb_bam.value("register-map") or b""
        if b"ndp" not in register_map:
            errors.append(f"/arm-io/{usb_bam.name}/register-map must name ndp")

    # NativePrng reads PRNG_CONFIG at offset 0x104. A 0x104 window stops
    # on that word.
    rng = next((child for child in arm_io.children
                if child.name == "rng@f9bff000"), None)
    if rng is None:
        errors.append("/arm-io has no rng@f9bff000 node")
    else:
        compatible = rng.value("compatible") or b""
        if b"qcom,msm-rng" not in compatible:
            errors.append(f"/arm-io/{rng.name}/compatible must name qcom,msm-rng")
        reg = rng.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{rng.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9BFF000 or size < 0x108:
                errors.append(f"/arm-io/{rng.name}: the window must cover PRNG config at 0x104")
        clock = rng.value("clock-name") or b""
        if b"iface_clk" not in clock:
            errors.append(f"/arm-io/{rng.name}/clock-name must name iface_clk")

    # NativeTmc reads DEVID at offset 0xFC8 of the ETF. A 0xFC8 window
    # stops on that word. The ETR shares the compatible and is not a node.
    tmc = next((child for child in arm_io.children
                if child.name == "tmc@fc325000"), None)
    if tmc is None:
        errors.append("/arm-io has no tmc@fc325000 node")
    else:
        compatible = tmc.value("compatible") or b""
        if b"arm,coresight-tmc" not in compatible:
            errors.append(f"/arm-io/{tmc.name}/compatible must name arm,coresight-tmc")
        reg = tmc.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{tmc.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xFC325000 or size < 0xFCC:
                errors.append(f"/arm-io/{tmc.name}: the window must cover TMC DEVID at 0xFC8")
        clocks = tmc.value("clock-names") or b""
        if b"core_clk" not in clocks or b"core_a_clk" not in clocks:
            errors.append(f"/arm-io/{tmc.name}/clock-names must name core_clk and core_a_clk")

    # NativeJtagFuse reads OEM_CONFIG1 at offset 4. A 4-byte window stops
    # on that word. The CoreSight fuse names the same address and is not
    # a second node.
    fuse = next((child for child in arm_io.children
                 if child.name == "jtagfuse@fc4be024"), None)
    if fuse is None:
        errors.append("/arm-io has no jtagfuse@fc4be024 node")
    else:
        compatible = fuse.value("compatible") or b""
        if b"qcom,jtag-fuse" not in compatible:
            errors.append(f"/arm-io/{fuse.name}/compatible must name qcom,jtag-fuse")
        reg = fuse.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{fuse.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xFC4BE024 or size < 8:
                errors.append(f"/arm-io/{fuse.name}: the window must cover JTAG fuse config1 at 0x4")

    # NativeMemTimer reads CNTTIDR at offset 0x08. An 8-byte window stops
    # on that word. The timer frames are not nodes.
    timer = next((child for child in arm_io.children
                  if child.name == "timer@f9020000"), None)
    if timer is None:
        errors.append("/arm-io has no timer@f9020000 node")
    else:
        compatible = timer.value("compatible") or b""
        if b"arm,armv7-timer-mem" not in compatible:
            errors.append(f"/arm-io/{timer.name}/compatible must name arm,armv7-timer-mem")
        reg = timer.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{timer.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9020000 or size < 0x0C:
                errors.append(f"/arm-io/{timer.name}: the window must cover CNTTIDR at 0x08")
        clock = timer.value("clock-frequency")
        if clock is None or len(clock) != 4 or struct.unpack("<I", clock)[0] != 19200000:
            errors.append(f"/arm-io/{timer.name}/clock-frequency must be 19200000")

    # NativeTpdm reads PIDR0 at offset 0xFE0. A 0xFE0 window stops on that
    # word. The TPDA shares no compatible with this node and is not a node.
    tpdm = next((child for child in arm_io.children
                 if child.name == "tpdm@fbb90000"), None)
    if tpdm is None:
        errors.append("/arm-io has no tpdm@fbb90000 node")
    else:
        compatible = tpdm.value("compatible") or b""
        if b"qcom,coresight-tpdm" not in compatible:
            errors.append(f"/arm-io/{tpdm.name}/compatible must name qcom,coresight-tpdm")
        reg = tpdm.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{tpdm.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xFBB90000 or size < 0xFE4:
                errors.append(f"/arm-io/{tpdm.name}: the window must cover TPDM PIDR0 at 0xFE0")
        clocks = tpdm.value("clock-names") or b""
        if b"core_clk" not in clocks or b"core_a_clk" not in clocks:
            errors.append(f"/arm-io/{tpdm.name}/clock-names must name core_clk and core_a_clk")

    # NativeSaw reads the version word at offset 0xFD0 of the CCI SAW.
    # A 0xFD0 window stops on that word. The cluster SAW has a second
    # window and is not a node.
    saw = next((child for child in arm_io.children
                if child.name == "qcom,spm@f9065000"), None)
    if saw is None:
        errors.append("/arm-io has no qcom,spm@f9065000 node")
    else:
        compatible = saw.value("compatible") or b""
        if b"qcom,spm-v2" not in compatible:
            errors.append(f"/arm-io/{saw.name}/compatible must name qcom,spm-v2")
        reg = saw.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{saw.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9065000 or size < 0xFD4:
                errors.append(f"/arm-io/{saw.name}: the window must cover SAW version at 0xFD0")
        name = saw.value("saw-name") or b""
        if b"system-cci" not in name:
            errors.append(f"/arm-io/{saw.name}/saw-name must name system-cci")

    # NativeJpeg reads JPEG_HW_VERSION at offset 0 of the codec window.
    # A zero-length window stops on that word. The VBIF window and the
    # DMA core are not nodes.
    jpeg = next((child for child in arm_io.children
                 if child.name == "qcom,jpeg@fda1c000"), None)
    if jpeg is None:
        errors.append("/arm-io has no qcom,jpeg@fda1c000 node")
    else:
        compatible = jpeg.value("compatible") or b""
        if b"qcom,jpeg" not in compatible or b"qcom,jpeg_dma" in compatible:
            errors.append(f"/arm-io/{jpeg.name}/compatible must name qcom,jpeg")
        reg = jpeg.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{jpeg.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xFDA1C000 or size < 4:
                errors.append(f"/arm-io/{jpeg.name}: the window must cover JPEG version at 0")
        index = jpeg.value("cell-index")
        if index != struct.pack("<I", 0):
            errors.append(f"/arm-io/{jpeg.name}/cell-index must be 0")

    # NativeCpp reads the version at offset 0 of the third window. A
    # zero-length third window stops on that word. The micro window and
    # the VBIF window are present and are not the read.
    cpp = next((child for child in arm_io.children
                if child.name == "qcom,cpp@fda04000"), None)
    if cpp is None:
        errors.append("/arm-io has no qcom,cpp@fda04000 node")
    else:
        compatible = cpp.value("compatible") or b""
        if b"qcom,cpp" not in compatible:
            errors.append(f"/arm-io/{cpp.name}/compatible must name qcom,cpp")
        reg = cpp.value("reg")
        if reg is None or len(reg) != 3 * 16:
            errors.append(f"/arm-io/{cpp.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected three 16-byte windows (micro, vbif, hw)")
        else:
            windows = [struct.unpack("<QQ", reg[at:at + 16]) for at in range(0, len(reg), 16)]
            if windows[0] != (0xFDA04000, 0x100):
                errors.append(f"/arm-io/{cpp.name}: the micro window is 0xfda04000/0x100")
            if windows[1] != (0xFDA80000, 0x200):
                errors.append(f"/arm-io/{cpp.name}: the VBIF window is 0xfda80000/0x200")
            if windows[2][0] != 0xFDA18000 or windows[2][1] < 4:
                errors.append(f"/arm-io/{cpp.name}: the version window must cover offset 0")
        interrupts = cpp.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{cpp.name}/interrupts must be three 32-bit cells")
        elif struct.unpack("<III", interrupts)[1] != 49:
            errors.append(f"/arm-io/{cpp.name}/interrupts must name SPI 49")

    # NativeCci reads the version at offset 0. A zero-length window stops
    # on that word. The cache devfreq node is not this node.
    cci = next((child for child in arm_io.children
                if child.name == "qcom,cci@fda0c000"), None)
    if cci is None:
        errors.append("/arm-io has no qcom,cci@fda0c000 node")
    else:
        compatible = cci.value("compatible") or b""
        if b"qcom,cci" not in compatible or b"devfreq" in compatible:
            errors.append(f"/arm-io/{cci.name}/compatible must name qcom,cci")
        reg = cci.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{cci.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xFDA0C000 or size < 4:
                errors.append(f"/arm-io/{cci.name}: the window must cover CCI version at 0")
        index = cci.value("cell-index")
        if index != struct.pack("<I", 0):
            errors.append(f"/arm-io/{cci.name}/cell-index must be 0")
        interrupts = cci.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{cci.name}/interrupts must be three 32-bit cells")
        elif struct.unpack("<III", interrupts)[1] != 50:
            errors.append(f"/arm-io/{cci.name}/interrupts must name SPI 50")

    # NativeSpmi reads PMIC_ARB_VERSION at offset 0 of the core window. The
    # Linux node is named qcom,spmi@fc4c0000. That unit address is not the
    # core register. The reg list is core, intr, cnfg.
    arb = next((child for child in arm_io.children
                if (child.value("compatible") or b"").find(b"qcom,spmi-pmic-arb") >= 0), None)
    if arb is None:
        errors.append("/arm-io has no node compatible with qcom,spmi-pmic-arb")
    else:
        reg = arb.value("reg")
        if reg is None or len(reg) != 3 * 16:
            errors.append(f"/arm-io/{arb.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected three 16-byte windows (core, intr, cnfg)")
        else:
            windows = [struct.unpack("<QQ", reg[at:at + 16]) for at in range(0, len(reg), 16)]
            if windows[0] != (0xFC4CF000, 0x1000):
                errors.append(f"/arm-io/{arb.name}: the core window is 0xfc4cf000")
            if windows[1] != (0xFC4CB000, 0x1000):
                errors.append(f"/arm-io/{arb.name}: the intr window is 0xfc4cb000")
            if windows[2] != (0xFC4CA000, 0x1000):
                errors.append(f"/arm-io/{arb.name}: the cnfg window is 0xfc4ca000")
        interrupts = arb.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{arb.name}/interrupts must be three 32-bit cells")
        elif struct.unpack("<III", interrupts)[1] != 190:
            errors.append(f"/arm-io/{arb.name}/interrupts must name SPI 190")

    # NativeDwc3 reads GSNPSID at 0xc120 through the device-tree window.
    # A size of 0xc000 ends before that word. The third interrupt cell is
    # Apple's encoding. The Linux helper's 0x20 addend is not this offset.
    usb = next((child for child in arm_io.children
                if (child.value("compatible") or b"").find(b"synopsys,dwc3") >= 0), None)
    if usb is None:
        errors.append("/arm-io has no node compatible with synopsys,dwc3")
    else:
        reg = usb.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{usb.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xF9200000 or size < 0xC124:
                errors.append(f"/arm-io/{usb.name}: the window must cover GSNPSID at 0xc120")
        interrupts = usb.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{usb.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 131 or cells[2] != 4:
                errors.append(f"/arm-io/{usb.name}/interrupts must name SPI 131 with Apple cell 4")
        speed = usb.value("maximum-speed") or b""
        if b"high-speed" not in speed:
            errors.append(f"/arm-io/{usb.name}/maximum-speed must name high-speed")

    # NativeQce reads CRYPTO_VERSION_REG at 0x1a000 through the first window.
    # A size of 0x1a000 ends on the first byte of that word. The BAM window
    # is the second reg entry. qcedev names the same addresses and is not a
    # second node.
    qce = next((child for child in arm_io.children
                if (child.value("compatible") or b"").find(b"qcom,qcrypto") >= 0), None)
    if qce is None:
        errors.append("/arm-io has no node compatible with qcom,qcrypto")
    else:
        reg = qce.value("reg")
        if reg is None or len(reg) != 2 * 16:
            errors.append(f"/arm-io/{qce.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected two 16-byte windows (crypto-base, bam)")
        else:
            windows = [struct.unpack("<QQ", reg[at:at + 16]) for at in range(0, len(reg), 16)]
            if windows[0][0] != 0xFD440000 or windows[0][1] < 0x1A004:
                errors.append(f"/arm-io/{qce.name}: the window must cover CRYPTO_VERSION at 0x1a000")
            if windows[1] != (0xFD444000, 0x9000):
                errors.append(f"/arm-io/{qce.name}: the BAM window is 0xfd444000/0x9000")
        interrupts = qce.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{qce.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 236 or cells[2] != 4:
                errors.append(f"/arm-io/{qce.name}/interrupts must name SPI 236 with Apple cell 4")
        instance = qce.value("ce-instance")
        if instance is None or len(instance) != 4 or struct.unpack("<I", instance)[0] != 1:
            errors.append(f"/arm-io/{qce.name}/ce-instance must be 1")

    # NativeSlim reads the version word at offset 0 of slimbus_physical.
    # A zero-length window does not cover that word. The BAM window is the
    # second reg entry. The codec child is not a second node.
    slim = next((child for child in arm_io.children
                 if (child.value("compatible") or b"").find(b"qcom,slim-ngd") >= 0), None)
    if slim is None:
        errors.append("/arm-io has no node compatible with qcom,slim-ngd")
    else:
        reg = slim.value("reg")
        if reg is None or len(reg) != 2 * 16:
            errors.append(f"/arm-io/{slim.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected two 16-byte windows (slimbus, bam)")
        else:
            windows = [struct.unpack("<QQ", reg[at:at + 16]) for at in range(0, len(reg), 16)]
            if windows[0][0] != 0xFE12F000 or windows[0][1] < 4:
                errors.append(f"/arm-io/{slim.name}: the window must cover the version word at offset 0")
            if windows[1] != (0xFE104000, 0x20000):
                errors.append(f"/arm-io/{slim.name}: the BAM window is 0xfe104000/0x20000")
        interrupts = slim.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{slim.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 163 or cells[2] != 4:
                errors.append(f"/arm-io/{slim.name}/interrupts must name SPI 163 with Apple cell 4")
        cell = slim.value("cell-index")
        if cell is None or len(cell) != 4 or struct.unpack("<I", cell)[0] != 1:
            errors.append(f"/arm-io/{slim.name}/cell-index must be 1")

    # NativeCsid reads the hardware version at offset 0 of CSID0.
    # A zero-length window does not cover that word. CSID1 is not a node.
    csid = next((child for child in arm_io.children
                 if (child.value("compatible") or b"").find(b"qcom,csid-v3.1") >= 0), None)
    if csid is None:
        errors.append("/arm-io has no node compatible with qcom,csid-v3.1")
    else:
        reg = csid.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{csid.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xFDA08000 or size < 4:
                errors.append(f"/arm-io/{csid.name}: the window must cover the CSID version at offset 0")
        interrupts = csid.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{csid.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 51 or cells[2] != 4:
                errors.append(f"/arm-io/{csid.name}/interrupts must name SPI 51 with Apple cell 4")
        cell = csid.value("cell-index")
        if cell is None or len(cell) != 4 or struct.unpack("<I", cell)[0] != 0:
            errors.append(f"/arm-io/{csid.name}/cell-index must be 0")
        sensor = csid.value("sensor-name") or b""
        if b"mot_imx230" not in sensor:
            errors.append(f"/arm-io/{csid.name}/sensor-name must name mot_imx230")

    # NativeIpa reads the version at offset 0x20034 of ipa-base.
    # A window of 0x20034 stops on that word. bam-base is not a second window.
    ipa_node = next((child for child in arm_io.children
                     if (child.value("compatible") or b"").find(b"qcom,ipa") >= 0), None)
    if ipa_node is None:
        errors.append("/arm-io has no node compatible with qcom,ipa")
    else:
        reg = ipa_node.value("reg")
        if reg is None or len(reg) != 16:
            errors.append(f"/arm-io/{ipa_node.name}/reg is {0 if reg is None else len(reg)} bytes, "
                          "expected one 16-byte window")
        else:
            address, size = struct.unpack("<QQ", reg)
            if address != 0xFD4C0000 or size < 0x20038:
                errors.append(f"/arm-io/{ipa_node.name}: the window must cover the IPA version at 0x20034")
        interrupts = ipa_node.value("interrupts")
        if interrupts is None or len(interrupts) != 12:
            errors.append(f"/arm-io/{ipa_node.name}/interrupts must be three 32-bit cells")
        else:
            cells = struct.unpack("<III", interrupts)
            if cells[1] != 301 or cells[2] != 4:
                errors.append(f"/arm-io/{ipa_node.name}/interrupts must name SPI 301 with Apple cell 4")
        hw_ver = ipa_node.value("hw-ver")
        if hw_ver is None or len(hw_ver) != 4 or struct.unpack("<I", hw_ver)[0] != 3:
            errors.append(f"/arm-io/{ipa_node.name}/hw-ver must be 3")


def dump(node: Node, depth: int = 0) -> None:
    tail = f"  [{len(node.props)} props, {len(node.children)} children]" if depth else ""
    print("  " * depth + node.name + tail)
    for prop in node.props:
        if prop.name == "name":
            continue
        print("  " * (depth + 1) + f"{prop.name} = {describe(prop.value)}")
    for child in node.children:
        dump(child, depth + 1)


def load_generator():
    spec = importlib.util.spec_from_file_location("lumia950_adt_generator", GENERATOR)
    if spec is None or spec.loader is None:
        raise SystemExit(f"cannot load {GENERATOR}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def self_test() -> int:
    module = load_generator()
    good = module.build_tree(dram_size=0xC0000000, unique_chip_id=0x1122334455667788,
                             chip_id=0x8015, seed=b"\x5a" * 64)
    notes = validate(parse(good), allow_missing_identity=False)
    rejected = 0

    def expect_failure(data: bytes, needle: str, label: str) -> None:
        nonlocal rejected
        try:
            validate(parse(data), allow_missing_identity=False)
        except Error as error:
            if needle not in str(error):
                raise SystemExit(f"{label}: rejected, but for the wrong reason: {error}") from None
        else:
            raise SystemExit(f"{label}: was accepted")
        rejected += 1

    expect_failure(good[:12], "truncated", "truncated header")

    tree = parse(good)
    tree.children = [child for child in tree.children if child.name != "cpus"]
    expect_failure(encode(tree), "/cpus", "missing /cpus")

    tree = parse(good)
    chosen = tree.child("chosen")
    chosen.props = [item for item in chosen.props if item.name != "random-seed"]
    expect_failure(encode(tree), "random-seed", "missing random-seed")

    tree = parse(good)
    chosen = tree.child("chosen")
    prop = chosen.prop("nvram-proxy-data")
    prop.value = prop.value[:16] + b"\0\0\0\0" + prop.value[20:]
    expect_failure(encode(tree), "adler", "bad NVRAM adler")

    tree = parse(good)
    arm_io = tree.child("arm-io")
    sdhci = arm_io.child("sdhci@f9824900")
    sdhci.props = [item if item.name != "reg" else Prop("reg", item.value[:16], item.value_offset, b"")
                   for item in sdhci.props]
    expect_failure(encode(tree), "expected two 16-byte windows", "short sdhci reg")

    no_psci = module.build_tree(dram_size=0xC0000000, cpu_regs=[0, 1], psci_method="none",
                                unique_chip_id=1, chip_id=2, seed=b"\x5a" * 64)
    expect_failure(no_psci, "psci", "two CPUs without PSCI")

    no_identity = module.build_tree(dram_size=0xC0000000, seed=b"\x5a" * 64)
    expect_failure(no_identity, "gethostuuid", "missing identity")
    validate(parse(no_identity), allow_missing_identity=True)

    # The display driver reads gdsc_mdss at 0x2304 through the second window, so
    # a window that stops before it is a read past the end of a mapping.
    tree = parse(good)
    arm_io = tree.child("arm-io")
    mdss = arm_io.child("mdss@fd900000")
    reg = mdss.prop("reg")
    windows = [struct.unpack("<QQ", reg.value[at:at + 16]) for at in range(0, len(reg.value), 16)]
    windows[1] = (windows[1][0], 0x1000)
    mdss.props = [item if item.name != "reg" else
                  Prop("reg", b"".join(struct.pack("<QQ", *window) for window in windows),
                       item.value_offset, b"")
                  for item in mdss.props]
    expect_failure(encode(tree), "gdsc_mdss", "MMSS window too short for gdsc_mdss")

    tree = parse(good)
    arm_io = tree.child("arm-io")
    mdss = arm_io.child("mdss@fd900000")
    mdss.props = [item for item in mdss.props if item.name != "panel-width"]
    expect_failure(encode(tree), "panel-width", "no panel width")

    # Nonzero padding in a real value: the generator never writes it, so patch a copy.
    tree = parse(good)
    chosen = tree.child("chosen")
    prop = chosen.prop("osenvironment")
    padded = bytearray(good)
    padded[prop.value_offset + len(prop.value)] = 0xFF
    expect_failure(bytes(padded), "padding", "nonzero padding")

    # QUP_I2C_STATUS is 0x404. A 0x400 window stops before that word.
    tree = parse(good)
    qup = tree.child("arm-io").child("i2c@f9923000")
    qup.props = [item if item.name != "reg" else
                 Prop("reg", struct.pack("<QQ", 0xF9923000, 0x400), item.value_offset, b"")
                 for item in qup.props]
    expect_failure(encode(tree), "I2C status at 0x404", "QUP window stops before I2C status")

    # The Linux unit address is 0xfc4c0000. The core register is 0xfc4cf000.
    tree = parse(good)
    arb = tree.child("arm-io").child("spmi@fc4cf000")
    reg = arb.prop("reg")
    windows = [struct.unpack("<QQ", reg.value[at:at + 16]) for at in range(0, len(reg.value), 16)]
    windows[0] = (0xFC4C0000, windows[0][1])
    arb.props = [item if item.name != "reg" else
                 Prop("reg", b"".join(struct.pack("<QQ", *window) for window in windows),
                      item.value_offset, b"")
                 for item in arb.props]
    expect_failure(encode(tree), "core window is 0xfc4cf000", "SPMI core uses the unit address")

    # GSNPSID is 0xc120. A 0xc000 window stops before that word.
    tree = parse(good)
    usb = tree.child("arm-io").child("dwc3@f9200000")
    usb.props = [item if item.name != "reg" else
                 Prop("reg", struct.pack("<QQ", 0xF9200000, 0xC000), item.value_offset, b"")
                 for item in usb.props]
    expect_failure(encode(tree), "GSNPSID at 0xc120", "DWC3 window stops before GSNPSID")

    # CRYPTO_VERSION_REG is 0x1a000. A 0x1a000 window stops on that word.
    tree = parse(good)
    qce = tree.child("arm-io").child("qcrypto@fd440000")
    reg = qce.prop("reg")
    windows = [struct.unpack("<QQ", reg.value[at:at + 16]) for at in range(0, len(reg.value), 16)]
    windows[0] = (windows[0][0], 0x1A000)
    qce.props = [item if item.name != "reg" else
                 Prop("reg", b"".join(struct.pack("<QQ", *window) for window in windows),
                      item.value_offset, b"")
                 for item in qce.props]
    expect_failure(encode(tree), "CRYPTO_VERSION at 0x1a000", "QCE window stops on the version word")

    # The version word is offset 0. A zero-length window does not cover it.
    tree = parse(good)
    slim = tree.child("arm-io").child("slim@fe12f000")
    reg = slim.prop("reg")
    windows = [struct.unpack("<QQ", reg.value[at:at + 16]) for at in range(0, len(reg.value), 16)]
    windows[0] = (windows[0][0], 0)
    slim.props = [item if item.name != "reg" else
                  Prop("reg", b"".join(struct.pack("<QQ", *window) for window in windows),
                       item.value_offset, b"")
                  for item in slim.props]
    expect_failure(encode(tree), "version word at offset 0", "SLIM window has no version word")

    # The CSID version is offset 0. A zero-length window does not cover it.
    tree = parse(good)
    csid = tree.child("arm-io").child("csid@fda08000")
    csid.props = [item if item.name != "reg" else
                  Prop("reg", struct.pack("<QQ", 0xFDA08000, 0), item.value_offset, b"")
                  for item in csid.props]
    expect_failure(encode(tree), "CSID version at offset 0", "CSID window has no version word")

    # The IPA version is offset 0x20034. A 0x20034 window stops on that word.
    tree = parse(good)
    ipa_node = tree.child("arm-io").child("ipa@fd4c0000")
    ipa_node.props = [item if item.name != "reg" else
                      Prop("reg", struct.pack("<QQ", 0xFD4C0000, 0x20034), item.value_offset, b"")
                      for item in ipa_node.props]
    expect_failure(encode(tree), "IPA version at 0x20034", "IPA window stops on the version word")

    # Speaker I2C status is offset 0x404. A 0x400 window stops before that word.
    tree = parse(good)
    speaker = tree.child("arm-io").child("i2c@f9924000")
    speaker.props = [item if item.name != "reg" else
                     Prop("reg", struct.pack("<QQ", 0xF9924000, 0x400), item.value_offset, b"")
                     for item in speaker.props]
    expect_failure(encode(tree), "speaker I2C status at 0x404", "speaker QUP window stops before I2C status")

    # The NDP revision is offset 0x4. A 4-byte window stops on that word.
    tree = parse(good)
    bam = tree.child("arm-io").child("qcom,sps-dma@f9944000")
    bam.props = [item if item.name != "reg" else
                 Prop("reg", struct.pack("<QQ", 0xF9944000, 4), item.value_offset, b"")
                 for item in bam.props]
    expect_failure(encode(tree), "BAM revision at 0x4", "BLSP BAM window stops on the revision word")

    # The BLSP1 NDP revision is also offset 0x4. A 4-byte window stops on that word.
    tree = parse(good)
    bam1 = tree.child("arm-io").child("qcom,sps-dma@f9904000")
    bam1.props = [item if item.name != "reg" else
                  Prop("reg", struct.pack("<QQ", 0xF9904000, 4), item.value_offset, b"")
                  for item in bam1.props]
    expect_failure(encode(tree), "BLSP1 revision at 0x4", "BLSP1 BAM window stops on the revision word")

    # The USB BAM NDP revision is offset 0x4. A 4-byte window stops on that word.
    tree = parse(good)
    usb_bam_node = tree.child("arm-io").child("qcom,usbbam@f9304000")
    usb_bam_node.props = [item if item.name != "reg" else
                          Prop("reg", struct.pack("<QQ", 0xF9304000, 4), item.value_offset, b"")
                          for item in usb_bam_node.props]
    expect_failure(encode(tree), "USB BAM revision at 0x4", "USB BAM window stops on the revision word")

    # GIC_DIST_CTR is offset 0x4. A 4-byte distributor window stops on that word.
    tree = parse(good)
    intc = tree.child("arm-io").child("intc")
    reg = intc.prop("reg")
    windows = [struct.unpack("<QQ", reg.value[at:at + 16]) for at in range(0, len(reg.value), 16)]
    windows[0] = (windows[0][0], 4)
    intc.props = [item if item.name != "reg" else
                  Prop("reg", b"".join(struct.pack("<QQ", *window) for window in windows),
                       item.value_offset, b"")
                  for item in intc.props]
    expect_failure(encode(tree), "GICD_TYPER at 0x4", "GIC distributor window stops on the type word")

    # PRNG_CONFIG is offset 0x104. A 0x104 window stops on that word.
    tree = parse(good)
    rng = tree.child("arm-io").child("rng@f9bff000")
    rng.props = [item if item.name != "reg" else
                 Prop("reg", struct.pack("<QQ", 0xF9BFF000, 0x104), item.value_offset, b"")
                 for item in rng.props]
    expect_failure(encode(tree), "PRNG config at 0x104", "PRNG window stops on the config word")

    # DEVID is offset 0xFC8. A 0xFC8 window stops on that word.
    tree = parse(good)
    tmc_node = tree.child("arm-io").child("tmc@fc325000")
    tmc_node.props = [item if item.name != "reg" else
                      Prop("reg", struct.pack("<QQ", 0xFC325000, 0xFC8), item.value_offset, b"")
                      for item in tmc_node.props]
    expect_failure(encode(tree), "TMC DEVID at 0xFC8", "TMC window stops on DEVID")

    # OEM_CONFIG1 is offset 4. A 4-byte window stops on that word.
    tree = parse(good)
    fuse_node = tree.child("arm-io").child("jtagfuse@fc4be024")
    fuse_node.props = [item if item.name != "reg" else
                       Prop("reg", struct.pack("<QQ", 0xFC4BE024, 4), item.value_offset, b"")
                       for item in fuse_node.props]
    expect_failure(encode(tree), "JTAG fuse config1 at 0x4", "JTAG fuse window stops on config 1")

    # CNTTIDR is offset 0x08. An 8-byte window stops on that word.
    tree = parse(good)
    timer_node = tree.child("arm-io").child("timer@f9020000")
    timer_node.props = [item if item.name != "reg" else
                        Prop("reg", struct.pack("<QQ", 0xF9020000, 8), item.value_offset, b"")
                        for item in timer_node.props]
    expect_failure(encode(tree), "CNTTIDR at 0x08", "timer window stops on CNTTIDR")

    # PIDR0 is offset 0xFE0. A 0xFE0 window stops on that word.
    tree = parse(good)
    tpdm_node = tree.child("arm-io").child("tpdm@fbb90000")
    tpdm_node.props = [item if item.name != "reg" else
                       Prop("reg", struct.pack("<QQ", 0xFBB90000, 0xFE0), item.value_offset, b"")
                       for item in tpdm_node.props]
    expect_failure(encode(tree), "TPDM PIDR0 at 0xFE0", "TPDM window stops on PIDR0")

    # The SAW version word is offset 0xFD0. A 0xFD0 window stops on that word.
    tree = parse(good)
    saw_node = tree.child("arm-io").child("qcom,spm@f9065000")
    saw_node.props = [item if item.name != "reg" else
                      Prop("reg", struct.pack("<QQ", 0xF9065000, 0xFD0), item.value_offset, b"")
                      for item in saw_node.props]
    expect_failure(encode(tree), "SAW version at 0xFD0", "SAW window stops on the version word")

    # JPEG_HW_VERSION is offset 0. A zero-length window stops on that word.
    tree = parse(good)
    jpeg_node = tree.child("arm-io").child("qcom,jpeg@fda1c000")
    jpeg_node.props = [item if item.name != "reg" else
                       Prop("reg", struct.pack("<QQ", 0xFDA1C000, 0), item.value_offset, b"")
                       for item in jpeg_node.props]
    expect_failure(encode(tree), "JPEG version at 0", "JPEG window stops on the version word")

    # The CPP version is offset 0 of the third window. A zero-length window stops on that word.
    tree = parse(good)
    cpp_node = tree.child("arm-io").child("qcom,cpp@fda04000")
    reg = cpp_node.prop("reg")
    windows = [struct.unpack("<QQ", reg.value[at:at + 16]) for at in range(0, len(reg.value), 16)]
    windows[2] = (windows[2][0], 0)
    cpp_node.props = [item if item.name != "reg" else
                      Prop("reg", b"".join(struct.pack("<QQ", *window) for window in windows),
                           item.value_offset, b"")
                      for item in cpp_node.props]
    expect_failure(encode(tree), "version window must cover offset 0",
                   "CPP version window stops on the version word")

    # The CCI version is offset 0. A zero-length window stops on that word.
    tree = parse(good)
    cci_node = tree.child("arm-io").child("qcom,cci@fda0c000")
    cci_node.props = [item if item.name != "reg" else
                      Prop("reg", struct.pack("<QQ", 0xFDA0C000, 0), item.value_offset, b"")
                      for item in cci_node.props]
    expect_failure(encode(tree), "CCI version at 0", "CCI window stops on the version word")

    print(f"self-test ok: the good tree passes ({len(notes)} notes) and {rejected} mutants are rejected")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("adt", nargs="?", type=Path, help="ADT sidecar to check")
    parser.add_argument("--dump", action="store_true", help="print the decoded tree")
    parser.add_argument("--allow-missing-identity", action="store_true",
                        help="downgrade the chip-id/unique-chip-id error to a note")
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()

    if args.self_test:
        return self_test()
    if args.adt is None:
        parser.error("pass an ADT file, or --self-test")

    data = args.adt.read_bytes()
    root = parse(data)
    if args.dump:
        dump(root)
    notes = validate(root, allow_missing_identity=args.allow_missing_identity)
    print(f"ADT ok: {args.adt} ({len(data)} bytes, root {root.name})")
    for note in notes:
        print(f"note: {note}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
