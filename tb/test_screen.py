"""Build a tiny original DMG program and check every displayed pixel."""
from pathlib import Path
import struct
import subprocess


def run(name, program):
    rom = bytearray(32768)
    rom[0x100:0x103] = bytes([0xc3, 0x50, 1])
    rom[0x150:0x150+len(program)] = program
    path = Path("build") / name
    path.with_suffix(".gb").write_bytes(rom)
    subprocess.run(["build/dmg_sim", path.with_suffix(".gb"), "--headless",
                    "--frames", "3", "--bmp", path.with_suffix(".bmp")], check=True)
    bmp = path.with_suffix(".bmp").read_bytes()
    offset = struct.unpack_from("<I", bmp, 10)[0]
    assert struct.unpack_from("<ii", bmp, 18) == (160, 144)
    assert struct.unpack_from("<H", bmp, 28)[0] == 32
    colors = [0xffe0f8d0, 0xff88c070, 0xff346856, 0xff081820]
    return [[colors.index(struct.unpack_from("<I", bmp, offset+4*(160*(143-y)+x))[0])
             for x in range(160)] for y in range(144)]


def store(addr, data):
    return bytes([0x3e, data, 0xea, addr & 255, addr >> 8])


def background():
    for control, base in [(0x91, 0x8000), (0x89, 0x9000)]:
        program = store(0xff40, 0) + store(0xff47, 0xe4)
        program += store(0xff42, 254) + store(0xff43, 253)
        # Change just the upper-left map entry. Its neighbour still uses tile 0.
        program += store(0x9c00 if control & 8 else 0x9800, 1)
        for i in range(8):
            program += store(base+16+2*i, 0xff) + store(base+17+2*i, 0xff)
            program += store(base+2*i, 0x55) + store(base+2*i+1, 255 if i & 2 else 0)
        program += store(0xff40, control) + bytes([0x18, 0xfe])
        frame = run("background", program)
        for y, line in enumerate(frame):
            for x, shade in enumerate(line):
                expected = ((x+253) & 1) | ((y+254) & 2)
                if (x+253) % 256 < 8 and (y+254) % 256 < 8:
                    expected = 3
                assert shade == expected, (control, x, y, expected, shade)
    print("PASS background 2 x 23040 pixels")


def objects():
    # The CPU writes OAM with the LCD off. The first ten intersecting objects
    # count even when their X position hides them.
    program = store(0xff40, 0) + store(0xff47, 0xe4)
    program += store(0xff48, 0xe4) + store(0xff49, 0x1b)
    program += store(0xff4a, 32) + store(0xff4b, 47)
    for row in range(8):
        for tile, (lo, hi) in enumerate([(0, 0), (255, 0), (0, 255), (255, 255),
                                          (0x80 if row == 0 else 0, 0)]):
            program += store(0x8000+16*tile+2*row, lo)
            program += store(0x8001+16*tile+2*row, hi)
    program += store(0x9c00, 3)
    sprites = [
        (0, 24, 1, 0), (0, 20, 2, 0),       # smaller X wins
        (0, 40, 2, 0), (0, 40, 1, 0),       # equal X, first wins
        (0, 56, 4, 0x70), (0, 56, 1, 0),    # flips, transparency and OBP1
        (32, 44, 2, 0x80),                   # behind nonzero window
        (56, 0, 1, 0),                       # left edge
    ] + [(80, -8, 1, 0)] * 10 + [(80, 32, 1, 0)]
    for i, (y, x, tile, flags) in enumerate(sprites):
        for k, byte in enumerate([16+y, 8+x, tile, flags]):
            program += store(0xfe00+i*4+k, byte)
    frame = run("objects", program+store(0xff40, 0xf3)+bytes([0x18, 0xfe]))
    for y, line in enumerate(frame):
        for x, shade in enumerate(line):
            want = 0
            if y < 8:
                if 20 <= x < 28 or 40 <= x < 48:
                    want = 2
                if 28 <= x < 32 or 56 <= x < 64:
                    want = 1
                if (x, y) == (63, 7):
                    want = 2
            if 32 <= y < 40:
                if 40 <= x < 48:
                    want = 3
                if 48 <= x < 52:
                    want = 2
            if 56 <= y < 64 and x < 8:
                want = 1
            assert shade == want, (x, y, want, shade)
    # Tile bit 0 is ignored in 8x16 mode. Vertical flip swaps both halves.
    program = store(0xff40, 0) + store(0xff48, 0xe4)
    for row in range(8):
        program += store(0x8020+2*row, 255) + store(0x8031+2*row, 255)
    for i, byte in enumerate([16, 8, 3, 0x40]):
        program += store(0xfe00+i, byte)
    frame = run("tall", program+store(0xff40, 0x96)+bytes([0x18, 0xfe]))
    for y in range(16):
        assert frame[y][:8] == [2 if y < 8 else 1]*8
    print("PASS window, object priority, palettes, flips, line limit and 8x16")


def dma():
    # Load from WRAM, wait out the transfer in HRAM, then return to ROM.
    program = store(0xff40, 0) + store(0xff48, 0xe4)
    for row in range(8):
        program += store(0x8010+row*2, 0xff)
    for i, value in enumerate([32, 24, 1, 0]):
        program += store(0xc000+i, value)
    routine = [0x3e, 0xc0, 0xe0, 0x46, 0x3e, 40, 0x3d, 0x20, 0xfd, 0xc9]
    for i, byte in enumerate(routine):
        program += store(0xff80+i, byte)
    program += bytes([0xcd, 0x80, 0xff]) + store(0xff40, 0x92)
    frame = run("dma", program+bytes([0x18, 0xfe]))
    for y, line in enumerate(frame):
        for x, shade in enumerate(line):
            assert shade == int(16 <= x < 24 and 16 <= y < 24), (x, y, shade)
    print("PASS CPU to HRAM to DMA to sprite")


if __name__ == "__main__":
    background()
    objects()
    dma()
