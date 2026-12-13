"""Exercise the complete Verilated DMG with the 2048-gb homebrew ROM."""
import argparse
from hashlib import sha256
from pathlib import Path
import subprocess

ROM = Path("build/roms/2048.gb")
URL = "https://raw.githubusercontent.com/wyattferguson/2048-gb/master/2048.gb"
DIGEST = "46f9ab6a5e9acb81c76e9c2c6526db1ed4e03b4fb6f36c23fb786e31f9659fc5"
# SHA-256 of monochrome frames/cells from Gambatte, lightest shade first.
TITLE = "2863edea95b1807fd952ecd6b4420cb5a5efaacb8d4801c1f88fdb38fe48a289"
CELLS = {
    "b4e6606ccf2672fe3da6318e80fb4edca16575371aed0fe9afac3de1666891fd": 0,
    "4219b36e9a0f607582fb2cfd49c34c8df13b1e4ad81ff7df79f7493119b99daf": 2,
    "4269fedcf94fe3b5093af72d5fb86a8bd8973ecc668ddff7c69ae3cbbdfe15b9": 4,
    "ec588f10e7957de99a80089464f2d602436c7128f61c18384d9c72eeefdc2f88": 8,
    "eb67db583ec1a2c3c2e68d8758bed1381c532bf8591222e8afc7e9d85946cbf5": 16,
}
SIZE = 160 * 144
RIGHT, LEFT, UP, DOWN = 1, 2, 4, 8
MOVES = [LEFT, UP, RIGHT, DOWN, LEFT, UP]


def board(frame, number):
    result = []
    for y in range(8, 128, 24):
        for x in range(24, 144, 24):
            tile = b"".join(frame[i:i+24] for i in range(y*160+x, (y+24)*160+x, 160))
            digest = sha256(tile).hexdigest()
            if digest not in CELLS:
                raise ValueError(f"frame={number} x={x} y={y} unknown cell {digest}")
            result.append(CELLS[digest])
    return result


def slide(before, direction):
    result = [0]*25
    for line in range(5):
        indices = [5*line+i if direction in (LEFT, RIGHT) else 5*i+line for i in range(5)]
        if direction in (RIGHT, DOWN):
            indices.reverse()
        values = [before[i] for i in indices if before[i]]
        for index in indices:
            if not values:
                break
            value = values.pop(0)
            if values and values[0] == value:
                value += values.pop(0)
            result[index] = value
    return result


def check(name, frames):
    if len(frames) != 210 or any(len(f) != SIZE for f in frames):
        raise ValueError(f"{name} incomplete replay")
    if sha256(frames[59]).hexdigest() != TITLE:
        raise ValueError(f"{name} frame=60 title mismatch")
    current = board(frames[75], 76)
    if sorted(x for x in current if x) not in ([2, 2], [2, 4], [4, 4]):
        raise ValueError(f"{name} frame=76 invalid initial board {current}")
    merges = 0
    for direction, number in zip(MOVES, (110, 132, 150, 169, 186, 210)):
        expected = slide(current, direction)
        actual = board(frames[number-1], number)
        changes = [(x, y) for x, y in zip(expected, actual) if x != y]
        if expected == current or changes not in ([(0, 2)], [(0, 4)]):
            raise ValueError(f"{name} frame={number} mask={direction} before={current} "
                             f"expected before spawn={expected} actual={actual}")
        merges += expected.count(0) - current.count(0)
        current = actual
    if merges < 1:
        raise ValueError(f"{name} missing merge coverage")
    print(f"PASS {name} title, Start, 6 moves, {merges} merges")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--fetch", action="store_true")
    parser.add_argument("--gambatte")
    args = parser.parse_args()
    if args.fetch and not ROM.exists():
        data = subprocess.check_output(["curl", "-fsSL", "--max-time", "45", "--retry", "3",
                                        "--retry-all-errors", URL])
        if sha256(data).hexdigest() != DIGEST:
            raise SystemExit("Unexpected download checksum")
        ROM.parent.mkdir(parents=True, exist_ok=True)
        ROM.write_bytes(data)
    if not ROM.exists():
        raise SystemExit("Run make fetch-game first")
    if sha256(ROM.read_bytes()).hexdigest() != DIGEST:
        raise SystemExit(f"{ROM} SHA-256 mismatch")
    if args.fetch:
        print(f"{ROM} checksum OK")
        return

    keys = bytearray(210)
    for start, mask in zip([60, 96, 114, 132, 150, 168, 186], [128] + MOVES):
        keys[start:start+5] = bytes([mask])*5
    Path("build/game.keys").write_bytes(keys)
    subprocess.run(["build/dmg_sim", ROM, "--headless", "--frames", str(len(keys)),
                    "--input", "build/game.keys", "--video", "build/game.raw",
                    "--bmp", "build/game.bmp"], check=True)
    data = Path("build/game.raw").read_bytes()
    check("SM83", [data[i:i+SIZE] for i in range(0, len(data), SIZE)])
    if args.gambatte:
        from gambatte import run
        check("Gambatte", run(args.gambatte, ROM.read_bytes(), keys))


if __name__ == "__main__":
    main()
