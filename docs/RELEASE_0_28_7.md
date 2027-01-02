# 0.28.7 — Flint 170 BPM reference melodies and composer expansion

Open **Loop Generator > Source library > Detroit / Flint Bounce**. The folder
retains its ten existing takes and adds the five supplied MIDI files:

| File | BPM | Inferred source key | Notes | Length |
| --- | --- | --- | --- | --- |
| Flint 170 | 170 | D minor | 35 | 4 bars |
| Flint 170 2 | 170 | D minor | 39 | 4 bars |
| Flint 170 3 | 170 | C minor | 26 | 4 bars |
| Flint 170 4 | 170 | G minor | 30 | 4 bars |
| Flint 170 5 | 170 | F# minor | 43 | 4 bars |

All **173 original notes**, timings, durations and velocities are retained.
Keys are inferred from the notes; the files contain no key-signature event.
The complete supplied files and hashes are documented in FLINT_MIDI_SOURCES.json.
Single-click a reference to use the current loop key; double-click for its
original key. Manual BPM adopts 170 when selecting a supplied reference.
Disable DAW TEMPO to hear that manual BPM; DAW synchronization keeps priority.
Disable FRESH VARIATIONS for the original notes. Enable it to develop the source
while retaining its chord voicings and held bass. Choose 4, 8 or 16 bars; the
four-bar originals repeat to fill longer selections.

Open **Offline composer > Detroit / Flint Bounce** and select a **FLINT FEEL**.
The original **Classic Bounce, Hammer Keys, Bell Cuts and Minor Stabs** retain
their previous rules and explicit seeded note output. Four new feels add:

- **Pedal Keys:** sustained bass beds, minor/suspended voicings and repeated replies.
- **Octave Bounce:** octave-layered bass with dotted chord changes and short answers.
- **Suspended Replies:** held openings followed by suspended chord responses.
- **Bell Runs:** recurring rising/falling eighth-note figures over pedal harmony.

Try **170 BPM** with the new feels and your preferred piano, bell, pad, SoundFont
or Custom Sound. Melody octave range can move the replies higher or lower.
Random feel uses the seed and all eight choices. The composer creates new local
MIDI with recurring motifs and harmonic movement; it requires no API.
Explicit key/scale choices override the minor genre default. Density, complexity,
octave range, variation, seed locking, chord lock, note editing, undo, MIDI/WAV
export, scenes and project recall remain available. Partial variation/chord lock
retains a compatible current Flint feel when Random is selected. Changing away
from an extended Flint feel resets the selector to Random for the new genre.

Existing saved notes are not regenerated on load. Future Random Flint generation
includes the new feels; choose one of the original four to retain its previous
rules. Other named genres retain their previous rules. The library has
**175 selectable takes**, **5 compatibility records**, **21 genres** and
**15 Flint takes**. No factory sound, parameter ID, skin, Custom Sounds recall
or MIDI handoff code is removed. New composition runs on the control thread.

Windows validation passed **21/21 suites**, **31,255 JUCE integration checks**,
pluginval strictness **10**, Steinberg **47/47**, and the **0.28.6 → 0.28.7**
installer upgrade/reinstall/launch/uninstall checks. Source comparisons verified
unchanged DSP, factory presets, skins and Custom Sounds/SoundFont startup code,
and retained all 175 previous source records.

Expanded coverage passed **2,558,416 Flint composer checks** over **23,328 control
combinations**, eight reachable feels and 1,024 distinct seeds. **789 supplied-MIDI
integration checks** verified all 173 original notes, 185 exports, native UI feel
selection, genre switching, source selection, scenes/projects and audible synthesis.
All 15 Flint source takes produced factory piano and test-SoundFont audio and
stopped cleanly. Local comparisons retained previous seeded note/velocity output
for 1,008 Classic/other-genre requests and 2,304 explicit legacy-Flint requests.
Two separate hosts loaded the actual VST3 and passed 906/907 checks. Native
composer/source screenshots were inspected.
[Machine-readable results](FLINT_MIDI_TEST_RESULTS.json).

The FL64-named test host is not FL Studio.
Actual FL Studio 20.8.3, audio-device behavior and human listening remain
user-side checks. No royalty-free claim is made for third-party source MIDI.

Close FL Studio and the standalone, extract the Windows x64 installer ZIP and
run G-Boy-Advance-2-Setup-x64.exe. The installer retains user libraries and updates
C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\.
Prepared builds are unsigned; distribution licensing remains deferred by the owner.
