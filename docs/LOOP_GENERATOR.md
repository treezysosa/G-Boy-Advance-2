> 0.28.9: Dark Trap adds five supplied 160 BPM references and Classic, Pedal Shadows, High Bell Runs and Suspended Answers in Offline composer. [Current guide](RELEASE_0_28_9.md).

> 0.28.8: West Coast Hip Hop adds five supplied 91–93 BPM references and Classic, Minor Sevenths, Held Ninths and Answer Keys in Offline composer. [Current guide](RELEASE_0_28_8.md).

> 0.28.7: Detroit / Flint Bounce adds five supplied 170 BPM references and Pedal Keys, Octave Bounce, Suspended Replies and Bell Runs in Offline composer. [Current guide](RELEASE_0_28_7.md).

> 0.28.6: Detroit Hip Hop adds five supplied 165–170 BPM references and Classic, Rolled Minor, Octave Replies and Pocket Stabs in Offline composer. [Current guide](RELEASE_0_28_6.md).

> 0.28.5: Florida Hip Hop adds five supplied 145 BPM references and Classic, Suspended Keys, Rolled Ninths and Soul Voicings in Offline composer. [Current guide](RELEASE_0_28_5.md).

> 0.28.4: Dark Trap adds the five supplied MIDI references and a new composer genre; SHUFFLE NOTES protects chords/bass; fresh instances recall the last Custom Sound. [Current instructions](RELEASE_0_28_4.md).

> 0.28.3: Loop Generator uses a compact 1040 × 640 layout. All main controls and composer options fit without scrolling; smaller windows scale to fit. Lists and the piano roll still scroll through data. [Current guide](RELEASE_0_28_3.md).

> 0.28.2: The floating browser survives main-editor closure/recreation. COPY MIDI supports FL Piano Roll **File → Paste from MIDI clipboard (Ctrl+Shift+V)**. Channel Rack ordinary Ctrl+V remains FL-internal. [Handoff instructions](RELEASE_0_28_2.md).

> 0.27.1: Choose Offline composer → Detroit / Flint Bounce and select a FLINT FEEL: Classic Bounce, Hammer Keys, Bell Cuts or Minor Stabs. Try 98 BPM. [Current guide](RELEASE_0_27_1.md).

> 0.27.0: Offline composer adds direct Milwaukee feel selection, melody octave range, Variation % and LOCK CHORDS. Generate Melody + chords first, then lock chords and reroll the melody. Scroll the composition column for the lower controls. [Current guide](RELEASE_0_27_0.md).

> 0.26.1: Milwaukee Hip Hop in Offline composer includes Triplet Bounce, Clipped Keys, Bell Replies and Chord Pocket. Seed selects the feel; the generated name identifies it. Try 176–190 BPM without changing your DAW tempo automatically. [Current guide](RELEASE_0_26_1.md).

# 0.26.0 piano-roll update

Drop one MIDI file directly on the grid. Draw / Select / Erase add and remove
notes with grouped undo; time/pitch zoom, scrollbars and Fit navigate the roll.
A larger multi-octave keyboard offers key selection and ordinary instrument
playing. Smaller windows scroll to reveal every control.
[Current controls, limits and validation](RELEASE_0_26_0.md).

# 0.25.0 update

Drop one `.mid`/`.midi` onto the main plugin or Loop Generator. Windows stay open;
KEEP ON TOP is enabled by default and can be turned off. Source library defaults
to FRESH VARIATIONS on each explicit take/random/genre/key request; disable it
for original takes. The same 20 genres work in Offline composer, which now uses
recurring motifs, planned chords, smoother voicings and tonic endings.
[Current controls and validation](RELEASE_0_25_0.md). Earlier sections below
describe the original source-library workflow and historical releases.

> 0.24.0 adds **Offline composer** and GENERATE NEW: local genre/scale-based melodies and chords, complete 4/8/16-bar composition, reproducible seeds, editing and exports. The source-library mode remains available. [Controls and limits](RELEASE_0_24_0.md).

> 0.23.1 adds **Detroit / Flint Bounce**: ten original phrases, with C minor / 150 BPM source timing and editable MIDI. There are now 155 selectable takes across 20 styles (160 retained records). [Release notes](RELEASE_0_23_1.md).

> Earlier MIDI workflow: [0.23.0 controls](RELEASE_0_23_0.md). WAV is rendered only on request. MIDI drag/copy is independent. Existing notes can be edited with undo/redo, and complete loop scenes can be saved/search/favorited.

# Loop Generator — 0.24.0

Click the Loop Generator cartridge beside the volume knob, opposite ROM Hacks,
or press F4. It opens a separate resizable window. Closing that browser stops
audition. Closing the main plugin editor leaves the floating browser open and
audition running; removing the instrument closes it. The main keyboard continues
to play the selected sound.

## Compose new MIDI offline

Choose **Offline composer** in the top mode selector. Pick a genre, scale,
Melody + chords / Melody only / Chords only, density, complexity and swing.
Press **GENERATE NEW**. Clicking a piano key creates a fresh composition in that
tonic. Changing the bar selector in composer mode creates the full 4/8/16 bars
in 4/4. Genre default chooses major/minor; eight explicit scales are available.
Lock the displayed seed to reproduce the same request in this engine version.

The composer creates new note data locally. It uses your selected synth preset
or loaded SoundFont, needs no API/internet/model/GPU, and runs outside audio
processing. Edit the result, undo/redo a generation including its key and length,
save a scene, or use the existing MIDI/WAV export controls. Unlocked generation
checks recent pitch/timing fingerprints; highly constrained settings have fewer
variations. Musical usefulness and perceptual uniqueness still need listening.

Choose **Source library** to browse the retained factory phrases. Importing a
MIDI file returns to source/custom editing mode. Source playback can crop/repeat
existing material; composer mode develops its requested length.

## Import and edit MIDI

Drop a `.mid` or `.midi` file anywhere in the loop window, or click LOAD MIDI.
Select 4, 8 or 16 bars and press PLAY LOOP. Short sources repeat; long sources
are cropped to the selected length. The source's time signature is preserved.
Imported note positions, durations and velocities are retained; tracks merge
into the one instrument selected for playback. The first tempo, time signature
and key signature are read. Controller/program automation is not imported.

SHUFFLE NOTES permutes only pitches already present among the existing note
positions, preserving timing, duration and velocity. SHUFFLE CHORDS moves
simultaneous-note groups among existing onset positions; notes extending past
the source end are trimmed. These operations also work on an editable copy of a
factory take. They rearrange existing material and do not compose new pitches.
A single repeated pitch or single chord cannot provide a varied rearrangement.

USE IMPORTED returns to the last editable source. Choosing a factory take
selects its immutable original. Reimport an external MIDI file to restore its
original notes. Clicking the piano when imported MIDI is selected transposes
that source; when a factory source is selected it chooses another take in the
clicked key. Files without a key signature show a relative MIDI SHIFT.

Accepted input is standard format-0/1 musical-PPQ MIDI, at most 4 MiB, 4096
note-ons and 1024 quarter notes. SMPTE/format-2 files, incomplete note pairs and
unsupported meters are rejected. Imported/edited notes and metadata are embedded
in DAW project state, so the original MIDI file is not needed for project reload.

## Choose the sound and tempo

The instrument dropdown selects factory/user synth presets or an instrument
from the currently loaded SoundFont. It changes the sound used by both the loop
and the main keyboard. Chords use that instrument's current voice limit and
mono/poly behavior. Preset changes, volume and global synthesis/effects apply
to audition. Release and effect tails can remain after Stop.

DAW TEMPO follows the host BPM when available; otherwise the manual 40–240 BPM
slider applies. Audition is free-running, without host transport/seek alignment.
Loop notes use MIDI channel 16; channels 1–15 can be used for independent live
playing. Press PLAY LOOP / STOP LOOP, STOP or Space to control audition.

## Transfer to a DAW

MIDI prepares independently. PREPARE WAV requests a low-priority worker render
using a snapshot of the selected notes, tempo, meter, instrument and settings. The status line shows
preparation and readiness. Brief action messages clear after a few seconds.

- Drag FL PLAYLIST / DRAG into the FL Studio Playlist to drop the rendered WAV.
  Hold Alt/Option during the drag for MIDI instead.
- Drag MIDI TO INSTRUMENT onto the target Piano Roll to use another instrument.
- COPY MIDI publishes Standard MIDI File data and a Windows file clipboard
  entry. Open the destination instrument's Piano Roll and use File → Paste from
  MIDI clipboard (Ctrl+Shift+V). Ordinary Channel Rack Ctrl+V uses FL's separate
  internal clipboard and is not provided. Explorer can still paste the .mid file
  into a folder. Other source-build platforms copy the path; use MIDI drag there.
- SAVE MIDI opens a file dialog for a standard channel-1 MIDI note file, including
  tempo and meter. It has no patch audio or program changes.
- EXPORTS FOLDER opens the persistent export directory.

Playlist handoff uses dragging, not one-click timeline insertion. Actual host
file-drop behavior still requires owner verification in the target DAW.

Windows exports live at
`%APPDATA%\Treezy Audio\G Boy Advance 2\Loop Exports\`.
They are deliberately retained after plugin shutdown and uninstall because a
DAW project may reference the WAV. Users manage this folder's disk usage.

Audio is stereo 24-bit WAV at the current supported 44.1–96 kHz rate, with fixed
DSP latency compensated. Exports contain the selected loop duration, up to
180 seconds and 16384 repeated notes; they do not append effect tails. The
renderer captures loop notes and preset settings, without live keyboard or
controller gestures. SoundFont rendering reuses loaded bank data; project/scene reload requires its cache;
rights to export/share a user-loaded bank depend on its licence.

## Factory source library

There are 155 selectable original Sound-created eight-bar performances across
20 styles: Hip Hop, Detroit Hip Hop, Milwaukee Hip Hop, Atlanta Trap, Trap,
West Coast Hip Hop, Florida Hip Hop, Pop, Funk, Disco, Country, Rock, Indie Rock,
City Pop, Soul, 70s Soul, Boom Bap, Ohio / Midwest Bounce, Complex Keys & Chords, and Detroit / Flint Bounce.
The eight new Complex Keys & Chords takes contain observed melody and changing
polyphonic harmony. Development-only Basic Pitch analysis transcribed that
original Sound piano performance; no model or Python runtime is bundled.

RANDOM MELODY, or Enter, chooses an unused take and starts playback. Random
keeps separate histories for each style and All Styles, visits every available
take before repeating a cycle, and avoids an immediate repeat across cycles.
Manual selection counts as used. Key/length changes and browser reopening do
not clear that history. Projects save the history and restore playback stopped.
A new independent plugin instance starts its own history.

Five older near-duplicate takes remain available to saved projects but are
excluded from the browser and Random. All 150 prior source records, indices and
note transcriptions are unchanged; the retained archive now has 160 records.
Duplicate checks ignore velocity and pitch transposition and compare four- and
eight-bar rhythm/pitch sequences. They do not establish perceptual uniqueness.

Source library mode uses a finite bank: four bars crops a source, eight plays
it once and sixteen repeats it. Offline composer is the separate mode for new
note sequences. Both modes use the selected synth/SoundFont for audio and work
offline; source audio recordings are not installed.

## Source and validation

`docs/LOOP_SOURCES.json` records source WAV/model/transcription hashes, section
boundaries, note counts and numerical checks. Original WAV/continuation pairs
remain private and are not runtime dependencies. The monophonic transcription
tool needs NumPy/SciPy during development; the new polyphonic analysis also
uses Basic Pitch's ONNX model. Building/running the plugin needs neither Python
nor Sound. No transcription tool fills missing notes.

`Source/loops/loop-bank.json` is the canonical structured transcription file;
`compile-loop-bank.py` generates its header and `check-loop-bank.py` checks
provenance and phrase diversity. Keep old source IDs/transcriptions immutable;
assign a new ID when adding a different performance.

The playback suite covers all 160 sources, 4/8/16 bars, twelve roots, three sample
rates, multiple tempos, partition invariance, note release and bounded,
allocation-free processing. Editable-source ownership is tested concurrently
with playback. Native checks cover MIDI parsing/state, rendered WAV/MIDI,
Windows file copying, synth/SF2 playback, instrument selection and all 50 skins.
See [the 0.22.0 release record](RELEASE_0_22_0.md) for executed build results.
Human listening, physical devices, owner DAW acceptance and Mac compilation are
separate checks. The existing 64 parameter IDs, 754 program slots and 654 factory
patches remain stable. Licensing/signing decisions remain deferred by the owner.
