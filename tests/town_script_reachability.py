"""Conservative static town bytecode audit; never executes scripts or sets flags.
Usage: python town_script_reachability.py PDS_Disc_1_contents.zip
"""
import collections
import struct
import sys
import zipfile

BASE = 0x06054000


def trace(data, entry, setup, script_count):
    def read(address, fmt):
        size = struct.calcsize(fmt)
        if not BASE <= address <= BASE + len(data) - size:
            raise ValueError(f"out-of-overlay read {address:08X}")
        return struct.unpack_from(fmt, data, address - BASE)[0]

    byte = lambda a: read(a, '>B')
    word = lambda a: read(a, '>I')
    align2 = lambda a: (a + 1) & ~1
    align4 = lambda a: (a + 3) & ~3
    script_table = word(setup + 8)
    # Select the original initial dispatch target; other script slots may
    # still reach shared subroutines or additional setup paths. Follow both
    # conditional arms, every switch arm, and call continuations, but not
    # arbitrary data pointers or dynamic NPC scripts outside these roots.
    roots = [entry] + [word(script_table + 4*i) for i in range(1, script_count)]
    queue = collections.deque(a for a in roots if a)
    seen = set()
    rejected = set()
    calls = collections.defaultdict(list)
    while queue:
        p = queue.popleft()
        if not BASE <= p < BASE + len(data):
            rejected.add(p)
            continue
        if p in seen:
            continue
        seen.add(p)
        op = byte(p)
        a = p + 1
        if op == 1:
            continue
        if op in (3, 5, 6):
            queue.append(word(align4(a)))
            if op == 3:
                continue
            a = align4(a) + 4
        elif op in (7, 31):
            argc = byte(a)
            if argc > 4:
                raise ValueError(f"unsupported native arity {argc} at {p:08X}")
            s = align4(a + 1)
            calls[word(s), argc].append((p, [word(s+4+4*i) for i in range(argc)]))
            a = s + 4 + 4*argc
        elif op in (21, 22):
            count = byte(a)
            s = align4(a + 1)
            queue.extend(word(s + i*4) for i in range(count))
            a = s + count*4
        elif op in (2, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 41, 46):
            a = align2(a) + 2
        elif op == 18:
            a = align2(a+1) + 2
        elif op == 20:
            a = align2(a+1) + 4
        elif op in (24, 25, 26, 29, 32, 38):
            pass
        elif op == 27:
            a = align4(a) + 4
        elif op in (33, 34):
            a += 1
        elif op == 36:
            a = align4(align2(a)+2) + 4
        elif op == 39:
            a = align4(a+1) + 4*byte(a)
        elif op == 43:
            a = align2(a+1) + 2
        elif op == 48:
            a = align2(a) + 6
        else:
            raise ValueError(f"unsupported opcode {op:02X} at {p:08X}")
        queue.append(a)
    records = {args[0] for _, args in calls[0x06014DF2, 1]}
    factories = collections.Counter(word(a+4) for a in records)
    return seen, calls, records, factories, rejected


def main(path):
    with zipfile.ZipFile(path) as disc:
        for name, dispatcher, selected, setup, count, expected in (
            ('TWN_CAMP.PRG', 0x06057FA1, 2, 0x06074080, 15, (1210,43,85)),
            ('TWN_CARA.PRG', 0x060542F8, 0, 0x06077E44, 28, (1606,41,68)),
        ):
            data = disc.read(name)
            assert data[dispatcher-BASE] == 21
            offset = ((dispatcher+2+3)&~3) + 4*selected - BASE
            entry = struct.unpack_from('>I', data, offset)[0]
            seen, calls, records, factories, rejected = trace(data, entry, setup, count)
            # Over-approximation visits impossible switch defaults in Camp.
            # Keep these unresolved edges visible; do not claim full coverage.
            assert rejected == ({0x03090009, 0x11090008} if selected == 2 else set())
            print("  unresolved edges:", ", ".join(f"{a:08X}" for a in sorted(rejected)) or "none")
            assert (len(seen), len(calls), len(records)) == expected
            print(f'{name}: {len(seen)} instructions, {len(calls)} call signatures, {len(records)} unique NPC records')
            for (ea, argc), sites in sorted(calls.items()):
                print(f'  {ea:08X}/{argc}: {len(sites)} sites')
            print('  factories:', ', '.join(f'{ea:08X}={n}' for ea,n in sorted(factories.items())))
        # Direct native reuse: compare instruction bodies, not just names.
        def span(name, ea, size):
            return disc.read(name)[ea-BASE:ea-BASE+size]
        camera = span('TWN_CAMP.PRG', 0x0606C95C, 6)
        assert camera == span('TWN_CARA.PRG', 0x06070A14, 6)
        for name, ea, target in (('TWN_CAMP.PRG',0x0606C95C,0x0606AECC),('TWN_CARA.PRG',0x06070A14,0x0606EF84)):
            literal = ((ea+4)&~3) + 0x15*4
            assert struct.unpack('>I', span(name,literal,4))[0] == target
        assert span('TWN_CAMP.PRG',0x0606AECC,0x6A) == span('TWN_CARA.PRG',0x0606EF84,0x6A)
        daynight = span('TWN_CARA.PRG',0x06075B96,0x42)
        for name, ea in (('TWN_CAMP.PRG',0x06071ADE),('TWN_EXCA.PRG',0x0605D43E),('TWN_RUIN.PRG',0x0605C4FA)):
            assert daynight == span(name,ea,0x42)
        print('PASS shared camera dispatch and day/night native instruction bodies')


if __name__ == '__main__':
    main(sys.argv[1])
