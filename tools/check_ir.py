"""Verify files in the actual X9 Android v2 recovery ramdisk."""
import gzip
import struct
import sys
from pathlib import Path
import xml.etree.ElementTree as ET

DEVICE = Path(__file__).resolve().parents[1]


def check(ok, message):
    if not ok:
        raise ValueError(message)


def align(size, page):
    return (size + page - 1) // page * page


def unpack(image):
    check(image[:8] == b'ANDROID!' and len(image) <= 33554432, 'Unexpected image')
    kernel, _, length, _, _, _, _, page, version = struct.unpack_from('<9I', image, 8)
    check((page, version) == (2048, 2), 'Unexpected boot header')
    start = page + align(kernel, page)
    raw = gzip.decompress(image[start:start+length])
    entries = {}
    pos = 0
    while True:
        header = raw[pos:pos+110]
        check(header[:6] == b'070701', 'Expected newc')
        mode = int(header[14:22], 16)
        size = int(header[54:62], 16)
        n = int(header[94:102], 16)
        pos += 110
        name = raw[pos:pos+n-1].decode().removeprefix('./')
        if name == 'TRAILER!!!':
            return entries
        pos = align(pos+n, 4)
        check(pos+size <= len(raw), 'Truncated ' + name)
        entries[name] = (mode, raw[pos:pos+size])
        pos = align(pos+size, 4)


def verify(entries):
    mode, elf = entries['system/bin/x9-nav']
    check(mode & 0o111 and elf.startswith(b'\x7fELF\x01') and
          elf[18:20] == b'\x28\x00', 'Expected executable ARM32 x9-nav')
    offset = struct.unpack_from('<I', elf, 28)[0]
    stride, count = struct.unpack_from('<HH', elf, 42)
    check(count > 0 and all(struct.unpack_from('<I', elf, offset+i*stride)[0] != 3
                            for i in range(count)), 'Expected static x9-nav')
    root = DEVICE / 'recovery/root'
    for path in root.rglob('*'):
        if path.is_file():
            key = path.relative_to(root).as_posix()
            check(entries[key][1] == path.read_bytes(), 'Missing or stale ' + key)
    check(entries['system/etc/recovery.fstab'][1] == (DEVICE/'recovery.fstab').read_bytes(),
          'Unexpected Android fstab')
    init = entries['system/etc/init/hw/init.rc'][1]
    check(b'import /init.recovery.${ro.hardware}.rc' in init or
          b'import /init.recovery.sun50iw9p1.rc' in init, 'No hardware init import')
    for name in ['ui', 'landscape']:
        ET.fromstring(entries['twres/'+name+'.xml'][1])
    print('Verified static ARM32 x9-nav, hardware init, both fstabs, theme and map.')


if __name__ == '__main__':
    verify(unpack(Path(sys.argv[1]).read_bytes()))
