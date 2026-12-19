#!/usr/bin/env python3
"""Package libOffhandSwap.so for LeviLauncher (Android).

usage: package.py <libOffhandSwap.so> [out_dir]

Writes into out_dir (default: dist/):
  OffhandSwap-<v>-android-arm64.lip.zip  lip package: lip.toml at the root (install with the launcher's
                                          package installer; this is what fixes "the archive has no lip.toml")
  OffhandSwap-<v>-arm64-v8a.levipack     plain mod archive, for the launcher's "import mod" button
"""
import io
import json
import pathlib
import sys
import zipfile

NAME = "OffhandSwap"
AUTHOR = "OffhandSwap"
PACKAGE_ID = "github.com/local/OffhandSwap"
MC_VERSIONS = ["1.26.*", "26.*"]

root = pathlib.Path(__file__).resolve().parent
version = (root / "VERSION").read_text().strip()
so_path = pathlib.Path(sys.argv[1])
out_dir = pathlib.Path(sys.argv[2]) if len(sys.argv) > 2 else root / "dist"
out_dir.mkdir(parents=True, exist_ok=True)
so_bytes = so_path.read_bytes()

manifest = json.dumps(
    {
        "type": "preload-native",
        "name": NAME,
        "author": AUTHOR,
        "version": version,
        "entry": f"lib{NAME}.so",
        "minecraft_versions": MC_VERSIONS,
    },
    indent=2,
)

lip_toml = f'''format = 4
id = "{PACKAGE_ID}"
version = "{version}"

[info]
name = "{NAME}"
description = "Floating swap-hands button for Minecraft Bedrock on LeviLauncher (Android)."
tags = ["utility"]

[[variants.""]]
side = "client"
platform = "android-arm64"

[[variants."".assets]]
type = "mcmod"
src = "{NAME}.mcmod"
'''


def add(z, name, data):
    info = zipfile.ZipInfo(name, date_time=(2026, 1, 1, 0, 0, 0))
    info.compress_type = zipfile.ZIP_DEFLATED
    info.external_attr = 0o644 << 16
    z.writestr(info, data)


# 1) inner mod archive: manifest.json + .so at the archive root
inner = io.BytesIO()
with zipfile.ZipFile(inner, "w") as z:
    add(z, "manifest.json", manifest)
    add(z, f"lib{NAME}.so", so_bytes)

# 2) lip package: lip.toml at the root + the embedded mod archive
lip_zip = out_dir / f"{NAME}-{version}-android-arm64.lip.zip"
with zipfile.ZipFile(lip_zip, "w") as z:
    add(z, "lip.toml", lip_toml)
    add(z, f"{NAME}.mcmod", inner.getvalue())

# 3) .levipack (same layout ModMenuBE ships): one top-level folder
levipack = out_dir / f"{NAME}-{version}-arm64-v8a.levipack"
with zipfile.ZipFile(levipack, "w") as z:
    add(z, f"{NAME}/manifest.json", manifest)
    add(z, f"{NAME}/lib{NAME}.so", so_bytes)

print("wrote", lip_zip)
print("wrote", levipack)
