# Phazerville RC1 · Independent T41 test

With RC1, a Lua script on Crow can play a melody through Phazerville’s Quadrants app. Crow sends pitch and gate over I²C, leaving its four physical outputs free for the rest of your patch.

You’ll write a four-note riff in Step 08c. In the optional listening patch (08d), O_C output A controls an oscillator’s pitch and output C triggers an envelope for each note. Run `my_riff()` in Druid and, with the oscillator tuned to C, you’ll hear **C → G → E♭ → C**. The last note lands an octave above the first.

[**Download the tester ZIP (28 MiB)**](https://raw.githubusercontent.com/rainscadence/O_C-Phazerville/a91040f1f02ff9cacd8b7c535903a04da09a96e2/test11/Phazerville-RC1-9feda72b-T41-Test11.zip) · [SHA-256 file](https://raw.githubusercontent.com/rainscadence/O_C-Phazerville/a91040f1f02ff9cacd8b7c535903a04da09a96e2/test11/Phazerville-RC1-9feda72b-T41-Test11.zip.sha256) · [Firmware source](https://github.com/rainscadence/O_C-Phazerville/tree/9feda72bfc7518e99c0e1bbde7276d6c78b09463)

**Invited test only.** This unofficial build is awaiting independent verification. Please allow at least an hour to install RC1, try a Quadrants patch by typing commands and running your own Lua script on stock Crow, then restore your original stock setup. Use the tester ZIP above. GitHub’s **Code → Download ZIP** downloads the whole branch.

## Check your rig

- **All compatible Teensy 4.1 O_C variants are welcome.** Your calibrated module must run stock Phazerville PSv2.0.3 (T41 build `7024f9d8b`) with Quadrants and have a Crow-compatible ii/I²C port, built in or on an expansion. Check your builder’s pinout and electrical specifications. Please report the model and revision so we can track which variants have been tested.
- Start with a known saved Quadrants preset, Auto-save off, a free slot in bank 0 and no previous I²C fork settings or files. Step 01 in **START-HERE.html** walks you through the hardware, software, firmware, preset and wiring checks before you flash anything.
- **A microSD card is optional.** Keep your current setup through recovery. See the storage checks below.
- Stock Crow 4.0.5 as the only active leader, including at startup. Crow and O_C alone are easiest to diagnose. Other followers can stay connected if you know their addresses and none use `0x45` or `0x46`. Stop before probing if unsure. Record your setup in **REPORT.txt**. See [monome’s ii guide](https://monome.org/docs/modular/ii). The helper runs in RAM. Leave Crow firmware unchanged. No Pi or Teletype required.
- A three-wire ii cable, two USB data cables, [Druid](https://github.com/monome/druid), [Teensy Loader](https://www.pjrc.com/teensy/loader.html), a plain-text editor, a multi-message SysEx librarian and a read/write MTP client.

## Before flashing

1. Verify the ZIP against this SHA-256. Run the command for your system in the download folder.

   ```text
   cdbc4051bca0b4814672e3f79f02a5bdb5646250bc25608cff0b780eae7c9278
   ```

   | System | Command |
   | --- | --- |
   | macOS | `shasum -a 256 Phazerville-RC1-9feda72b-T41-Test11.zip` |
   | Linux | `sha256sum Phazerville-RC1-9feda72b-T41-Test11.zip` |
   | PowerShell | `Get-FileHash -Algorithm SHA256 Phazerville-RC1-9feda72b-T41-Test11.zip` |

2. Extract the entire kit, open **START-HERE.html** locally and read the recovery steps first. Copy **REPORT.txt** outside the extracted folder. Use **VERIFY.txt** to check the contents.
3. Get the [official PSv2.0.3 T41 recovery image](https://github.com/djphazer/O_C-Phazerville/releases/tag/PSv2.0.3). Both HEX files show v2.0.3. The install filename ends in **9feda72b.hex** and recovery ends in **7024f9d8b.hex**. Keep them separate. Verify both images, both SysEx exports (Data and Calibration) and the storage backups below before flashing.

## Official procedures

Follow Phazerville’s [Backup / Restore](https://firmware.phazerville.com/Backup-and-Restore), [Saving State](https://firmware.phazerville.com/Saving-State) and [Installation · Method A](https://firmware.phazerville.com/Installation#method-a). Use the T41 export sizes in **VERIFY.txt** and the two exact images above. SysEx does not cover the files below.

## Storage checks in mode X

| Starting setup | Back up twice and verify again after rollback |
| --- | --- |
| No microSD card | Internal flash (`Internal_LFS`). Mark SD checks N/A. |
| microSD installed | Internal flash (`Internal_LFS`) and the card (`SD_Card`) in separate folders. |

Stop if an expected volume is missing or unreadable. Leave an installed card in place. You only need to test your existing setup.

## What you will play

Enter the commands yourself in Druid. The computer talks to Crow over USB. Crow writes pitch and gate to the Quadrants inputs over I²C and reads the two applet outputs back. Try negative CV, a normalized value and a short pulse, then make a copy of the helper and add a four-note riff. The guide includes the code. No Crow firmware change or permanent upload is needed.

**Listening is optional.** Step 08d uses an oscillator, envelope, VCA and monitoring path. You can complete the rest with just the two modules and a computer. Record what you actually heard or mark listening N/A.

## What to report

Follow the guide through first boot in **B · MIDI + I2C**, first Off, opt-in, mapped readback, cold recall, saved Off and verified stock rollback. Keep monitoring muted and signal jacks unpatched except during 08d. Mute again and remove the patch before cold recall. Mode X provides file transfer. Restoring stock requires the official firmware.

Return **REPORT.txt** privately to the person who invited you, including the first unclear or failed step if you stop early. Please keep backups, device identifiers and personal paths private.
