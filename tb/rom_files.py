"""Fetch pinned test data on demand. Never install ROMs into the source tree."""
from hashlib import sha256
from pathlib import Path
import subprocess
import sys
import tarfile

root = Path("build/roms")
mts = "mts-20240926-1737-443f6e1"
files = {
    "cpu_instrs.gb": (
        "https://raw.githubusercontent.com/retrio/gb-test-roms/master/cpu_instrs/cpu_instrs.gb",
        "8c5e12f41e0ba5bbca796944f92ffe6de28809198682c4332e38d1b3cf56fcf2"),
    "instr_timing.gb": (
        "https://raw.githubusercontent.com/retrio/gb-test-roms/master/instr_timing/instr_timing.gb",
        "646067b3d6c79fda810e9c3f1cb7c0efd5abb0a7ac06437c54e65720c15d9925"),
    "mts.tar.xz": (
        f"https://gekkio.fi/files/mooneye-test-suite/{mts}/{mts}.tar.xz",
        "d9ab11a01351e0eb2dea485237027c4dd66c0528c707d21ff78604157b967837"),
}

root.mkdir(parents=True, exist_ok=True)
for name, (url, digest) in files.items():
    dest = root / name
    if dest.exists():
        data = dest.read_bytes()
    elif "--fetch" in sys.argv:
        data = subprocess.check_output(["curl", "-fsSL", "--max-time", "60", url])
    else:
        sys.exit(f"{dest} missing. Run make fetch-roms first.")
    if sha256(data).hexdigest() != digest:
        sys.exit(f"{dest} SHA-256 mismatch")
    if not dest.exists():
        dest.write_bytes(data)

with tarfile.open(root / "mts.tar.xz") as archive:
    for entry in archive:
        path = Path(entry.name)
        if entry.isfile() and path.parent == Path(mts, "acceptance") and path.suffix == ".gb":
            dest = root / path
            dest.parent.mkdir(parents=True, exist_ok=True)
            data = archive.extractfile(entry).read()
            if not dest.exists():
                dest.write_bytes(data)
            elif dest.read_bytes() != data:
                sys.exit(f"{dest} differs from pinned archive")
print("ROM checksums OK")
