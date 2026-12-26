"""Inspect guest callback address provenance, not guest behavior or executable code.

Supports raw image files or a named member in a user-provided ZIP.
For SH-2 images, list aligned big-endian pointer literals and count candidate
PC-relative long loads that reference those literals. This is a static scan:
data may resemble instructions; it does not prove reachability or ABI.
"""
import argparse
from pathlib import Path
import struct
import zipfile


def scan(image, base, address):
    if not 0 <= base <= 0xffffffff or not 0 <= address <= 0xffffffff:
        raise ValueError("base and address must be 32-bit unsigned values")
    if base + len(image) > 0x100000000:
        raise ValueError("image extends past address space")
    pointer = struct.pack(">I", address)
    literals = {base + i for i in range((-base) % 4, len(image)-3, 4)
                if image[i:i+4] == pointer}
    loads = []
    for i in range((-base) % 2, len(image)-1, 2):
        word = struct.unpack_from(">H", image, i)[0]
        if word & 0xf000 != 0xd000:
            continue
        location = base + i
        target = ((location + 4) & ~3) + (word & 0xff)*4
        if target in literals:
            loads.append(location)
    return {
        "in_image": base <= address and address + 2 <= base + len(image),
        "aligned": address % 2 == 0,
        "literal_count": len(literals),
        "load_candidates": len(loads),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--member", help="Exact ZIP member name; omit for raw image")
    parser.add_argument("--base", type=lambda t: int(t, 0), required=True)
    parser.add_argument("addresses", type=lambda t: int(t, 0), nargs="+")
    args = parser.parse_args()
    if args.member:
        with zipfile.ZipFile(args.image) as archive:
            image = archive.read(args.member)
    else:
        image = args.image.read_bytes()
    print(f"image size={len(image)} base={args.base:08X}")
    for address in args.addresses:
        result = scan(image, args.base, address)
        print(f"{address:08X} " + " ".join(f"{k}={v}" for k,v in result.items()))
    print("Candidate references only; no callable host binding inferred.")


if __name__ == "__main__":
    main()
