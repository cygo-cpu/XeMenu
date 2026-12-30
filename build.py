"""Build both Windows x64 loaders with llvm-mingw. No downloads or game launches."""
import argparse
from pathlib import Path
import hashlib
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
SOURCES = ["src/XeMenu.cpp", "src/LocalLight.cpp", "src/log.cpp", "src/slots.cpp"]
BASE = ["-std=c++20", "-O2", "-Wall", "-Wextra", "-Werror", "-fno-strict-aliasing",
        "-static", "-Wl,--no-insert-timestamp", "-Isrc"]


def run(compiler, *args):
    subprocess.run([compiler, *map(str, args)], cwd=ROOT, check=True)


def build(compiler, output, test=False):
    variant = "XeMenu"
    native = variant + ".dll"
    flags = BASE
    if output.exists() and any(output.iterdir()):
        raise SystemExit("Choose a new or empty output directory.")
    output.mkdir(parents=True, exist_ok=True)
    run(compiler, "-std=c++20", "-Isrc", "-fsyntax-only",
        "-fconstexpr-steps=15000000", "tests/lighting_checks.cpp")
    print("PASS 34 compile-time cases including the five observed lighting rows.", flush=True)
    for folder, dll, macro, extras in [
        ("Standalone", "d3d12.dll", "-DXEMENU_STANDALONE", ["src/d3d12.def"]),
        ("me3", native, "-DXEMENU_ME3", ["-ld3d12"]),
    ]:
        dest = output / folder
        dest.mkdir()
        lib = dest / "libXeMenu.a"
        options = ["-DXEMENU_TESTING", "-Wl,--out-implib," + str(lib)] if test else []
        run(compiler, *flags, macro, *options, "-shared", *SOURCES, "-o", dest / dll,
            *extras, "-ldxgi", "-ldxguid")
        print(dll, hashlib.sha256((dest / dll).read_bytes()).hexdigest(), flush=True)
        if test:
            run(compiler, *flags, "tests/" + folder.lower() + ".cpp", lib,
                "-o", dest / "xe-check.exe", *([] if folder == "Standalone" else ["-ld3d12"]),
                "-ldxgi", "-ldxguid")
    if test:
        both = output / "both"
        both.mkdir()
        for folder, dll in [("Standalone", "d3d12.dll"), ("me3", native)]:
            shutil.copyfile(output / folder / dll, both / dll)
        run(compiler, *flags, "tests/both.cpp", output / "Standalone/libXeMenu.a",
            output / "me3/libXeMenu.a", "-o", both / "xe-check.exe",
            "-ldxgi", "-ldxguid")
        run(compiler, *flags, "tests/host.cpp", "-municode", "-o", output / "host-test.exe")
        run(compiler, *flags, "tests/roundtrip.cpp", "-o", output / "roundtrip.exe")
        run(compiler, *flags, "-DXEMENU_ME3", "tests/performance.cpp", "src/slots.cpp",
            "-o", output / "perf.exe", "-ld3d12", "-ldxgi", "-ldxguid")
        fixture = output / "fixture"
        fixture.mkdir()
        lib = fixture / "libfixture.a"
        run(compiler, *flags, "-shared", "tests/decoder_stub.cpp", "-Wl,--out-implib," + str(lib),
            "-o", fixture / "oo2core_9_win64.dll")
        run(compiler, *flags, "-DXEMENU_ME3", "tests/compat.cpp", "src/slots.cpp", lib,
            "-o", fixture / "compat.exe", "-ld3d12", "-ldxgi", "-ldxguid")
        print("Test-only builds. Tests are not launched automatically.")
    else:
        for suffix in [".me3", "-Test.me3"]:
            p = ROOT / "profiles" / (variant + suffix)
            shutil.copyfile(p, output / "me3" / p.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", default="clang++")
    parser.add_argument("--output", default="build")
    parser.add_argument("--test-build", action="store_true")
    args = parser.parse_args()
    path = shutil.which(args.compiler)
    if not path:
        sys.exit("llvm-mingw clang++ was not found.")
    build(path, Path(args.output).resolve(), args.test_build)
