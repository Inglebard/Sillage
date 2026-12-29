#!/usr/bin/env python3
"""Create the distributable files in dist/.

  dist/sillage.zip                PortMaster package, same layout as PortMaster's own build tool
  dist/sillage-muos-sdcard.zip    same files, laid out for the root of a muOS SD card
  dist/ports/sillage/             folder to copy into a PortMaster-New fork to submit the port
"""
import json
import os
import re
import shutil
import struct
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DIST = ROOT / "dist"
ARCHS = {"aarch64": 183, "armhf": 40, "x86_64": 62}  # ELF machine numbers
# Anything else must come from the firmware or be bundled with its licence.
ALLOWED = re.compile(r"^(libSDL2-2\.0\.so\.0|lib(c|m|dl|rt|pthread)\.so\.\d|ld-linux.*)$")
EXECUTABLE = (".sh", ".aarch64", ".armhf", ".x86_64")


def check_binary(path: Path, machine: int) -> tuple:
    """Check architecture and dependencies, and return the glibc version the binary needs."""
    data = path.read_bytes()
    if data[:4] != b"\x7fELF" or struct.unpack_from("<H", data, 18)[0] != machine:
        sys.exit(f"{path.name}: wrong architecture")
    text = subprocess.run(["readelf", "-dW", path], capture_output=True, text=True, check=True).stdout
    for lib in re.findall(r"\(NEEDED\).*\[(.+?)\]", text):
        if not ALLOWED.match(lib):
            sys.exit(f"{path.name}: unexpected library {lib}")
    text = subprocess.run(["readelf", "-rW", path], capture_output=True, text=True, check=True).stdout
    if "_COPY" in text:
        sys.exit(f"{path.name}: copy relocations found, build with -fPIE (see tools/cross.sh)")
    text = subprocess.run(["readelf", "-VW", path], capture_output=True, text=True, check=True).stdout
    glibc = max(tuple(map(int, v.split("."))) for v in re.findall(r"GLIBC_(\d+(?:\.\d+)+)", text))
    print(f"{path.name}: {len(data) // 1024} KB, glibc {'.'.join(map(str, glibc))}")
    return glibc


def write_zip(path: Path, files: dict) -> None:
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name in sorted(files, key=str.lower):
            info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))  # fixed date: reproducible zip
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = (0o100755 if name.endswith(EXECUTABLE) else 0o100644) << 16
            z.writestr(info, files[name].read_bytes())
    print(f"{path.relative_to(ROOT)}: {path.stat().st_size // 1024} KB, {len(files)} files")


shutil.rmtree(DIST, ignore_errors=True)
port = DIST / "ports" / "sillage"
shutil.copytree(ROOT / "port" / "sillage", port)
game = port / "sillage"

(game / "licenses").mkdir(exist_ok=True)

glibc = max(check_binary(ROOT / "build" / a / f"sillage.{a}", m) for a, m in ARCHS.items())
for arch in ARCHS:
    shutil.copy(ROOT / "build" / arch / f"sillage.{arch}", game)
for lang in sorted((ROOT / "lang").glob("lang-*.txt")):
    shutil.copy(lang, game)

# Licences: the game's own, and the C++ library that Zig links into the binaries.
import ziglang  # noqa: E402  (only needed once the binaries exist)

shutil.copy(ROOT / "LICENSE", game / "licenses" / "LICENSE.sillage.txt")
shutil.copy(Path(ziglang.__file__).parent / "lib" / "libcxx" / "LICENSE.TXT", game / "licenses" / "LICENSE.libcxx.txt")

# port.json: real glibc requirement, and the GitHub account as porter when built by GitHub Actions.
info = json.loads((port / "port.json").read_text())
info["attr"]["min_glibc"] = ".".join(map(str, glibc))
info["attr"]["porter"] = [os.environ.get("GITHUB_REPOSITORY_OWNER") or info["attr"]["porter"][0]]
(port / "port.json").write_text(json.dumps(info, indent=2) + "\n")

for image in port.glob("*.png"):
    width, height = struct.unpack(">II", image.read_bytes()[16:24])
    if (width, height) != (640, 480) or image.stat().st_size > 100 * 1024:
        sys.exit(f"{image.name}: PortMaster wants 640x480 and at most 100 KB")

# PortMaster moves the metadata into the port directory when it builds the final zip.
files = {}
for path in port.rglob("*"):
    if path.is_file():
        name = path.relative_to(port).as_posix()
        if "/" not in name and not name.endswith(".sh"):
            name = "sillage/" + ("sillage.md" if name == "README.md" else name)
        files[name] = path
write_zip(DIST / "sillage.zip", files)
write_zip(DIST / "sillage-muos-sdcard.zip",
          {("ROMS/Ports/" if n.endswith(".sh") else "ports/") + n: p for n, p in files.items()})
