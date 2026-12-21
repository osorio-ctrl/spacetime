"""Bake licensed surveys into miniature cardstock meshes. See docs/maquetas37.md."""
from pathlib import Path
import hashlib, struct, urllib.request, sys
import numpy as np
import meshoptimizer
from drone_mesh import parse, BASE, ROOT

ASSETS = ROOT / "app/src/main/assets"
MODELS = [
    (10222143, "000-090/5caf133c82724861a61485ae1f462af8.glb", "e95dea3b95623b07094658e84bd2b4448468b04e4680a6f82fa5ea6fff5eef07"),
    (10296798, "000-057/ce83bd89af0b446ea06cd66969bd4391.glb", "f4a9afb9e52c99d1fe1d9c7d3af58f3a78a841d6ead23f218c0bcc6d9ab9e3dc"),
    (10309193, "000-106/11900d9f44b347fda56869b4b13eb240.glb", "23c74c8ed9861f5bd8a0bddf41bd1d9ecd35efee271cf6a585d8a3cb8c131d3f"),
    (10229358, "000-013/cdc3a38ece8e4cb986f609dfa734c08f.glb", "a8f018a09ade020264183900a4c8955246af0cba8328d3d3713c4df0a59ae181"),
    (10330662, "000-038/47b3fd592b1a4d0aa4e248dfcc361db8.glb", "14d8ff8f3000bf89c57ec22907376039b20ba51578d6771d543b32b7b5671d86"),
    (10300250, "000-044/dccd60b56cc8411a8ab612771d11933c.glb", "45803acaac1dae8353b0e926465ef5991fc81b6cb55cff38d4590f6847682738"),
    (10367189, "000-025/37a971286d4949dba7c93983d1818aca.glb", "f71f623964a6901398bb9ae67e2a02e71332c586e0e96d434e60369de41d6094"),
    (10293102, "000-105/8a2406ce987448cbb8ac837c9859f5cd.glb", "642359c112460c1a48f50cd68220d47f6f11b26f3d53006746e16e773032c103"),
    (10305066, "000-026/69dfad2593604fb68b16eb83a0c41648.glb", "77559b34505f22ead3c8550a944bd49655cdcc5e5730a559bb8dc796a4f2edad"),
]


def bake(data):
    v, faces, texture, info = parse(data, ignore_lines=True)
    assert info["license"].startswith("CC-BY-4.0 ") and np.isfinite(v).all()
    # Weld the original texture seams. Only the painted colour survives,
    # so decimation can cross UV chart boundaries without tearing the sheet.
    xyz, pick, reverse = np.unique(v[:, :3], axis=0, return_index=True, return_inverse=True)
    indices = reverse.ravel()[faces.ravel()].astype("<u4")
    out = np.empty_like(indices)
    size = meshoptimizer.simplify(out, indices, np.ascontiguousarray(xyz),
                                  target_index_count=42000, target_error=.04)
    used, idx = np.unique(out[:size], return_inverse=True)
    xyz = xyz[used]
    span = np.ptp(xyz, axis=0)
    assert len(xyz) < 65536 and span.min()>0 and size % 3 == 0
    points = np.rint(65535*(xyz-xyz.min(axis=0))/span).astype("<u2")
    texel = np.floor(v[pick[used], 3:]*texture.size).astype(int) % texture.size
    rgb = np.asarray(texture.convert("RGB"))[texel[:, 1], texel[:, 0]]
    header = struct.pack("<4sII3f", b"PCF1", len(used), size, *span)
    print(info["title"], len(faces), size//3, span,flush=True)
    return header+points.tobytes()+rgb.tobytes()+idx.astype("<u2").tobytes(), info


def main(cache):
    cache.mkdir(exist_ok=True, parents=True)
    credits = ["Maquetas de papel · Originales de Sketchfab vía Objaverse 1.0",
               "CC BY 4.0 · https://creativecommons.org/licenses/by/4.0/",
               "Adaptación de SPACETIME. Simplificación, soldadura, color por vértice y sombreado de papel."]
    for record, path, sha in MODELS:
        source = cache / f"{record}.glb"
        if not source.exists():
            with urllib.request.urlopen(BASE+path, timeout=120) as result:
                source.write_bytes(result.read())
        data = source.read_bytes()
        if hashlib.sha256(data).hexdigest()!=sha:
            raise ValueError(source)
        mesh, info = bake(data)
        name = f"paper{record}.bin"
        (ASSETS/name).write_bytes(mesh)
        credits.extend(["", name, info["title"], info["author"], info["source"],
                        f"https://doi.org/10.5281/zenodo.{record}"])
    (ASSETS/"paper-credits.txt").write_text("\n".join(credits)+"\n",encoding="utf-8")


if __name__=="__main__":
    main(Path(sys.argv[1] if len(sys.argv)>1 else "build/surveys"))
