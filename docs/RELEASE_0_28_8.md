# 0.28.8 — West Coast reference melodies and composer feels

Open **Loop Generator > Source library > West Coast Hip Hop**. The folder retains
its eight existing takes and adds the five supplied MIDI files:

| File | BPM | Inferred source key | Notes |
| --- | --- | --- | --- |
| West Coast 91 | 91 | F# minor | 30 |
| West Coast 91 2 | 91 | F minor | 29 |
| West Coast 92 2 | 92 | C minor | 32 |
| West Coast 93 | 93 | E minor | 44 |
| West Coast 93 10 | 93 | Bb minor, chromatic approach | 33 |

All **168 original notes** and the complete raw MIDI files are documented in
WEST_COAST_MIDI_SOURCES.json. Keys are inferred; no file contains a key-signature
event. The Bb minor example mixes natural-minor harmony with an A-natural approach;
that intentional chromatic pitch remains in the source and its variations.

**Loop alignment:** West Coast 93 10 ends at tick 15480, 120 ticks after four bars.
Only its final note release is shortened from 1920 to 1800 ticks in the library
take. Every onset, pitch, velocity and other duration remains unchanged. The raw
original SMF and full original notes are retained in the manifest. Other files
are unchanged. Four-bar takes repeat cleanly for 8/16-bar playback.

Single-click a take to use the current loop key; double-click for its inferred
original key. Selecting a supplied reference adopts its manual source BPM.
Disable DAW TEMPO to hear it; host synchronization keeps priority. Disable FRESH
VARIATIONS to hear the library take, or enable it to develop the upper replies
while retaining held bass/chord voicings and intentional chromatic source tones.

Open **Offline composer > West Coast Hip Hop** and select a **WEST COAST FEEL**:

- **Classic:** previous West Coast rules and explicit seeded note output.
- **Minor Sevenths:** offbeat seventh-chord movement and spaced melodic answers.
- **Held Ninths:** extended ninth voicings, long holds and sustained replies.
- **Answer Keys:** minor/ninth chord responses with recurring upper-note figures.

Try **91–93 BPM** and your preferred piano, keys, pad, SoundFont or Custom Sound.
The composer creates new local MIDI; no API is required. Explicit key/scale,
density, complexity, melody range, variation, seed/chord locks, editing, undo,
MIDI/WAV export, scenes and project recall remain available. Random chooses one
of the four feels using the seed. Partial variation/chord lock retains a compatible
current feel when Random is selected. Saved notes are not regenerated on load.
Choose Classic for previous West Coast rules; other named genres are unchanged.

The bank has **180 selectable takes**, **5 compatibility records**, **185 retained
takes**, **21 genres** and **13 West Coast takes**. Factory sounds, parameter IDs,
skins, Custom Sounds recall and working MIDI handoff are retained.

Validation is pending for this revision. Local and Windows native results will
be recorded after build, test, validator, UI and installer checks complete.
Actual FL Studio 20.8.3, audio-device behavior and human listening remain user-side
checks. No royalty-free claim is made for third-party source MIDI.

Close FL Studio and the standalone, extract the Windows x64 installer ZIP and run
G-Boy-Advance-2-Setup-x64.exe. The installer updates
C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\ and retains user libraries.
Prepared builds are unsigned; distribution licensing remains deferred by the owner.
