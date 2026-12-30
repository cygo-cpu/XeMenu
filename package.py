"""Package a build into two mutually exclusive ZIPs and a checksum manifest."""
import argparse
import hashlib
from pathlib import Path
import re
import zipfile

ROOT = Path(__file__).resolve().parent
VERSION = re.search(r'#define XEMENU_VERSION "([0-9A-Za-z.-]+)"',
                    (ROOT / 'src/version.hpp').read_text(encoding="utf-8"))[1]
NAME = "XeMenu-" + VERSION


def checksum(data):
    return hashlib.sha256(data).hexdigest()


def archive(dest, entries):
    with zipfile.ZipFile(dest, 'x', compression=zipfile.ZIP_DEFLATED) as z:
        for key, data in entries.items():
            item = zipfile.ZipInfo(key, (2024, 1, 1, 0, 0, 0))
            item.external_attr = 0o100644 << 16
            z.writestr(item, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(dest) as z:
        assert z.testzip() is None and z.namelist() == list(entries)
        for key, data in entries.items():
            assert z.read(key) == data


def package(src, dest):
    variant = 'XeMenu'
    release = NAME
    # Only explicitly named files are included. Do not pack a development tree.
    if any(src.rglob('*.exe')) or any(src.rglob('*.a')):
        raise SystemExit('Use the two production outputs from build.py.')
    dest.mkdir(parents=True, exist_ok=True)
    checks = []
    for folder, dll in [('Standalone', 'd3d12.dll'), ('me3', variant + '.dll')]:
        contents = (src / folder / dll).read_bytes()
        if b'MZ' != contents[:2] or 'xe-check.exe'.encode('utf-16le') in contents:
            raise SystemExit('Invalid production input.')
        if b'XeMenu v' + VERSION.encode('ascii') + b' ' + folder.lower().encode('ascii') + b' begin' not in contents:
            raise SystemExit('Wrong edition for packaging.')
        if ('XeMenu v' + VERSION).encode('ascii') not in contents:
            raise SystemExit('Unexpected version.')
        doc = (ROOT / 'docs' / (folder + '.txt')).read_text(encoding='utf-8')
        entries = {dll: contents, 'README.txt': doc.replace('\n', '\r\n').encode('utf-8-sig')}
        if folder == 'me3':
            for p in [variant + '.me3', variant + '-Test.me3']:
                entries[p] = (src / folder / p).read_bytes()
                assert entries[p] == (ROOT / 'profiles' / p).read_bytes()
        entries['SHA256.txt'] = (checksum(contents) + '  ' + dll + '\n').encode()
        path = dest / (release + '-' + folder + '-x64.zip')
        archive(path, entries)
        checks.append(checksum(path.read_bytes()) + '  ' + path.name)
        print(path.name, checksum(contents), dll)
    with (dest / 'SHA256SUMS.txt').open('x', encoding='ascii', newline='\n') as f:
        f.write('\n'.join(checks) + '\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--input', default='build')
    parser.add_argument('--output', default='dist')
    args = parser.parse_args()
    package(Path(args.input).resolve(), Path(args.output).resolve())
