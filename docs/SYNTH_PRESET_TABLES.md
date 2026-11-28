# SYNTH: presets carry imported wavetables

Status: implemented on the `claude/synth-preset-tables` branch. Measured by
`ChimeraSynthTests` on Linux. Not tried in a DAW, and not on Windows or macOS.
A preset file written on one computer was not opened on another.

## Why

An imported wavetable was saved with the project only. A preset saved from an
oscillator that plays an imported table kept the switch but not the table, so
on another project or computer it played the built-in table instead. Now the
preset file holds the table.

## What a preset holds

- For each oscillator whose imported table is playing (its switch is on) when
  SAVE is pressed: the table's name and its frames as imported (2048 samples
  each, 32-bit).
- An oscillator that has an imported table but is not playing it (the switch
  is off) puts no table in the preset.
- Samples are still not in a preset.
- The status line says "Saved "name" with 1 wavetable." The list marks such
  presets `USER + WT`.

## Loading

- The table goes into its oscillator and replaces the imported table that
  was there. It comes back exactly as it was imported (tested: difference 0).
- An oscillator the preset has no table for keeps its own imported table;
  the preset switches it off, as before.
- **The replaced table is gone** unless the project is saved under another
  name first or the table is in another preset. Loading a preset still
  cannot be undone.
- The table then belongs to the project like any imported table and is saved
  with it.
- If the file's wavetable is damaged, or the file changed since the folder
  was read and cannot be read, nothing is loaded and the status line says
  why.

## The file

- Same format name and version (1). A `tables` list is added: per table the
  oscillator (0-2), name, number of frames, what the source file held, and the
  frames as base64 of 32-bit floats, least significant byte first.
- A preset without tables is written exactly as before.
- A file may now be up to 4 MB (it was 256 KB). One 64-frame table makes a
  file of about 0.7 MB; three fit.
- Refused as a whole: a table for an oscillator that does not exist, two
  tables for one oscillator, a frame count outside 1-64, frames whose length
  does not match the count, text that is not base64, a value that is not a
  finite number.
- Reading the folder for the list does not decode the tables; a preset's
  tables are read when it is loaded.

## Compatibility

- No parameter was added or changed.
- A preset file written before this change loads as before.
- A build from before this change reads a preset with tables only if the
  file is under 256 KB (a table of up to about 20 frames), and then loads it
  without the table. No released build has presets.

## Not done

- Samples in presets.
- A warning before a preset replaces an oscillator's imported table.
- Sharing one copy of a table between presets: each preset holds its own.
- Factory presets with imported tables.
- The manual text says a preset does not carry imported wavetables; it is
  not updated here (it is in a pull request that is still open).

## Measurements

From `ChimeraSynthTests` on Linux (x86-64), this branch.

- A preset with one 4-frame table: 49426 bytes; largest difference after
  write and read 0.
- A preset with one 64-frame table: 688 KiB.
- A folder of 41 presets with tables (40 of them 64 frames): listed in 71 ms;
  one of them read whole in 9 ms (one run, this machine). Without tables, 304
  presets list in about 40 ms.
- On the page: a table imported into oscillator B, saved in a preset, removed
  from the project and loaded from the preset: largest difference from the
  imported table 0; the oscillator's switch is on and the menu shows it.
- A preset without a table loaded afterwards: the table stays, switched off.
- A preset saved with the switch off: no table in the file.
- A preset whose table was damaged after the folder was read: no parameter
  written, the oscillator's table unchanged, the loaded preset's name
  unchanged.
