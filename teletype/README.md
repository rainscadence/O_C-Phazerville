# Teletype PHZ RC1.2 for Quadrants

Use Teletype as the I²C leader to play and read back Quadrants mappings. **Stock Teletype needs this custom firmware for the PHZ operators.** If you use [Crow](../crow/README.md) as the leader, skip this installation. Crow runs the Lua library on stock v4.0.5.

**Bench candidate for monome Teletype with AT32UC3B0512 only.** The build and protocol passed offline tests. A physical Teletype flash, round trip and rollback are still pending. Never load this HEX on an O_C or Crow. The O_C needs the community RC1 Suite with **B · MIDI + I2C** on T41 and an I²C expansion.

**Independent testers** · [Download the RC1.2 tester ZIP](Teletype-v5-PHZ-RC1.2-Quadrants.zip?raw=true) · [ZIP checksum](Teletype-v5-PHZ-RC1.2-Quadrants.zip.sha256?raw=true)

Download both files into the same folder. On macOS run `shasum -a 256 -c Teletype-v5-PHZ-RC1.2-Quadrants.zip.sha256` there. On Linux use `sha256sum -c Teletype-v5-PHZ-RC1.2-Quadrants.zip.sha256`. On Windows compare `Get-FileHash Teletype-v5-PHZ-RC1.2-Quadrants.zip -Algorithm SHA256` with the checksum file. Stop if the hash differs. Extract the ZIP, open `START-HERE.html` and follow the backup instructions before flashing. Record results in `REPORT.txt`. Keep scene exports and recovery images private.

[Download teletype.hex](teletype.hex?raw=true) · [Checksums](SHA256SUMS) · [Matching source](source.tar.gz?raw=true) · [Review the changes](rc1.patch)

## Find PHZ help

Press **Alt-H**, then **Ctrl-F**, enter `PHZ` and press **Enter**. Look for **18/18 PHZ QUADRANTS**. Use the up and down arrows to scroll and **Alt-H** to return. From the first help page you can also use the right arrow to reach page 18.

The [manual](docs/teletype.pdf) covers setup and a Live example on printed pages 169–170. The [I²C cheat sheet](docs/cheatsheet-i2c.pdf) lists all seven operators and four modifiers on page 7. For searchable HTML, download [teletype.html](docs/teletype.html?raw=true) and open it locally. Search for **Phazerville (PHZ)**.

## Back up before installing

1. Mute monitoring and disconnect downstream outputs. Export the scenes to a **blank FAT USB drive**. Wait for Teletype to finish writing and reading and return to Live. Copy all 32 `tt##s.txt` files to a computer and check the contents. Files named `tt##.txt` on the drive can overwrite scenes on insertion. See [Teletype USB backup](https://github.com/monome/teletype/blob/e390bacdf024f2234e2ade6a4821773b9a80a322/docs/quickstart.md#usb-backup).
2. Follow [monome’s firmware backup and restore instructions](https://monome.org/docs/modular/update/#teletype) to save the current Teletype image under a separate name. Verify two reads match and are nonempty. Keep the original firmware, calibration information and scene exports somewhere safe. **Flashing erases memory.** Stop if you cannot verify your backup.
3. Download the raw HEX above and compare `shasum -a 256 teletype.hex` with the first line of [SHA256SUMS](SHA256SUMS). If you cloned the branch, run `shasum -a 256 -c SHA256SUMS` inside this directory instead.
4. Follow the [monome update procedure](https://monome.org/docs/modular/update/) for Teletype. Use the Teletype restore procedure with this `teletype.hex` as the input image. Keep other DFU devices disconnected. Check for successful programming and verification before restarting. Only confirm a scene overwrite for an intentional first initialization after verifying both backups. Never confirm it during recovery. Check for `v5 PHZ RC1.2` in Live and use an empty scene for the first test.

To roll back, export any new work separately and restore the verified **original** HEX using the same monome procedure. Verify the original scenes and calibration. Keep PHZ scripts separate from stock scenes. Stock Teletype cannot interpret these operators.

## Set up Quadrants

1. Power down and remove USB power before changing bus cables. Match GND, SDA and SCL using the [Teletype ii wiring reference](https://monome.org/docs/teletype/) and the expansion’s labels. Start with Teletype as the only leader. Leave other leaders disconnected or idle.
2. Hold Z at O_C startup, release at USB Device Mode and tap **B · MIDI + I2C**. Open Quadrants. Hold B and turn the left encoder to **I2C Maps** just after MIDI Maps. Use the right encoder to select, click, edit and confirm.
3. Turn the follower **On** and choose **0x45** if free. It defaults to Off. Exit with A. Hold Z, click the right encoder and release both. Highlight Quadrants and long-press the right encoder to save global settings. Wait for completion, then reboot into B. Changing the address or switching the follower off also takes a global save and reboot.
4. Set up the [illustrated example patch](../crow/README.md#make-the-example-patch). Use AttenOff at unity and zero offset in the upper left and Logic with BUFA in the upper right. Define I01 as ±5 V input and I02 as 0–5 V input. Set I32 to read output A and I31 to read output C. In **B + Y** Input Mapping assign CV1 to I01 and TR3 to I02. Keep gain and division at unity. Exit with A and use **A + X** to save an unused preset. This preset stores the routes separately from global follower settings.

## First notes from Live

Enter one line at a time. Wait a moment after each write so Quadrants can process it. Readback comes from the applet, so its settings affect the result. Start by entering `PHZ.ADDR`. It should return **69** for 0x45. For 0x46 enter `PHZ.ADDR 70` before sending anything.

| Enter in Live | Expected with the example patch |
|---|---|
| `PHZ.Q.IN 1 4096` | A goes to +2.5 V |
| `PHZ.Q.OUT 32` | About 4096 |
| `PHZ.Q.OK` | 1 for a valid reading |
| `PHZ.Q.IN 1 -4096` | A goes to −2.5 V |
| `PHZ.Q.OUT 32` | About −4096 |
| `PHZ.Q.POS 1 8192` | A returns to the midpoint of ±5 V |
| `PHZ.Q.OUT 32` then `PHZ.Q.OK` | 0, then 1 for a valid zero |
| `PHZ.Q.IN 2 8192` | C goes high |
| `PHZ.Q.OUT 31` | About 9830 for a 6 V gate |
| `PHZ.Q.IN 2 0` | C goes low |
| `PHZ.Q.IN 1 0` | A returns to zero |
| `PHZ.Q.OUT 1` then `PHZ.Q.OK` | 0, then 0 because I01 is an input |

## Operator reference

Numbers 1–32 are I2C Maps slots. A voltage code of 16384 equals 10 V. The mapping range limits what reaches an applet. Use deliberate changes during testing and avoid tight polling loops.

| Operator | Action |
|---|---|
| `PHZ` / `PHZ n` | Read or select destination 1–4. Destination 1 defaults to address 69. The others start disabled. |
| `PHZ.ADDR` / `PHZ.ADDR n` | Read or set the selected 7-bit address in decimal, 8–119. Zero disables this destination on Teletype. |
| `PHZ1:` … `PHZ4:` | Temporarily select a destination for one command, e.g. `PHZ2: PHZ.ADDR 70`. |
| `PHZ.Q.IN m v` | Write a signed Teletype voltage code to input m. |
| `PHZ.Q.POS m p` | Write a position from 0 to 16384 across the mapped range. |
| `PHZ.Q.OUT m` | Read an output and fetch validity immediately. Returns zero on failure. This is digital readback, before the physical jack. |
| `PHZ.Q.OK` | Return the last read’s cached validity without bus traffic. Changing selection or address, entering or leaving a scoped command, or loading a scene clears it. Select with `PHZ n` for paired OUT and OK calls. |
| `PHZ.ERR` | Read the last PHZ operation status. Zero means no detected error. A successful write still needs a suitable input mapping. |

Selection and addresses reset on scene load. Put any custom address in the scene’s Init script. Error 1 means invalid argument, 2 disabled destination, 3 send failure, 4 receive failure, 5 malformed reply and 7 unavailable output. For 3 or 4, stop traffic and check the boot mode, follower, address and wiring. **A driver fault blocks further PHZ transfers until Teletype reboots.** Power down before rewiring.

This companion implements Quadrants only. Earlier experimental PHZ builds use different packets. Avoid importing scenes that depend on experimental quantizer, bus or MIDI commands.

## Build and verify

[Teletype base](https://github.com/monome/teletype/commit/e390bacdf024f2234e2ade6a4821773b9a80a322) · [libavr32](https://github.com/monome/libavr32/commit/b37dc3f6c67a796072ae9196551938c9d2863875) · [GPL v2](LICENSE) · [Atmel notice](ATMEL.txt)

The complete archive includes the changes in `rc1.patch` and dependencies. Do not apply the patch twice. From this directory with Docker and the pinned AVR32 GCC 4.4.7 image available, rebuild without hardware access.

```sh
docker run --rm -i --platform linux/amd64 --network none --cap-drop=ALL \
  --security-opt=no-new-privileges --entrypoint /bin/bash \
  dewb/monome-build@sha256:9446f4113e448dc4a853e3c0711d2d80ed425716e193820ddee923e7ca4023be \
  -c 'set -e; cd /tmp; tar xzf -; cd teletype-phz-rc1; make -B -C module -j4 >&2; cat module/teletype.hex' \
  < source.tar.gz > rebuilt.hex
cmp teletype.hex rebuilt.hex
```

To regenerate the manuals and both cheat sheets, use a new directory and run the following from the folder containing the archive. PDF metadata may vary between builds.

```sh
mkdir -p regenerated
docker run --rm -i --platform linux/amd64 --network none --cap-drop=ALL \
  --security-opt=no-new-privileges --entrypoint /bin/bash \
  dewb/monome-build@sha256:9446f4113e448dc4a853e3c0711d2d80ed425716e193820ddee923e7ca4023be \
  -c 'set -e; cd /tmp; tar xzf -; cd teletype-phz-rc1; make -C docs -j2 >&2; tar czf - docs/teletype.html docs/teletype.pdf docs/cheatsheet-i2c.pdf docs/cheatsheet.pdf' \
  < source.tar.gz > regenerated/docs.tgz
tar xzf regenerated/docs.tgz -C regenerated
```

In a checkout of this branch, run `python3 teletype/check.py` from the repository root with Make, Ragel 6, a C compiler, clang++ and tar. It verifies package hashes and Intel HEX records, checks embedded PHZ text, display widths and help searches in both directions, builds the Teletype host tests and replays 17 transactions through the RC1 Quadrants receiver with simulated Wire and applets. The HEX ends at `0x8004DBA7` with 1,112 bytes remaining before the scene area at `0x8004E000`. These checks do not measure physical timing or establish preservation across a DFU erase.
