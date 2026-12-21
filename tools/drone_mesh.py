#!/usr/bin/env python3
"""Convert four CC BY 4.0 Sketchfab drone surveys to offline MSH1 assets.

Run with Python 3.11+, NumPy, Pillow and meshoptimizer==0.2.30a0.
See docs/drone_mesh.md for provenance, licences and scale assumptions.
"""

import argparse
import hashlib
import io
import json
import struct
import urllib.request
from pathlib import Path

import numpy as np
from PIL import Image


def parse(data, *, ignore_lines=False):
    """Read the single-material, triangle-list, embedded GLB files selected here."""
    if struct.unpack_from("<4s2I", data) != (b"glTF", 2, len(data)):
        raise ValueError("Invalid GLB")
    length, kind = struct.unpack_from("<I4s", data, 12)
    if kind != b"JSON" or struct.unpack_from("<4s", data, 24 + length)[0] != b"BIN\x00":
        raise ValueError("Expected JSON and BIN chunks")
    d = json.loads(data[20 : 20 + length])
    binary = memoryview(data)[28 + length :]

    def view(i):
        v = d["bufferViews"][i]
        offset = v.get("byteOffset", 0)
        return binary[offset : offset + v["byteLength"]]

    def array(i):
        a = d["accessors"][i]
        components = {"SCALAR": 1, "VEC2": 2, "VEC3": 3}[a["type"]]
        dtype = {5123: "<u2", 5125: "<u4", 5126: "<f4"}[a["componentType"]]
        size = np.dtype(dtype).itemsize
        stride = d["bufferViews"][a["bufferView"]].get("byteStride", components * size)
        return np.ndarray(
            (a["count"], components),
            dtype=dtype,
            buffer=view(a["bufferView"]),
            offset=a.get("byteOffset", 0),
            strides=(stride, size),
        )

    parts = []
    faces = []

    def walk(i, parent):
        n = d["nodes"][i]
        if any(k in n for k in ("rotation", "translation", "scale")):
            raise ValueError("Unsupported node transform")
        m = parent @ np.array(n.get("matrix", np.eye(4))).reshape(4, 4).T
        if "mesh" in n:
            for p in d["meshes"][n["mesh"]]["primitives"]:
                if ignore_lines and p.get("mode") == 1:
                    continue
                if p.get("mode", 4) != 4 or p["material"] != 0:
                    raise ValueError("Unexpected material")
                xyz = array(p["attributes"]["POSITION"]) @ m[:3, :3].T + m[:3, 3]
                uv = array(p["attributes"]["TEXCOORD_0"])
                indices = array(p["indices"]).astype("<u4").reshape(-1, 3)
                faces.append(indices + sum(map(len, parts)))
                parts.append(np.column_stack((xyz, uv)))
        for child in n.get("children", []):
            walk(child, m)

    for root in d["scenes"][d.get("scene", 0)]["nodes"]:
        walk(root, np.eye(4))
    mesh = np.concatenate(parts)
    minimum = mesh[:, :3].min(axis=0)
    maximum = mesh[:, :3].max(axis=0)
    mesh[:, [0, 2]] -= (maximum + minimum)[[0, 2]] * 0.5
    mesh[:, 1] -= minimum[1]
    if len(d["images"]) != 1:
        raise ValueError("Expected one embedded texture atlas")
    texture = Image.open(io.BytesIO(view(d["images"][0]["bufferView"])))
    return mesh.astype("<f4"), np.concatenate(faces), texture, d["asset"]["extras"]


ROOT = Path(__file__).resolve().parents[1]
BASE = "https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/"
# Zenodo record, Objaverse archive path, original SHA-256, unit conversion,
# face target. The first GLB was normalised for viewing on Sketchfab.
MODELS = [
    (
        10324567,
        "000-156/4b2c77fad2ae4c8e90babc018e16a3b8.glb",
        "966c751063333e31c16e3ed60247fb4416427db2b3071ccd6be8ecf16ba18c9f",
        1 / 0.0339057482779026,
        290000,
    ),
    (
        10354412,
        "000-116/9bf88ff4db394c48b39cfe7e2a84814d.glb",
        "dc0cd564e910e8e89ff93776e4001d87445ae0f5a6f63340896576589f3fef24",
        1,
        180000,
    ),
    (
        10233326,
        "000-129/413329fe25b14706bcfbd13f0b0fd13a.glb",
        "a8b855da5ed545c166418a04209853133a51aee7d159c4e66bc22b20b98c96dc",
        1,
        190000,
    ),
    (
        10325758,
        "000-034/567820f16630497f9e9b1a9282605303.glb",
        "6f13c5ce68e34cb2a53ab8a2d275ecfafbe542fed8891e5841603b8edd6449c0",
        1,
        100000,
    ),
]


def simplify(vertices, faces, target):
    # Merge identical attributes across GLB draw calls, but keep distinct
    # texture coordinates at chart boundaries. Never interpolate across seams.
    data, mapping = np.unique(vertices, axis=0, return_inverse=True)
    triangles = mapping.ravel()[faces.ravel()].astype(np.uint32)
    if triangles.size > target * 3:
        import meshoptimizer

        out = np.empty_like(triangles)
        count = meshoptimizer.simplify(
            out,
            triangles,
            np.ascontiguousarray(data[:, :3]),
            target_index_count=target * 3,
            target_error=0.003,
        )
        triangles = out[:count]
    used, idx = np.unique(triangles, return_inverse=True)
    return data[used], idx.astype("<u4")


def convert(source, scale, target):
    vertices, faces, image, credit = parse(source)
    if not credit["license"].startswith("CC-BY-4.0 ") or image.size != (1024, 1024):
        raise ValueError("Unexpected licence or texture size")
    v, i = simplify(vertices, faces, target)
    v[:, :3] *= scale
    # Restore exact bounds after simplification. X/Z centre, Y up from base.
    lo = v[:, :3].min(axis=0)
    hi = v[:, :3].max(axis=0)
    origin = (lo + hi) * 0.5
    origin[1] = lo[1]
    v[:, :3] -= origin
    if not np.isfinite(v).all() or i.size % 3 or i.size > 900000 or i.max() >= len(v):
        raise ValueError("Invalid geometry")
    rgb = image.convert("RGB").tobytes()
    package = (
        struct.pack("<4sII", b"MSH1", len(v), i.size)
        + v.astype("<f4").tobytes()
        + i.tobytes()
        + rgb
    )
    print(credit["title"], credit["author"], credit["source"])
    print(
        f"  {len(v)} vertices, {i.size // 3} triangles, XYZ {hi - lo}, {len(package)} bytes"
    )
    return package, credit


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache", type=Path, default=ROOT / "build" / "drone")
    parser.add_argument("--out", type=Path, default=ROOT / "app/src/main/assets")
    args = parser.parse_args()
    args.cache.mkdir(parents=True, exist_ok=True)
    args.out.mkdir(parents=True, exist_ok=True)
    notices = [
        "SPACETIME · Fotogrametría aérea",
        "Los modelos y texturas siguientes se distribuyen bajo CC BY 4.0.",
        "https://creativecommons.org/licenses/by/4.0/",
        "Copia de los GLB originales a través de Objaverse 1.0.",
        "https://huggingface.co/datasets/allenai/objaverse",
        "Adaptación para SPACETIME. Se aplicaron las transformaciones de escena,",
        "se centró cada modelo y se eliminaron vértices idénticos. Geometría",
        "y texturas se convirtieron al formato MSH1 y RGB. Avenue Rd recupera",
        "la escala anterior a la normalización. Los modelos 1 y 2 se simplificaron.",
    ]
    for slot, (record, key, expected, scale, target) in enumerate(MODELS, 1):
        cached = args.cache / f"{record}.glb"
        if cached.is_file():
            source = cached.read_bytes()
        else:
            with urllib.request.urlopen(BASE + key, timeout=120) as response:
                source = response.read()
        if hashlib.sha256(source).hexdigest() != expected:
            raise ValueError(f"Wrong GLB digest for {record}")
        if not cached.exists():
            cached.write_bytes(source)
        package, credit = convert(source, scale, target)
        notices.extend(
            [
                "",
                f"{slot}. {credit['title']}",
                credit["author"],
                credit["source"],
                f"https://doi.org/10.5281/zenodo.{record}",
            ]
        )
        (args.out / f"photogram{slot}.bin").write_bytes(package)
    (args.out / "photogram-credits.txt").write_text(
        "\n".join(notices) + "\n", encoding="utf-8"
    )


if __name__ == "__main__":
    main()
