# Quadrants RC1 with Crow

[Download the guide and script](Phazerville-Crow-RC1.zip?raw=true) · [Printable guide](Phazerville-Crow-RC1.pdf) · [Lua library](phz.lua)

This community branch adds I²C mapping to **Quadrants on T41 with an I²C expansion**. It is under test. The ZIP contains the guide and Lua script only. Use an O_C running this branch's combined Suite. A stock Phazerville release does not include these mappings.

**Crow needs no firmware modification.** Use [official Crow v4.0.5](https://github.com/monome/crow/releases/tag/v4.0.5) and [Druid](https://github.com/monome/druid). The script adds `ii.phz` for the running session using [Crow's raw I²C API](https://monome.org/docs/crow/reference/#ii). It follows the command style of `ii.jf` and `ii.wsyn` and the script-based approach of [crow-i2c2midi](https://github.com/mreid/crow-i2c2midi).

## Set up the module

1. Back up existing data. Power down and disconnect USB power before changing the bus wiring. Match GND, SDA and SCL. Check [Crow's connector orientation](https://monome.org/docs/crow/). Start with Crow as the only leader. Keep outputs unpatched or monitoring muted for the first check.
2. Hold Z during power-up. Release Z at **USB Device Mode**, then tap **B · MIDI + I2C** for this boot. A runs MIDI + Audio and X runs MTP + O_C Stock. Only B offers the Quadrants follower.
3. Open Quadrants. Hold B to enter Config. Turn the left encoder one page beyond MIDI Maps to **I2C Maps**. Use the right encoder to select a field, click to edit, turn and click to confirm.
4. The follower defaults to Off. Set **Follower On** and **Address 0x45** if free. Press A to exit. Hold Z, click the right encoder and release both. Highlight Quadrants and long-press the right encoder to save global settings. Wait for the save to finish, then reboot into B. Address changes and disabling the follower also require a global save and reboot.

## Make the example patch

Load **AttenOff** in the upper left with 0 V offset and 100% gain. Load **Logic** in the upper right with its first function set to **BUFA**. Hold B and return to I2C Maps. Numbers 1–32 identify mappings, independent of physical jack numbers.

| Mapping | Direction | Range or source | Signal |
|---|---|---|---|
| I01 | Input | ±5 V | Crow pitch into CV1 |
| I02 | Input | 0–5 V | Crow gate into TR3 |
| I31 | Output | C | Read the Logic gate |
| I32 | Output | A | Read AttenOff pitch |

Exit with A. Press **B + Y** for Input Mapping. Turn past the native sources and select **I01 for CV1** and **I02 for TR3**. Leave gain and trigger division at unity. Exit with A. Press **A + X**, turn the left encoder to **Save** and use the right encoder to choose and confirm an unused preset. This saves the applets and mappings. The preset letter is independent of the boot option.

![I01 pitch input](guide/screens/b-maps.png)
![CV1 and TR3 assignment](guide/screens/optin-cv1-gain.png)
![I31 gate readback](guide/screens/b-i31.png)

## Play from Crow

Save any live edits first. Connect Crow over USB and close other serial clients. In the folder containing `phz.lua`, run these two shell commands. The first replaces the live script in memory and leaves the flash copy intact.

```sh
druid run phz.lua
druid
```

Enter one Lua command at a time at the Druid prompt. Pause after writing and wait for each read to print before continuing.

```lua
ii.phz.help()
ii.phz.cv(1, 2.5)
ii.phz.get("cv", 32)   -- expect I32 2.500 V
ii.phz.cv(1, 0)
ii.phz.gate(2, 1)
ii.phz.get("cv", 31)   -- about 6 V on the reference Logic patch
ii.phz.gate(2, 0)
ii.phz.get("cv", 31)   -- expect I31 0.000 V
```

For a four-note phrase, patch O_C A to oscillator pitch (1 V/oct) and C to an envelope gate. Send the oscillator through a VCA controlled by that envelope. Bring monitoring up gently, enter `phz_phrase()` and wait for it to finish. Try `ii.phz.pulse(2, 0.05)` for a 50 ms pulse or `ii.phz.norm(1, 0.5)` for the midpoint of a mapping's range.

## Readback and troubleshooting

- `ii.phz.get("cv", n)` requests the applet output before the DAC. It delivers the result asynchronously to `ii.phz.event(e, volts)`. Check `e.valid` and `e.arg` (mapping number). A valid zero is a real reading. Invalid outputs and timeouts return nil with `e.error`.
- If a read times out, check boot mode B, the active Quadrants preset, saved follower state and address. If using 0x46, also change the local address in `phz.lua` and rerun it. For an invalid output, check the mapping direction and source.
- Keep one read outstanding at a time. Allow a pulse to finish before reading. Reduce traffic if **I2C dropped** appears.
- When adapting the script, include the helper block once and preserve the `ii.event_raw` handler chain for other devices.

**Verification so far.** Stock Crow v4.0.5 exchanged CV and gate messages with RC1 at 0x45 on hardware. The packaged helper and four-note phrase passed offline simulation. A live run of the helper remains pending.

## Development

Run `software/test/ii_maps/run.sh` from the repository root for firmware regressions. With Python 3, Lua, clang++ and a local checkout of [Crow v4.0.5](https://github.com/monome/crow/tree/v4.0.5), run `python3 crow/test/check.py /path/to/crow`. This exercises the stock Lua modules and RC1 receiver with simulated Wire, clocks and applets. It does not access USB.

The [PDF source](guide/guide.py) uses ReportLab and macOS supplemental fonts. Regenerate with `python3 crow/guide/guide.py`. To refresh the bundle, run `zip -j crow/Phazerville-Crow-RC1.zip crow/Phazerville-Crow-RC1.pdf crow/phz.lua` from the root.
