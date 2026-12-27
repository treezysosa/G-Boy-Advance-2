# 0.23.0 — MIDI workflow and optional CPU budgets

Windows releases remain **64-bit x64 only**. The existing 654 factory patches,
50 skins, 64 stable parameter IDs and retained program/source identities stay
unchanged. There is no new unlimited melody composer.

## Controls

- Open the Loop Generator cartridge. MIDI prepares independently for MIDI TO
  INSTRUMENT, Alt-drag FL PLAYLIST and COPY MIDI FILE. Opening the browser,
  changing sounds or editing notes no longer automatically renders WAV audio.
- Click PREPARE WAV, or click FL PLAYLIST, to request an audio render. Wait for
  WAV ready, then drag FL PLAYLIST into the Playlist. CANCEL WAV interrupts a
  pending render. MIDI remains available. Exports persist because DAW projects
  may reference them; delete unused exports yourself.
- Click an existing note in the piano roll. Drag to move, drag its right edge to
  resize, or edit start, duration, pitch and velocity in the inspector. Delete
  removes the selection. UNDO MIDI / REDO MIDI (Ctrl/Cmd+Z and Ctrl/Cmd+Y or
  Shift+Z) retain up to 32 previous edits. Shuffle uses the same history.
  Importing a new source or loading a scene/project starts a new history.
  Empty edited clips save/export as MIDI; WAV requires at least one note.
- SCENES / FAVORITES saves notes, key, loop length, tempo/follow mode, current
  instrument settings, SoundFont reference and performance profile. Search by
  name/tags/sound, mark favorites, rename, update or delete user scenes. Loading
  stops playback. SoundFont banks remain separate and must be available in the
  local cache; scene files do not embed audio or bank data.
- SELECT → PERFORMANCE offers Original patch, maximum 12 voices/layers and
  maximum 8 voices/layers. Lighter effects and 0.65-second release caps are
  separate opt-in switches. These options change the sound. Original patch
  restores the untouched parameter values. Caps affect new notes. Projects and
  scenes remember the profile separately from patch parameters.

Loaded SoundFonts now share immutable decoded bank data with independent export
voices, controllers and filters. Exporting another instrument no longer needs
another bank decode. Creation/destruction synchronization remains off the audio
thread. Native audio processing still performs no file I/O or blocking locks.

## Files

`%APPDATA%\Treezy Audio\G Boy Advance 2\Loop Scenes\*.gba2loop` contains
versioned JSON with metadata, explicit MIDI notes and stable synthesis parameter
IDs. Files are limited to 1 MiB and 4096 source notes; the library reads at most
1024 scenes. Writes use a temporary file and atomic replacement. The existing
`Loop Exports` folder holds persistent `.mid` and `.wav` handoff files.

## Validation status

Local checks: 618,193 SoundFont checks passed, including independent bank copies,
concurrent render/copy lifetimes, no additional decoding and allocation-free
processing. Scene JSON/file tests and Linux syntax checks also passed.

The native Windows x64 run [52130130270](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52130130270) passed at runtime source
`4d7934a2e6fb065000759d28c60fbb20df95f32b`:

- 10/10 Linux core suites and 13/13 Windows suites.
- 1,727 loop integration checks plus 82 new workflow checks: real controls,
  exact undo/redo, empty clips, stale edits, scenes, state reload and shared-bank
  exports. Native editor, scene and Performance screenshots were inspected.
- Pluginval strictness 10 and the separate official Steinberg validator:
  47 passed, 0 failed. Synthetic FL64-named host tests are not FL Studio itself.
- 14,327,808 float samples from 846 comparison scenes were **bit-identical** to
  the reference with Original settings. The matched callback measurements showed
  no meaningful Original-profile gain (synth +0.90% cost, SF2 -0.05% cost).
- Actual 0.19.3 → 0.23.0 installation, reinstall, standalone process launch and
  uninstall, including retained presets, banks, appearance, exports and scenes.

## Optional budget measurements

Native Windows Release, 48 kHz/256 frames, the same **24 requested held notes**,
32-voice Original limit, three passes; table values are median mean callback
microseconds. The optional profiles also enable lighter effects and shorter
releases. They change the sound and steal notes; this is not an audio-equivalent
optimization comparison. Each measured output was finite and audible.

| Fixture | Original | Maximum 12 | Maximum 8 | 8-voice cost reduction |
|---|---:|---:|---:|---:|
| Analog Soul Pad | 390.91 | 199.94 | 146.90 | 62.4% |
| Warm Tape Pad | 403.06 | 203.27 | 148.26 | 63.2% |
| Cinematic Strings | 235.75 | 121.87 | 94.97 | 59.7% |
| Dream Strings | 906.51 | 461.79 | 319.06 | 64.8% |
| Original mathematical SF2 fixture | 86.26 | 39.50 | 34.36 | 60.2% |

These runner measurements do not promise a universal 50% gain. A patch already
using eight voices can gain less; results vary with bank layers, effects, chord,
buffer, sample rate and computer. Reproduce with `GBA_BUILD_BENCHMARKS=ON` and
`gba2-profile-benchmark output.csv`. The benchmark fixtures are test data and
are not installed as instruments.

## Payload provenance

VST3 DLL SHA-256:
`d0527f183c8d4139abd8a23e50440c913d728472ecacad2146e558060219e4e5`

Standalone SHA-256:
`3f5fececa9b3003ca195a6fa2e82c358d00a2c24600f918e45eb2188d9d8fba3`

Final packaging uses these exact native-tested payloads, checks PE x64 and both
hashes, and refreshes the installed manuals without recompiling the instrument.
The final [packaging/lifecycle run 52132481619](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52132481619) passed from
packaging source `f218c1083571eaf3a3fe766cb8356ec276238395`. It confirmed the
native-tested payload hashes and PE x64, installed the current manual/release
notes, upgraded from 0.19.3, reinstalled, launched the standalone process, and
uninstalled while preserving presets, banks, appearance, exports and scenes.

Final setup SHA-256:
`058458d2e6560f7552fa958206c94ca18a5e06ad1216a14b206e659199d115ca`

Both installer and portable downloads were extracted locally, their ZIP CRCs
checked, and their instrument payloads compared byte-for-byte with the full
native-tested build. Final source-record changes affect documentation only.

The existing offline preset review pack supports level-matched A/B, ratings and
feedback import/export; SELECT → PERFORMANCE can open an extracted `Listen.html`.
**Human listening approval and resulting preset replacements remain pending.**
Numerical checks do not prove that all patches sound perceptually distinct.
Actual FL Studio 20.8.3 drag-and-drop, real audio hardware and native macOS builds
remain owner acceptance work. Binaries are unsigned; licensing was deferred by
the owner.
