#!/usr/bin/env python3
"""Static integrity checks on a signed ARM64 build. Does not launch Android."""
import hashlib
import os
from pathlib import Path
import struct
import subprocess
import sys
from zipfile import ZipFile


def require(test, description):
    if not test:
        raise SystemExit("ERROR: " + description)


def check_native(elf):
    require(elf[:6] == b"\x7fELF\x02\x01", "Expected a 64-bit little-endian ELF")
    require(struct.unpack_from("<H", elf, 18)[0] == 183, "e_machine is not AArch64")
    start = struct.unpack_from("<Q", elf, 32)[0]
    size, count = struct.unpack_from("<HH", elf, 54)
    alignments = []
    for i in range(count):
        offset = start + i * size
        if struct.unpack_from("<I", elf, offset)[0] == 1:  # PT_LOAD
            alignments.append(struct.unpack_from("<Q", elf, offset + 48)[0])
    require(alignments and min(alignments) >= 16384, "Insufficient ELF segment alignment")
    print("ELF AArch64, PT_LOAD alignment:", alignments)


def inspect(apk):
    root = Path(__file__).resolve().parents[1]
    tools = Path(os.environ["ANDROID_HOME"]) / "build-tools" / "35.0.0"
    subprocess.run([tools / "apksigner", "verify", "--verbose", "--print-certs", apk], check=True)
    subprocess.run([tools / "zipalign", "-c", "-P", "16", "4", apk], check=True)
    info = subprocess.check_output([tools / "aapt2", "dump", "badging", apk], text=True)
    print(info.splitlines()[0])
    require("package: name='org.spacetime'" in info, "Package identifier mismatch")
    require("launchable-activity:" in info, "No launcher activity")
    with ZipFile(apk) as archive:
        require(archive.testzip() is None, "APK CRC mismatch")
        require(archive.read("classes.dex").startswith(b"dex\n"), "Invalid DEX")
        check_native(archive.read("lib/arm64-v8a/libspacetime.so"))
        modules = sorted(p for p in (root / "shaders").iterdir() if p.suffix in {".comp", ".vert", ".frag"})
        require(modules, "No shaders to check")
        for path in modules:
            binary = archive.read("assets/" + path.name + ".spv")
            require(binary[:4] == b"\x03\x02\x23\x07" and len(binary) % 4 == 0, path.name)
        print("SPIR-V headers:", ", ".join(p.name for p in modules))
        assets = root / "app/src/main/assets"
        for path in assets.rglob("*"):
            if path.is_file() and not path.name.startswith("."):
                require(archive.read("assets/" + path.relative_to(assets).as_posix()) == path.read_bytes(),
                        f"Asset mismatch {path}")
    print("APK SHA-256:", hashlib.sha256(apk.read_bytes()).hexdigest())


if __name__ == "__main__":
    inspect(Path(sys.argv[1]))
