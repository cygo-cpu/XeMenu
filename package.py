"""Create one versioned archive with separate standalone and me3 folders."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import zipfile

ROOT = Path(__file__).resolve().parent
VERSION = re.search(r'#define XEMENU_VERSION "([0-9A-Za-z.-]+)"',
                    (ROOT / 'src/version.hpp').read_text(encoding="utf-8"))[1]
NAME = "XeMenu-" + VERSION


def checksum(data):
    return hashlib.sha256(data).hexdigest()


def readme(filename):
    text = (ROOT / "docs" / filename).read_text(encoding="utf-8")
    return text.replace("\n", "\r\n").encode("utf-8-sig")


def read_dll(src, folder, name):
    blob = (src / folder / name).read_bytes()
    if len(blob) < 64 or blob[:2] != b"MZ":
        raise SystemExit("Invalid executable image for " + name)
    offset = struct.unpack_from("<I", blob, 60)[0]
    if blob[offset:offset + 6] != b"PE\0\0\x64\x86":
        raise SystemExit("Expected Windows x64 DLL for " + name)
    label = f"XeMenu v{VERSION} {folder.lower()} begin".encode("ascii")
    if label not in blob or "xe-check.exe".encode("utf-16le") in blob:
        raise SystemExit("Unexpected build, version or loader for " + name)
    return blob


def package(src, dest):
    if any(src.rglob("*.exe")) or any(src.rglob("*.a")):
        raise SystemExit("Use the production output from build.py.")
    entries = {
        "README.txt": readme("QuickStart.txt"),
        "Standalone/d3d12.dll": read_dll(src, "Standalone", "d3d12.dll"),
        "Standalone/README.txt": readme("Standalone.txt"),
        "me3/XeMenu.dll": read_dll(src, "me3", "XeMenu.dll"),
        "me3/README.txt": readme("me3.txt"),
    }
    for p in ("XeMenu.me3", "XeMenu-Test.me3"):
        data = (src / "me3" / p).read_bytes()
        if data != (ROOT / "profiles" / p).read_bytes():
            raise SystemExit("Unexpected profile " + p)
        entries["me3/" + p] = data

    entries["SHA256SUMS.txt"] = "".join(
        f"{checksum(data)}  {path}\n" for path, data in entries.items()
    ).encode("ascii")

    dest.mkdir(parents=True, exist_ok=True)
    archive = dest / (NAME + "-x64.zip")
    with zipfile.ZipFile(archive, "x") as z:
        for path, data in entries.items():
            item = zipfile.ZipInfo(path, (2024, 1, 1, 0, 0, 0))
            item.create_system = 3
            item.external_attr = 0o100644 << 16
            z.writestr(item, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(archive) as z:
        if (z.testzip() is not None or z.namelist() != list(entries)
                or any(z.read(path) != data for path, data in entries.items())):
            raise SystemExit("Package verification failed.")
    print(checksum(archive.read_bytes()), archive.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", default="build")
    parser.add_argument("--output", default="dist")
    args = parser.parse_args()
    package(Path(args.input).resolve(), Path(args.output).resolve())
