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


if __name__ == "__main__":
    background()
