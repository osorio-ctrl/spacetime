#!/usr/bin/env python3
"""Import approved Sol/Luna SVG pack into an isolated asset directory.

Usage: python tools/import_official_characters.py /path/SPACETIME_Sol_Luna_SVG.zip
No legacy assets are removed automatically. Run on the art integration branch.
"""
import hashlib
import json
import sys
import zipfile
from pathlib import Path, PurePosixPath
from xml.etree import ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT / "app/src/main/assets/characters/official"
POSES = {"front", "side", "back"}
EXPRS = {
    "sol": {"neutral", "confident", "laughing", "serious", "annoyed", "surprised", "thoughtful", "threatening"},
    "luna": {"neutral", "stern", "angry", "shouting", "embarrassed", "surprised", "sad", "determined"},
}
EXPECTED = {
    f"{kind}/{who}/{pose}.svg"
    for kind in ("adult", "chibi")
    for who in EXPRS
    for pose in POSES
} | {
    f"dialogue/{who}/{pose}.svg"
    for who, poses in EXPRS.items()
    for pose in poses
}
def main():
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    with zipfile.ZipFile(sys.argv[1]) as z:
        names = z.namelist()
        if len(names) != len(set(names)):
            raise ValueError("Duplicate ZIP entries")
        manifest_raw = z.read("manifest.json")
        manifest = json.loads(manifest_raw)
        entries = manifest["assets"]
        if len(entries) != len(EXPECTED) or {x["path"] for x in entries} != EXPECTED:
            raise ValueError("Incomplete or unexpected official character set")
        payloads = {}
        for item in entries:
            name = item["path"]
            if PurePosixPath(name).is_absolute() or ".." in PurePosixPath(name).parts:
                raise ValueError("Unsafe asset path")
            info = z.getinfo(name)
            if info.file_size > 4_000_000:
                raise ValueError("SVG too large: " + name)
            raw = z.read(name)
            if hashlib.sha256(raw).hexdigest() != item["sha256"]:
                raise ValueError("Checksum mismatch: " + name)
            root = ET.fromstring(raw)
            if root.tag != "{http://www.w3.org/2000/svg}svg" or "viewBox" not in root.attrib:
                raise ValueError("Invalid SVG: " + name)
            tags = {el.tag.rsplit("}", 1)[-1] for el in root.iter()}
            if "path" not in tags or tags - {"svg", "title", "defs", "clipPath", "path", "g"}:
                raise ValueError("Non-vector or unsupported content: " + name)
            for el in root.iter():
                for key, value in el.attrib.items():
                    if key.lower().startswith("on") or key.rsplit("}", 1)[-1] == "href":
                        raise ValueError("External/active content: " + name)
                    if "url(" in value and not value.startswith("url(#"):
                        raise ValueError("External URL: " + name)
            payloads[name] = raw
        for name, raw in payloads.items():
            dst = TARGET / name
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes(raw)
        (TARGET / "manifest.json").write_bytes(manifest_raw)
    print(f"Imported {len(payloads)} validated official SVGs to {TARGET}")
    print("No existing scenes, models, animations or shared engine code were deleted.")
if __name__ == "__main__":
    main()
