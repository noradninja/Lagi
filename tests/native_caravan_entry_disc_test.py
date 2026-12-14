"""Verify Caravan's original status57 entry and WORLD return routing."""
import struct
import sys
import zipfile

with zipfile.ZipFile(sys.argv[1]) as disc:
    common = disc.read('COMMON.DAT')
    main = disc.read('1ST_READ.PRG')
    cara = disc.read('TWN_CARA.PRG')
    names = set(disc.namelist())


def common_bytes(address, size):
    return common[address - 0x200000:address - 0x200000 + size]


def main_bytes(address, size):
    return main[address - 0x06006000:address - 0x06006000 + size]


assert common_bytes(0x212EAC + 0x57 * 2, 2) == bytes.fromhex('0209')
assert common_bytes(0x2166E4 + 9 * 2, 2) == bytes.fromhex('0100')
name = struct.unpack('>I', common_bytes(0x2165D8 + 16, 4))[0]
assert common_bytes(name, 13) == b'TWN_CARA.PRG\0'
# BRAF at 06027AA4: target = PC+4 + signed jump table offset.
assert main_bytes(0x06027AA4, 2) == bytes.fromhex('0023')
for status in (0x55, 0x56, 0x57, 0x58, 0x5A):
    offset = struct.unpack('>h', main_bytes(0x06027AAC + 2 * (status - 1), 2))[0]
    assert 0x06027AA8 + offset == 0x060283F0
assert main_bytes(0x060283F0, 8) == bytes.fromhex('e44fd345430b0009')
# A native status57 build should never substitute another town's resources.
assert len(cara) == 212848
required = {'TWN_CARA.PRG', 'CARAVMP.MCB', 'CARAVMP.CGB', 'CARAVAN.EXB', 'EVTCARA.FNT',
            'CARABGM.SEQ', 'CARABGM.BIN', 'CARA_SE.SEQ', 'CARA_SE.BIN', 'EVT024N.SCB', 'EVT024N.PNB'}
required.update(f'CARASCR{i}.{ext}' for i in range(6) for ext in ('SCB', 'PNB'))
assert required <= names, sorted(required - names)
print('PASS native Caravan status57/setup0, WORLD exit handler and authored assets')
