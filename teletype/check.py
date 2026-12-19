"""Check the Teletype package and replay its parsed PHZ commands against Quadrants."""
import hashlib
import os
import re
from pathlib import Path
import subprocess
import tempfile

here = Path(__file__).resolve().parent
root = here.parent


def check_hex(path):
    base = entry = None
    seen = set()
    image = bytearray(0x4E000)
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
                image[address - 0x80000000] = data[address - base - offset]
        elif kind == 1 and not offset and not data:
            eof = True
        else:
            raise ValueError(f"Unexpected HEX record {number}")
    if not eof or entry != 0x80000008 or entry not in seen or min(seen) != 0x80000000:
        raise ValueError("Missing reset, entry or EOF")
    print(f"HEX verified, {len(seen)} bytes, last byte {max(seen):#x}")
    return image


def check_help(src, tmp, image):
    """Exercise the packaged search implementation against its actual help pages."""
    help_c = (src / "module/help_mode.c").read_text()
    version = (src / "PHZ_VERSION").read_text().strip()
    page = help_c.split("const char* help18[")[1].split("};")[0]
    lines = re.findall(r'"([^"]*)"', page)
    if len(lines) != 29 or any(s.encode() + b"\0" not in image for s in lines + [version]):
        raise ValueError("Missing PHZ version or help string in HEX")
    font = (src / "libavr32/src/font.c").read_text()
    widths = {chr(int(n, 16)): 7 - int(a) - int(b) for n, a, b in
              re.findall(r"0x([0-9a-fA-F]+)UL,.*?\*/ (\d), (\d),", font)}
    if max(sum(widths[c] for c in line) for line in lines) > 119:
        raise ValueError("Help text exceeds the display space")
    test = tmp / "search.c"
    declarations = help_c[help_c.index("#define HELP_PAGES"):help_c.index("static uint8_t page_no;")]
    state = help_c[help_c.index("typedef struct {"):help_c.index("typedef enum {")]
    search = help_c[help_c.index("bool text_search_forward", help_c.index("void set_help_mode()")):
                    help_c.index("void process_help_keys")]
    test.write_text("""#include <stdbool.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>
""" + declarations + state + search + """
int main(void) {
    const char *names[] = {"PHZ", "PHZ.ADDR", "PHZ.Q.IN", "PHZ.Q.POS",
                           "PHZ.Q.OUT", "PHZ.Q.OK", "PHZ.ERR",
                           "PHZ1:", "PHZ2:", "PHZ3:", "PHZ4:"};
    assert(HELP_PAGES == 18 && help_pages[17] == help18 && help_length[17] == 29);
    for (int i = 0; i < 11; ++i) {
        search_state_t f = {0, 0}, r = {HELP18_LENGTH, 0};
        assert(text_search_forward(&f, names[i], help18, HELP18_LENGTH));
        assert(text_search_reverse(&r, names[i], help18, HELP18_LENGTH));
        if (i) assert(f.line == r.line && !f.ch && !r.ch);
    }
    return 0;
}
""")
    subprocess.run(["cc", "-std=c99", test, "-o", tmp / "search"], check=True)
    subprocess.run([tmp / "search"], check=True)
    print(f"{version} help verified, 29 lines and 11 names searchable both ways")


def replay(tmp, image):
    subprocess.run(["tar", "-xzf", here / "source.tar.gz", "-C", tmp], check=True)
    check_help(tmp / "teletype-phz-rc1", tmp, image)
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
    image = check_hex(here / "teletype.hex")
    with tempfile.TemporaryDirectory() as work:
        replay(Path(work), image)
