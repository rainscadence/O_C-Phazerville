"""Check the Teletype package and replay its parsed PHZ commands against Quadrants."""
import hashlib
import os
from pathlib import Path
import subprocess
import tempfile

here = Path(__file__).resolve().parent
root = here.parent


def check_hex(path):
    base = entry = None
    seen = set()
    eof = False
    for number, line in enumerate(path.read_text().splitlines(), 1):
        raw = bytes.fromhex(line[1:])
        if eof or not line.startswith(":") or len(raw) < 5 or len(raw) != raw[0]+5 or sum(raw) % 256:
            raise ValueError(f"Bad HEX record {number}")
        offset = int.from_bytes(raw[1:3], "big")
        kind, data = raw[3], raw[4:-1]
        if kind == 4 and not offset and len(data) == 2:
            base = int.from_bytes(data, "big") << 16
        elif kind == 5 and not offset and len(data) == 4 and entry is None:
            entry = int.from_bytes(data, "big")
        elif kind == 0 and data and base is not None:
            for address in range(base+offset, base+offset+len(data)):
                if address in seen or not 0x80000000 <= address < 0x8004E000:
                    raise ValueError(f"Overlapping or out-of-range byte at {address:#x}")
                seen.add(address)
        elif kind == 1 and not offset and not data:
            eof = True
        else:
            raise ValueError(f"Unexpected HEX record {number}")
    if not eof or entry != 0x80000008 or entry not in seen or min(seen) != 0x80000000:
        raise ValueError("Missing reset, entry or EOF")
    print(f"HEX verified, {len(seen)} bytes, last byte {max(seen):#x}")


def replay(tmp):
    subprocess.run(["tar", "-xzf", here / "source.tar.gz", "-C", tmp], check=True)
    tests = tmp / "teletype-phz-rc1/tests"
    subprocess.run(["make", "-j4", "tests"], cwd=tests, check=True)
    result = subprocess.run(["./tests"], cwd=tests, text=True, stderr=subprocess.PIPE,
                            env=dict(os.environ, PHZ_TRACE="1"), check=True)
    frames, expected = [], []
    for line in result.stderr.splitlines():
        if line.startswith("PHZFRAME "):
            frame = line.split(" ", 1)[1]
            frames.append(frame)
            if frame.startswith("7 "):
                expected.append("ok")
        elif line.startswith("PHZREPLY "):
            expected.append(line.split()[1])
    if len(frames) != 17 or len(expected) != len(frames):
        raise ValueError("Incomplete PHZ test trace")
    bus = tmp / "bus"
    subprocess.run(["clang++", "-std=c++11", "-O1", "-Itest/ii_maps/fakes", "-Isrc",
                    root / "crow/test/bus.cpp", "-o", bus], cwd=root / "software", check=True)
    actual = subprocess.run([bus], input="\n".join(frames)+"\n", text=True,
                            stdout=subprocess.PIPE, check=True).stdout.splitlines()
    if actual != expected:
        raise ValueError(f"RC1 returned {actual}, expected {expected}")
    print(f"All {len(frames)} Teletype frames matched the Quadrants RC1 host receiver")


if __name__ == "__main__":
    for line in (here / "SHA256SUMS").read_text().splitlines():
        digest, name = line.split()
        if hashlib.sha256((here / name).read_bytes()).hexdigest() != digest:
            raise ValueError(f"Checksum mismatch for {name}")
    check_hex(here / "teletype.hex")
    with tempfile.TemporaryDirectory() as work:
        replay(Path(work))
