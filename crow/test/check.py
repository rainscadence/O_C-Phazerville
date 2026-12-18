"""Exercise the helper against Crow Lua and Phazerville's host Wire adapter."""
from pathlib import Path
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
root = here.parents[1]
if len(sys.argv) != 2:
    sys.exit("Usage: python3 crow/test/check.py /path/to/crow")
crow = Path(sys.argv[1]).resolve()
if not (crow / "version.txt").read_text().startswith("4.0.5 "):
    sys.exit("Expected Crow v4.0.5")
if (root / "crow/phz.lua").stat().st_size >= 16380:
    sys.exit("Script exceeds Crow storage")

with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "bus"
    subprocess.run(
        ["clang++", "-std=c++11", "-O1", "-Itest/ii_maps/fakes", "-Isrc",
         here / "bus.cpp", "-o", exe],
        cwd=root / "software", check=True,
    )
    with subprocess.Popen([exe], stdin=subprocess.PIPE, stdout=subprocess.PIPE) as bus, \
         subprocess.Popen(["lua", here / "test.lua", crow], cwd=root,
                          stdin=subprocess.PIPE, stdout=subprocess.PIPE) as lua:
        passed = False
        for line in lua.stdout:
            if line.startswith(b"PASS"):
                print(line.decode().strip())
                passed = True
                break
            bus.stdin.write(line)
            bus.stdin.flush()
            result = bus.stdout.readline()
            if not result:
                lua.terminate()
                sys.exit("Receiver exited without a reply")
            lua.stdin.write(result)
            lua.stdin.flush()
        bus.stdin.close()
        if lua.wait() or bus.wait() or not passed:
            sys.exit("Crow helper test failed")
