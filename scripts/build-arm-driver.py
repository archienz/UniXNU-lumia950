#!/usr/bin/env python3
"""Compile a device XNU driver against the recorded source-kernel ABI.

Same recipe as the base tree's build-arm-driver.py: replay the compile command
XNU recorded for IOPlatformExpert, swap in the driver source, and check that the
object really is an ARM64 Mach-O object. The differences are the component list
(which also covers this device's drivers) and the archive step.

Run it from the build tree; `unixnu build kernel` does that for every entry of
[kernel] archives in board.toml.
"""
import argparse
import json
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# component -> sources, output directory, extra include directories
COMPONENTS = {
    "ArmDTPlatform": {
        "sources": ["drivers/ArmDTPlatform/ArmDTPlatform.cpp"],
        "out": "armdt-platform",
    },
    "ArmCpu": {
        "sources": ["drivers/ArmCpu/ArmCpu.cpp"],
        "out": "armcpu",
    },
    "NativeSdhci": {
        "sources": ["drivers/NativeSdhci/NativeSdhci.cpp", "drivers/NativeSdhci/SdhciCore.cpp"],
        "out": "native-sdhci",
        # The storage ABI headers are prepared from IOStorageFamily by the kernel step;
        # osfmk is where the recorded recipe resolves <mach/...> from.
        "include": ["drivers/NativeSdhci", "build/storage-abi/include", ".cache/xnu-work/osfmk"],
    },
    "NativeAdreno418": {
        # Rung 1 of the GPU: maps the KGSL and MMSS windows, checks the GDSC state
        # and reads the revision registers. The cores hold the decoding, the ring
        # arithmetic and the command stream; the driver calls the first of those
        # only, but all of them are compiled here so a core that stops being valid
        # ARM64 code fails in this archive rather than the day it is wired.
        "sources": ["drivers/NativeAdreno418/NativeAdreno418.cpp",
                    "drivers/NativeAdreno418/AdrenoCore.cpp",
                    "drivers/NativeAdreno418/IommuCore.cpp",
                    "drivers/NativeAdreno418/CommandStream.cpp"],
        "out": "native-adreno418",
        "include": ["drivers/NativeAdreno418"],
    },
    "NativeMdss": {
        # Rung 1 of the display: maps the MDP, MMSS, both DSI controllers and both PHY windows, proves
        # the mdss power domain is on, and logs what the firmware left scanning.
        # It publishes no framebuffer, so nothing draws into a surface nothing
        # scans out.
        "sources": ["drivers/NativeMdss/NativeMdss.cpp",
                    "drivers/NativeMdss/MdssCore.cpp"],
        "out": "native-mdss",
        "include": ["drivers/NativeMdss"],
    },
    "NativeRmi4": {
        # Rung 1 of the touch path: map the QUP the Synaptics node sits on and
        # read its version, state and I2C status. No transfer is started.
        "sources": ["drivers/NativeRmi4/NativeRmi4.cpp",
                    "drivers/NativeRmi4/RmiCore.cpp"],
        "out": "native-rmi4",
        "include": ["drivers/NativeRmi4"],
    },
    "NativeSpmi": {
        # Rung 1 of the PMIC arbiter: read PMIC_ARB_VERSION in the core window.
        # No command is written, and the fuel gauge is not read.
        "sources": ["drivers/NativeSpmi/NativeSpmi.cpp",
                    "drivers/NativeSpmi/SpmiCore.cpp"],
        "out": "native-spmi",
        "include": ["drivers/NativeSpmi"],
    },
    "NativeDwc3": {
        # Rung 1 of the USB controller: read GSNPSID at 0xc120 in the
        # device-tree window. No core reset is written, and the PHY is not
        # programmed.
        "sources": ["drivers/NativeDwc3/NativeDwc3.cpp",
                    "drivers/NativeDwc3/DwcCore.cpp"],
        "out": "native-dwc3",
        "include": ["drivers/NativeDwc3"],
    },
    "NativeQce": {
        # Rung 1 of the crypto engine: read CRYPTO_VERSION_REG at 0x1A000
        # and CRYPTO_ENGINES_AVAIL. The clock stays off and GOPROC is not
        # written.
        "sources": ["drivers/NativeQce/NativeQce.cpp",
                    "drivers/NativeQce/QceCore.cpp"],
        "out": "native-qce",
        "include": ["drivers/NativeQce"],
    },
    "NativeSlim": {
        # Rung 1 of the SLIMbus controller: read the version word at offset 0.
        # NGD_STATUS is not read and NGD_CFG is not written.
        "sources": ["drivers/NativeSlim/NativeSlim.cpp",
                    "drivers/NativeSlim/SlimCore.cpp"],
        "out": "native-slim",
        "include": ["drivers/NativeSlim"],
    },
    "NativeCsid": {
        # Rung 1 of the CSI decoder: read the version at offset 0 of CSID0.
        # The reset command is not written and the sensor is not read.
        "sources": ["drivers/NativeCsid/NativeCsid.cpp",
                    "drivers/NativeCsid/CsidCore.cpp"],
        "out": "native-csid",
        "include": ["drivers/NativeCsid"],
    },
    "NativeIpa": {
        # Rung 1 of the IPA: read the version at offset 0x20034 of ipa-base.
        # The soft reset is not written and the clock is not enabled.
        "sources": ["drivers/NativeIpa/NativeIpa.cpp",
                    "drivers/NativeIpa/IpaCore.cpp"],
        "out": "native-ipa",
        "include": ["drivers/NativeIpa"],
    },
    "NativeSpeakerBus": {
        # Rung 1 of the loudspeaker I2C controller: read the QUP version.
        # No transfer is started and the TAS2552 enable stays low.
        "sources": ["drivers/NativeSpeakerBus/NativeSpeakerBus.cpp",
                    "drivers/NativeSpeakerBus/SpeakerCore.cpp"],
        "out": "native-speaker-bus",
        "include": ["drivers/NativeSpeakerBus"],
    },
    "NativeBlspBam": {
        # Rung 1 of the BLSP2 BAM: read the NDP revision at offset 0x4.
        # CTRL is not written and the summing threshold is not written.
        "sources": ["drivers/NativeBlspBam/NativeBlspBam.cpp",
                    "drivers/NativeBlspBam/BamCore.cpp"],
        "out": "native-blsp-bam",
        "include": ["drivers/NativeBlspBam"],
    },
    "NativeQgic2": {
        # Rung 1 of the GICv2 distributor: read GIC_DIST_CTR at offset 0x4.
        # GIC_DIST_CTRL is not written and the CPU interface is not mapped.
        "sources": ["drivers/NativeQgic2/NativeQgic2.cpp",
                    "drivers/NativeQgic2/GicCore.cpp"],
        "out": "native-qgic2",
        "include": ["drivers/NativeQgic2"],
    },
    "NativeUart": {
        # Maps the BLSP1 UART. Stores the transmitter-enable word and, when
        # TX is ready, one byte. An all-ones status stores nothing.
        "sources": ["drivers/NativeUart/NativeUart.cpp",
                    "drivers/NativeUart/UartCore.cpp"],
        "out": "native-uart",
        "include": ["drivers/NativeUart"],
    },
    "NativeGop": {
        # Fills the firmware framebuffer DarwinBoot reported at 0x400000.
        # The panel is already scanning that memory.
        "sources": ["drivers/NativeGop/NativeGop.cpp",
                    "drivers/NativeGop/GopCore.cpp"],
        "out": "native-gop",
        "include": ["drivers/NativeGop"],
    },
    "NativePrng": {
        # Rung 1 of the PRNG: read PRNG_CONFIG at offset 0x104.
        # The LFSR is not written and the data register is not read.
        "sources": ["drivers/NativePrng/NativePrng.cpp",
                    "drivers/NativePrng/PrngCore.cpp"],
        "out": "native-prng",
        "include": ["drivers/NativePrng"],
    },
    "NativeTmc": {
        # Rung 1 of the CoreSight ETF: read DEVID at offset 0xFC8.
        # LAR is not written and TMC_CTL is not written.
        "sources": ["drivers/NativeTmc/NativeTmc.cpp",
                    "drivers/NativeTmc/TmcCore.cpp"],
        "out": "native-tmc",
        "include": ["drivers/NativeTmc"],
    },
    "NativeJtagFuse": {
        # Rung 1 of the JTAG fuse: read OEM_CONFIG0 and OEM_CONFIG1.
        # The fuse is not written and JTAG is not enabled.
        "sources": ["drivers/NativeJtagFuse/NativeJtagFuse.cpp",
                    "drivers/NativeJtagFuse/FuseCore.cpp"],
        "out": "native-jtag-fuse",
        "include": ["drivers/NativeJtagFuse"],
    },
    "NativeMemTimer": {
        # Rung 1 of the memory-mapped timer: read CNTTIDR at offset 0x08.
        # CNTCR is not written and the timer frames are not mapped.
        "sources": ["drivers/NativeMemTimer/NativeMemTimer.cpp",
                    "drivers/NativeMemTimer/TimerCore.cpp"],
        "out": "native-mem-timer",
        "include": ["drivers/NativeMemTimer"],
    },
    "NativeTpdm": {
        # Rung 1 of the CoreSight TPDM: read PIDR0 at offset 0xFE0.
        # LAR is not written and TPDM_CMB_CR is not written.
        "sources": ["drivers/NativeTpdm/NativeTpdm.cpp",
                    "drivers/NativeTpdm/TpdmCore.cpp"],
        "out": "native-tpdm",
        "include": ["drivers/NativeTpdm"],
    },
    "NativeSaw": {
        # Rung 1 of the CCI SAW: read the version word at offset 0xFD0.
        # SPM_CTL is not written and the sequence is not written.
        "sources": ["drivers/NativeSaw/NativeSaw.cpp",
                    "drivers/NativeSaw/SawCore.cpp"],
        "out": "native-saw",
        "include": ["drivers/NativeSaw"],
    },
    "NativeJpeg": {
        # Rung 1 of the JPEG codec: read JPEG_HW_VERSION at offset 0.
        # JPEG_RESET is not written and the VBIF window is not mapped.
        "sources": ["drivers/NativeJpeg/NativeJpeg.cpp",
                    "drivers/NativeJpeg/JpegCore.cpp"],
        "out": "native-jpeg",
        "include": ["drivers/NativeJpeg"],
    },
    "NativeCpp": {
        # Rung 1 of the camera post-processor: read the version at
        # offset 0 of the cpp_hw window. The VBIF window is not written.
        "sources": ["drivers/NativeCpp/NativeCpp.cpp",
                    "drivers/NativeCpp/CppCore.cpp"],
        "out": "native-cpp",
        "include": ["drivers/NativeCpp"],
    },
    "NativeCci": {
        # Rung 1 of the camera I2C block: read the version at offset 0.
        # CCI_RESET_CMD is not written and the I2C pins are not toggled.
        "sources": ["drivers/NativeCci/NativeCci.cpp",
                    "drivers/NativeCci/CciCore.cpp"],
        "out": "native-cci",
        "include": ["drivers/NativeCci"],
    },
    "NativeBlsp1Bam": {
        # Rung 1 of the BLSP1 BAM: read the NDP revision at offset 0x4.
        # CTRL and the summing threshold are not written. BLSP2 is a
        # different window.
        "sources": ["drivers/NativeBlsp1Bam/NativeBlsp1Bam.cpp",
                    "drivers/NativeBlsp1Bam/Bam1Core.cpp"],
        "out": "native-blsp1-bam",
        "include": ["drivers/NativeBlsp1Bam"],
    },
    "NativeUsbBam": {
        # Rung 1 of the USB BAM: read the NDP revision at offset 0x4.
        # CTRL and the override threshold are not written. The DBM and
        # the DWC3 core are different windows.
        "sources": ["drivers/NativeUsbBam/NativeUsbBam.cpp",
                    "drivers/NativeUsbBam/UsbBamCore.cpp"],
        "out": "native-usb-bam",
        "include": ["drivers/NativeUsbBam"],
    },
    "NativeLegacyDisplay": {
        # Not a matched driver: it exists so the kernel link resolves the probe symbol
        # that upstream's bsd_init.c calls without an XNU_NATIVE_LEGACY_DISPLAY guard.
        "sources": ["drivers/NativeLegacyDisplay/NativeLegacyDisplay.cpp"],
        "out": "native-legacy-display",
    },
    "NativeRamBlock": {
        "sources": ["drivers/NativeRamBlock/NativeRamBlock.cpp"],
        "out": "native-ram-block",
        "include": ["build/storage-abi/include"],
    },
}

RECIPE = ROOT / "build/xnu/ios-obj/DEVELOPMENT_ARM64_BCM2837/iokit/DEVELOPMENT/IOPlatformExpert.cpo.json"

MH_MAGIC_64 = 0xFEEDFACF
CPU_TYPE_ARM64 = 0x0100000C
MH_OBJECT = 1


def check_object(path):
    """The three fields a driver object must have to link into this kernel."""
    data = path.read_bytes()[:32]
    if len(data) < 32:
        raise SystemExit(f"{path}: shorter than a Mach-O header")
    magic, cputype, _subtype, filetype = struct.unpack("<IIII", data[:16])
    if magic != MH_MAGIC_64:
        raise SystemExit(f"{path}: magic 0x{magic:08x}, expected 0x{MH_MAGIC_64:08x}")
    if cputype != CPU_TYPE_ARM64:
        raise SystemExit(f"{path}: cputype 0x{cputype:08x}, expected 0x{CPU_TYPE_ARM64:08x}")
    if filetype != MH_OBJECT:
        raise SystemExit(f"{path}: filetype {filetype}, expected {MH_OBJECT}")


def build_command(record, source, destination, include_dirs):
    command = []
    arguments = record["arguments"]
    index = 0
    while index < len(arguments):
        value = arguments[index]
        if value == record["file"]:
            command.append(str(source))
        elif value == "-o":
            command.extend(["-o", str(destination)])
            index += 1
        elif value == "-Xclang" and arguments[index + 1].startswith("-W"):
            index += 1
        elif not value.startswith("-W"):
            command.append(value)
        index += 1

    command.extend([
        "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter",
        "-Wno-c99-designator", "-Wno-reorder-init-list",
        "-Wno-deprecated-enum-enum-conversion", "-Wno-unnecessary-virtual-specifier",
    ])
    for directory in include_dirs:
        command.extend(["-I", str(directory)])
    return command


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("component", choices=sorted(COMPONENTS))
    args = parser.parse_args()

    spec = COMPONENTS[args.component]
    if not RECIPE.is_file():
        raise SystemExit(
            f"No compile record at {RECIPE}. The kernel step must run first, and it needs a "
            "macOS host: the XNU build is not supported on this machine."
        )

    record = json.loads(RECIPE.read_text().strip().rstrip(","))
    output = ROOT / "build" / spec["out"]
    output.mkdir(parents=True, exist_ok=True)
    include_dirs = [ROOT / directory for directory in spec.get("include", [])]

    objects = []
    for source_name in spec["sources"]:
        source = ROOT / source_name
        if not source.is_file():
            raise SystemExit(f"{source} is missing: is the module linked into the build tree?")
        destination = output / (source.stem + ".o")
        command = build_command(record, source, destination, include_dirs)
        subprocess.run(command, cwd=record["directory"], check=True)
        check_object(destination)
        objects.append(destination)

    if shutil.which("ar") is None:
        raise SystemExit("ar is not on PATH")
    archive = output / f"lib{args.component}.a"
    subprocess.run(["ar", "rcs", str(archive)] + [str(o) for o in objects], check=True)
    print(f"{args.component}: {archive}")
    print(f"  link with  -Wl,-force_load,{archive}")


if __name__ == "__main__":
    sys.exit(main())
