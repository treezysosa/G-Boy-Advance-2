# 0.28.4 — Dark Trap, musical shuffle and Custom Sounds recall

**Source library > Dark Trap** contains the five supplied MIDI files, retaining
all 259 notes, their original velocities, sustained bass/chords and source length.
They use F minor at 135/150/160 BPM, E-flat minor at 150 BPM and C minor at 160 BPM.
Keys were inferred from the note/bass content; no key-signature event is present.
The original sources are documented losslessly in USER_MIDI_SOURCES.json.

Choose a take to use the current loop key, or double-click it for the original
source key. The manual tempo adopts that take's 135, 150 or 160 BPM when selected.
DAW TEMPO still takes priority when enabled. Turn it off to hear source BPM.
FRESH VARIATIONS develops the supplied motif and preserves held harmony/bass;
turn it off for the exact source take. Four-bar sources repeat correctly at 8/16
bars. All five work in 12 keys and 4/8/16-bar output regions.

**Offline composer > Dark Trap** adds minor-key repeated figures, straight or
triplet cells and two-bar pedal harmony. Set the key/scale and manual BPM, choose
melody/chords and generate. Its existing density, complexity, seed, variation,
chord locks and octave controls remain available. Source library uses the actual
supplied notes; composer creates new local MIDI. There are 160 selectable takes,
5 retained compatibility takes and 21 genres; earlier takes/genre indexes remain.

**SHUFFLE NOTES** moves existing single melody pitches within each bar and octave.
It preserves simultaneous chords, long/low bass, opening/final notes, rhythm,
duration and velocity. It avoids adding same-key overlaps, and guarantees an
actual pitch change when movable material exists. A chord-only or single-pitch
clip reports that no melody can move; use SHUFFLE CHORDS for whole chord groups.
Shuffle remains undoable and persists in projects/scenes.

**Custom Sounds** now remembers the most recently active custom instrument,
opaque player state and output settings for fresh plugin/standalone instances.
It reuses the private cached player/bank and scans the saved preset list. After
updating, load a Custom Sound once to establish this startup selection (or reopen
a project already using one). Changes
are saved in the background; normal shutdown flushes the latest active state.
Saved project/scene sound settings and explicit instrument selections take
priority over late startup recall. A recalled Custom Sound takes precedence over
SoundFont startup recall. Missing cached player/bank files produce a visible
error; restore/reimport the matching assets. No third-party instrument is bundled.

Custom presets: %APPDATA%\Treezy Audio\G Boy Advance 2\Custom Sounds\Presets
Startup reference: the same Custom Sounds folder's library.json.
Back up the entire Custom Sounds folder when moving to another computer.

Validation is pending for this source candidate. New tests compare every
supplied MIDI note against production import/export, exercise key/tempo/length,
shuffle protection/diversity/undo, and fresh-instance recall using an original
legacy-ABI test player. This fixture does not validate every vendor Maize bank.
The normal full Windows suites, pluginval and Steinberg checks are required.
Actual FL Studio 20.8.3 and human listening remain owner-side checks.

Close FL Studio and the standalone, extract the Windows x64 installer ZIP, run
G-Boy-Advance-2-Setup-x64.exe, then reopen FL64.exe with a fresh plugin instance.
The installer retains existing user libraries and replaces the standard x64 VST3.
Prepared builds are unsigned; distribution licensing remains deferred by the owner.
