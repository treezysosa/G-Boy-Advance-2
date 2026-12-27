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

Native Windows compilation, integration controls, validators, exact original
profile audio comparison, optional-profile measurements and installer lifecycle
are required before this is distributed as a tested binary. Results will be
recorded here after those jobs finish. A universal 50% CPU gain is not promised:
optional profiles reduce workload by changing voice/effect budgets, and results
vary by patch, bank, chord, buffer and computer.

The existing offline preset review pack supports level-matched A/B, ratings and
feedback import/export; SELECT → PERFORMANCE can open an extracted `Listen.html`.
**Human listening approval and resulting preset replacements remain pending.**
Numerical checks do not prove that all patches sound perceptually distinct.
Actual FL Studio 20.8.3 drag-and-drop, real audio hardware and native macOS builds
remain owner acceptance work. Binaries are unsigned; licensing was deferred by
the owner.
