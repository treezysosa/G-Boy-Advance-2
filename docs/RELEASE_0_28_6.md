# 0.28.6 — Detroit reference melodies and composer feels

Open **Loop Generator > Source library > Detroit Hip Hop**. The folder retains
its six existing takes and adds the five supplied MIDI files:

| File | BPM | Inferred source key | Notes | Length |
| --- | --- | --- | --- | --- |
| Detroit 165 58 | 165 | C# minor | 34 | 4 bars |
| Detroit 165 60 | 165 | D minor | 31 | 4 bars |
| Detroit 167 | 167 | G# minor | 98 | 8 bars |
| Detroit 168 2 | 168 | E minor | 36 | 4 bars |
| Detroit 170 30 | 170 | G minor | 18 | 4 bars |

All **217 original notes**, timings, durations and velocities are retained.
Keys are inferred from the notes; the files contain no key-signature event.
The complete supplied files and hashes are documented in DETROIT_MIDI_SOURCES.json.
Single-click a reference to use the current loop key; double-click for its
original key. Manual BPM adopts the source BPM when selecting a reference.
Disable DAW TEMPO to hear that manual BPM; DAW synchronization keeps priority.
Disable FRESH VARIATIONS for the original notes. Enable it to develop the source
while retaining its chord voicings, held bass and closely rolled attacks.
Choose 4, 8 or 16 bars; shorter originals repeat to fill the selection.

Open **Offline composer > Detroit Hip Hop** and select a **DETROIT FEEL**:

- **Classic:** the previous Detroit composer rules and seeded note output.
- **Rolled Minor:** extended minor harmony, staggered attacks and held responses.
- **Octave Replies:** octave-layered roots, held chords and longer upper replies.
- **Pocket Stabs:** sustained openings followed by short offbeat chord stabs.

Random feel chooses from those four using the seed. Try **165–170 BPM** and your
preferred piano, bell, pad, SoundFont or Custom Sound. The composer creates new
local MIDI with recurring motifs and harmonic movement; it requires no API.
Explicit key/scale choices override the minor genre default. Density, complexity,
octave range, variation, seed locking, chord lock, note editing, undo, MIDI/WAV
export, scenes and project recall remain available. Partial variation/chord lock
retains a compatible current Detroit feel when Random is selected.

Existing saved notes are not regenerated on load. Choose Classic to use the
previous Detroit composition rules; future Random-feel generation includes the
new feels. Other named genres retain their previous rules. The library has
**170 selectable takes**, **5 compatibility records**, **21 genres** and
**11 Detroit takes**. No factory sound, parameter ID, skin, Custom Sounds recall
or MIDI handoff code is removed.

Validation is pending for this revision. Local coverage and Windows native
build/host, validator, installer and UI checks will be recorded after completion.
Actual FL Studio 20.8.3, audio-device behavior and human listening remain
user-side checks. No royalty-free claim is made for third-party source MIDI.

Close FL Studio and the standalone, extract the Windows x64 installer ZIP and
run G-Boy-Advance-2-Setup-x64.exe. The installer retains user libraries and updates
C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\.
Prepared builds are unsigned; distribution licensing remains deferred by the owner.
