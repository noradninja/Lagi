"""Model individual IEEE binary16/binary32 operations; not an SGX compiler test."""
import math
import struct


def f16(x):
    return struct.unpack('<e', struct.pack('<e', x))[0]


def f32(x):
    return struct.unpack('<f', struct.pack('<f', x))[0]


def recover(n, scale, q):
    return math.floor(q(q(q(n / 255) * scale) + 0.5))


def output_byte(n, q):
    return math.floor(f32(f32(q(n / 31) * 255) + 0.5))


def row(y, q):
    return min(223, math.floor(q(q((y + 0.5) / 544) * 224)))


def ratio_half(a, b, r):
    return math.floor(f16(f16(f16(a * (31 - r)) + f16(b * (r + 1))) / 32))


byte_bad = [n for n in range(256) if recover(n, 255, f16) != n]
color_bad = [(n, recover(n, 31, f32), recover(n, 31, f16))
             for n in range(256) if recover(n, 31, f16) != recover(n, 31, f32)]
output_bad = [(n, output_byte(n, f32), output_byte(n, f16))
              for n in range(32) if output_byte(n, f16) != output_byte(n, f32)]
row_bad = [y for y in range(544) if row(y, f16) != row(y, f32)]
ratio_bad = [(a, b, r) for a in range(32) for b in range(32) for r in range(32)
             if ratio_half(a, b, r) != (a * (31 - r) + b * (r + 1)) // 32]

assert byte_bad == []
assert ratio_bad == []
assert color_bad == [(37, 4, 5), (185, 22, 23)]
assert output_bad == [(20, 165, 164)]
assert len(row_bad) == 30
print('PASS: 256 byte recoveries and 32768 bounded RGB555 ratio cases in binary16')
print('REJECT blanket binary16: color recovery', color_bad,
      'final UNORM8', output_bad, 'row coordinate mismatches', len(row_bad), '/544')
