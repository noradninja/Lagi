"""Inspect guest callback address provenance, not guest behavior or executable code.

Supports raw image files or a named member in a user-provided ZIP.
For SH-2 images, list aligned big-endian pointer literals and count candidate
PC-relative long loads that reference those literals. This is a static scan:
data may resemble instructions; it does not prove reachability or ABI.
Optional cross-image comparisons report aligned opaque entry-prefix matches.
They are a candidate search, not a disassembler, relocator, or proof of a
function boundary, equal behavior, data ownership, or native callability.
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


def exact_prefix_matches(source, source_base, address, comparison,
                         comparison_base, widths=(8, 16, 32, 64), *,
                         exclude_source_entry=False):
    """Compare exact opaque bytes at an aligned source address.

    Return candidate aligned addresses per width. A truncated source window is
    an error, not a zero-match result. A match may be a common prefix or data;
    a nonmatch does not rule out relocated or differently compiled code.
    exclude_source_entry is only for a caller comparing the same image.
    """
    for blob, base in ((source, source_base), (comparison, comparison_base)):
        if not 0 <= base <= 0xffffffff or base + len(blob) > 0x100000000:
            raise ValueError("invalid image address range")
    if address % 2 or not source_base <= address < source_base + len(source):
        raise ValueError("source entry must be aligned and inside image")
    widths = tuple(widths)
    if not widths or any(not isinstance(n, int) or n <= 0 or n % 2 for n in widths):
        raise ValueError("window widths must be positive even integers")
    offset = address - source_base
    if offset + max(widths) > len(source):
        raise ValueError("source entry window is truncated")
    if exclude_source_entry and (source_base != comparison_base or source != comparison):
        raise ValueError("self exclusion requires the same image bytes and base")
    results = {}
    for n in widths:
        prefix = source[offset:offset+n]
        hits = []
        index = comparison.find(prefix)
        while index >= 0:
            candidate = comparison_base + index
            if candidate % 2 == 0 and not (exclude_source_entry and candidate == address):
                hits.append(candidate)
            index = comparison.find(prefix, index+1)
        results[n] = tuple(hits)
    return results


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--member", help="Exact ZIP member name; omit for raw image")
    parser.add_argument("--base", type=lambda t: int(t, 0), required=True)
    parser.add_argument("addresses", type=lambda t: int(t, 0), nargs="+")
    parser.add_argument("--compare-image", type=Path, action="append", default=[],
                        help="Optional raw comparison image (repeatable)")
    parser.add_argument("--compare-base", type=lambda t: int(t, 0),
                        help="Comparison base, defaults to --base")
    parser.add_argument("--compare-self", action="store_true",
                        help="Search source image excluding the entry itself")
    args = parser.parse_args()
    if args.member:
        with zipfile.ZipFile(args.image) as archive:
            image = archive.read(args.member)
    else:
        image = args.image.read_bytes()
    print(f"image size={len(image)} base={args.base:08X}")
    comparison_base = args.base if args.compare_base is None else args.compare_base
    comparisons = [(p.name, p.read_bytes(), comparison_base, False)
                   for p in args.compare_image]
    if args.compare_self:
        comparisons.append(("self", image, args.base, True))
    for address in args.addresses:
        result = scan(image, args.base, address)
        print(f"{address:08X} " + " ".join(f"{k}={v}" for k,v in result.items()))
        for name, blob, base, is_self in comparisons:
            matches = exact_prefix_matches(image, args.base, address, blob, base,
                                           exclude_source_entry=is_self)
            counts = " ".join(f"w{n}={len(hits)}" for n, hits in matches.items())
            print(f"  compare={name} {counts}")
    print("Candidate references only; no callable host binding inferred.")


if __name__ == "__main__":
    main()
