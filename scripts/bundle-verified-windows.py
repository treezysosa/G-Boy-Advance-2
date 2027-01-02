#!/usr/bin/env python3
"""Stage verified x64 downloads after the installer lifecycle succeeds."""
from pathlib import Path
import hashlib,json,os,re,shutil,struct,zipfile
ROOT=Path(__file__).resolve().parents[1]
DIST=ROOT/'dist'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def machine(p):
    data=p.read_bytes();assert data[:2]==b'MZ'
    at=struct.unpack_from('<I',data,60)[0]
    assert data[at:at+4]==b'PE\0\0' and struct.unpack_from('<H',data,at+4)[0]==0x8664
def main():
    version=re.search(r'project\(GBoyAdvance2\s+VERSION\s+(\d+\.\d+\.\d+)',(ROOT/'CMakeLists.txt').read_text())[1]
    portable=DIST/'G Boy Advance 2-x64'
    dll=portable/'G Boy Advance 2.vst3/Contents/x86_64-win/G Boy Advance 2.vst3'
    exe=portable/'G Boy Advance 2.exe'
    machine(dll);machine(exe)
    assert dll.read_bytes()==(ROOT/'build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/Contents/x86_64-win/G Boy Advance 2.vst3').read_bytes()
    assert exe.read_bytes()==(ROOT/'build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe').read_bytes()
    for z in DIST.glob('*.zip'):
        with zipfile.ZipFile(z) as f:assert f.testzip() is None
    setup=DIST/'G-Boy-Advance-2-Setup-x64.exe'
    record={'version':version,'sourceCommit':os.environ.get('GITHUB_SHA','local'),'vst3Sha256':sha(dll),'standaloneSha256':sha(exe),'setupSha256':sha(setup),'sourceZipSha256':sha(DIST/'G-Boy-Advance-2-Source.zip'),'architecture':'x64','installerLifecycle':'passed before this script'}
    record.update(runtimeCommit=os.environ.get('GBA_TESTED_RUNTIME_COMMIT',record['sourceCommit']),runtimeValidationRun=os.environ.get('GBA_RUNTIME_VALIDATION_RUN',os.environ.get('GITHUB_RUN_ID')),privateValidationRun=os.environ.get('GBA_PRIVATE_VALIDATION_RUN'),hostedValidationRun=os.environ.get('GBA_HOSTED_VALIDATION_RUN'))
    (DIST/'release-verification.json').write_text(json.dumps(record,indent=2)+'\n')
    stage=DIST/'Installer-x64';stage.mkdir(exist_ok=True)
    shutil.copy2(setup,stage/setup.name)
    guide="""G BOY ADVANCE 2 — Windows 64-bit

Close FL Studio and the standalone, extract this ZIP completely, then run
G-Boy-Advance-2-Setup-x64.exe. Use FL64.exe, rescan plugins and open a new instance.
The VST3 installs to C:\\Program Files\\Common Files\\VST3\\G Boy Advance 2.vst3\\.
Existing user presets, SoundFonts, Custom Sounds, loop scenes and exports are retained.

CUSTOM SOUNDS (MSE)
START > Custom Sounds > CHOOSE PLAYER DLL: select the matching exported Windows
x64 Maize player supplied with your library. Import or drop .mse instruments.
Use IMPORT MSE FILES to select several with Ctrl/Shift/Ctrl+A, or drop up to 512
MSE files together. One background batch copies them into your Custom Sounds
library, with progress and a failure summary. Your current instrument keeps
playing; select a copied bank and press LOAD when ready.
Files are copied privately into AppData/Treezy Audio/G Boy Advance 2/Custom Sounds.
Use LOAD, EDIT PLAYER and SAVE AS. No third-party player/bank is bundled.
See RELEASE_0_28_1.md and RELEASE_0_28_0.md. Back up this cache when moving saved projects.

LOCAL COMPOSITION
Open Loop Generator, choose Offline composer, pick a genre, key, scale and
4/8/16 bars, then press GENERATE NEW. Density, complexity, swing and melody/chord
parts apply on Generate. Click a piano key to generate in that tonic. Lock the
16-character seed to reproduce the same request. Unlocked Generate creates
fresh local note data with recurring motifs, chord-tone anchors and phrase cadences;
no API, internet, account, model or GPU is required.

Choose a factory preset or loaded SoundFont to play it. Edit notes, undo/redo
and save a scene. MIDI drag/copy is available without audio rendering.
PREPARE WAV requests audio; drag FL PLAYLIST when it is ready. The source-library
mode retains the existing 190 takes. FRESH VARIATIONS (on by default) develops new
MIDI on each Random/take request; disable it for original takes. Both modes have
the same 21 genres. Composer fills all 4/8/16 bars itself.

Drop one .mid/.midi directly onto the piano roll, elsewhere in the loop window or
main plugin. Both windows remain open. KEEP ON TOP keeps the loop window visible
while working in another app. The browser remains open if the host closes or
recreates the main plugin editor while you select another Channel Rack instrument.
Close the browser with its own X to stop audition; removing the plugin destroys it.

COPY MIDI now includes Standard MIDI File clipboard data. In FL Studio select
the destination instrument, open its Piano Roll and use File > Paste from MIDI
clipboard (Ctrl+Shift+V). Ordinary Channel Rack Ctrl+V uses FL's internal note
clipboard and is not provided. After import, FL's own Ctrl+A / Ctrl+C lets you
paste notes through the Channel Rack. Explorer folder paste of the .mid file
and MIDI TO INSTRUMENT drag-out remain available. See RELEASE_0_28_2.md.

MILWAUKEE
Choose Offline composer > Milwaukee Hip Hop. Select a feel directly or use Random for seeded
feels: Triplet Bounce, Clipped Keys, Bell Replies and Chord Pocket. Try 176-190 BPM
with a piano, bell or pluck from the instrument menu. Unlock seed for fresh phrases;
lock/copy the seed to recall this version's exact request. Existing saved notes
remain intact. The tempo hint never changes your DAW or manual BPM setting.

FLINT
Choose Offline composer > Detroit / Flint Bounce. FLINT FEEL offers Classic Bounce,
Hammer Keys, Bell Cuts and Minor Stabs, plus Pedal Keys, Octave Bounce, Suspended
Replies and Bell Runs. Try 170 BPM with the four new feels. Random uses the seed
and all eight choices. The previous four explicit feels retain their note output;
98 BPM remains useful with the older bounce feels. Source library > Detroit / Flint
Bounce has 15 takes, including five supplied 170 BPM MIDI references. Double-click
for original key; disable DAW TEMPO for source BPM and FRESH VARIATIONS for exact
notes. New variations preserve held bass and chord voicings. Saved notes remain
intact; scenes/projects retain the new feels. See RELEASE_0_28_7.md.

COMPOSER CONTROLS
Choose melody octaves and Variation %. Generate applies settings. Variation 0
retains compatible current music; 100 generates fresh phrases. Intermediate values
replace whole bars. Generate Melody + chords first, then enable LOCK CHORDS to
retain exact chord notes/timing/velocity while varying melody. Unlock before
changing key, scale or bars, or after manual MIDI edits. Composition
options are all visible together, including seed/chord locks on a smaller window. Save a scene or project
to retain both notes and variation context; a seed alone is insufficient for a
partially retained phrase. Classic Flint retains 0.27.0 rules; other named genres are unchanged.

PIANO ROLL
Draw: click empty space, drag for length. Select: move/resize; double-click empty
space to add. Erase: click/drag across notes; right-click also erases. Delete removes
a selected note. Each gesture is one Undo; Ctrl+Z / Ctrl+Y are supported.
TIME -/+ and PITCH -/+ zoom the view; FIT shows the whole region. Ctrl+wheel zooms
around the cursor, Shift+wheel scrolls time, and normal wheel scrolls pitches.
The larger multi-octave keyboard has Choose loop key and Play instrument modes.
Use the root menu to select the loop key while playing. On a smaller window,
the complete layout scales to fit. Keyboard, transport, MIDI and WAV controls stay
visible together; enlarge the window for a taller piano roll. Source lists and
the piano roll still scroll through data. See RELEASE_0_28_3.md.

DARK TRAP / SHUFFLE / CUSTOM STARTUP
The bank has 185 selectable takes, 5 compatibility records and 21 genres.
Source library > Dark Trap contains your five supplied references at 135/150/160
BPM. Double-click a take for its original key; disable DAW TEMPO to hear its manual
source BPM. FRESH VARIATIONS reshapes it; disable for the original notes. Offline
composer also offers Dark Trap. SHUFFLE NOTES keeps chords/held bass and rearranges
melody within each bar/register. Fresh instances recall the last Custom Sound
from its private cache; saved project sounds and explicit choices take priority.
Keep the complete Custom Sounds folder backed up. See RELEASE_0_28_4.md.


FLORIDA REFERENCES / COMPOSER
Source library > Florida Hip Hop adds five supplied 145 BPM references. Double-click
for original key; disable DAW TEMPO for source BPM and FRESH VARIATIONS for exact
notes. Florida has 13 takes. Offline composer > Florida Hip Hop offers Classic,
Suspended Keys, Rolled Ninths and Soul Voicings. Try 145 BPM; explicit scale/key
and chord/seed locks remain available. See RELEASE_0_28_5.md.


DETROIT REFERENCES / COMPOSER
Source library > Detroit Hip Hop adds five supplied 165-170 BPM references,
with original minor voicings, rolled attacks, octave layers and short stabs.
Detroit has 11 takes. Double-click for the original key; disable DAW TEMPO to use
source BPM and FRESH VARIATIONS for exact source notes. Offline composer > Detroit
Hip Hop offers Classic, Rolled Minor, Octave Replies and Pocket Stabs. Try 165-170
BPM. Key/scale, density, melody range, variation and chord/seed locks work as before.
Classic retains previous Detroit note output. See RELEASE_0_28_6.md.

WEST COAST REFERENCES / COMPOSER
Source library > West Coast Hip Hop has 13 takes, including five supplied 91-93
BPM references. Double-click for original key; disable DAW TEMPO for source BPM.
FRESH VARIATIONS off plays the library take. One 93 BPM reference has a documented
120-tick final-release trim to fit four bars; raw original MIDI is retained in the
source manifest. Offline composer > West Coast Hip Hop offers Classic, Minor
Sevenths, Held Ninths and Answer Keys. Try 91-93 BPM. Explicit scales, melody range,
variation, seed/chord locks and editing remain available. See RELEASE_0_28_8.md.

DARK TRAP EXPANSION / COMPOSER
Source library > Dark Trap has 10 takes, adding five supplied 160 BPM MIDI files.
Double-click for original inferred key; disable DAW TEMPO for source BPM.
FRESH VARIATIONS off plays the unchanged originals. The additional references have
long minor beds, low pedal bass and high replies; four/eight-bar sources repeat or
trim to the selected 4/8/16 bars. Offline composer > Dark Trap offers Classic,
Pedal Shadows, High Bell Runs and Suspended Answers. Try 160 BPM. Range, density,
variation and chord/seed locks remain available. See RELEASE_0_28_9.md.

For older PCs, try SELECT > PERFORMANCE and the optional 8/12-voice profiles.
Dense chords and layered SoundFonts still cost CPU during playback.

Woodwinds and its 20 factory presets are removed. Existing project sounds restore
under Saved Project. The bank has 634 sounds in 19 categories.

See RELEASE_0_27_2.md for controls and limits. Actual FL Studio/hardware handoff
and human listening remain owner checks. Binaries are unsigned; distribution
licensing remains deferred by the owner.
"""
    for folder in [stage,portable]:
        (folder/'INSTALL-WINDOWS.txt').write_text(guide,encoding='utf-8')
        shutil.copy2(DIST/'release-verification.json',folder/'release-verification.json')
    shutil.copy2(ROOT/'docs/RELEASE_0_27_2.md',stage/'RELEASE_0_27_2.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_0.md',stage/'RELEASE_0_28_0.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_1.md',stage/'RELEASE_0_28_1.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_2.md',stage/'RELEASE_0_28_2.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_3.md',stage/'RELEASE_0_28_3.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_4.md',stage/'RELEASE_0_28_4.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_5.md',stage/'RELEASE_0_28_5.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_6.md',stage/'RELEASE_0_28_6.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_7.md',stage/'RELEASE_0_28_7.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_8.md',stage/'RELEASE_0_28_8.md')
    shutil.copy2(ROOT/'docs/RELEASE_0_28_9.md',stage/'RELEASE_0_28_9.md')
    for folder in (stage,portable):shutil.copy2(ROOT/'docs/DARK_MIDI_TEST_RESULTS.json',folder/'DARK_MIDI_TEST_RESULTS.json')
    for folder in (stage,portable):shutil.copy2(ROOT/'docs/FLORIDA_MIDI_TEST_RESULTS.json',folder/'FLORIDA_MIDI_TEST_RESULTS.json')
    for folder in (stage,portable):shutil.copy2(ROOT/'docs/DETROIT_MIDI_TEST_RESULTS.json',folder/'DETROIT_MIDI_TEST_RESULTS.json')
    for folder in (stage,portable):shutil.copy2(ROOT/'docs/FLINT_MIDI_TEST_RESULTS.json',folder/'FLINT_MIDI_TEST_RESULTS.json')
    for folder in (stage,portable):shutil.copy2(ROOT/'docs/WEST_COAST_MIDI_TEST_RESULTS.json',folder/'WEST_COAST_MIDI_TEST_RESULTS.json')
    for folder in (stage,portable):shutil.copy2(ROOT/'docs/DARK_EXPANSION_MIDI_TEST_RESULTS.json',folder/'DARK_EXPANSION_MIDI_TEST_RESULTS.json')
    shutil.copy2(ROOT/'docs/COMPACT_LOOP_TEST_RESULTS.json',stage/'COMPACT_LOOP_TEST_RESULTS.json')
    shutil.copy2(ROOT/'docs/MIDI_HANDOFF_TEST_RESULTS.json',stage/'MIDI_HANDOFF_TEST_RESULTS.json')
    shutil.copy2(ROOT/'docs/CUSTOM_SOUNDS_TEST_RESULTS.json',stage/'CUSTOM_SOUNDS_TEST_RESULTS.json')
    shutil.copy2(ROOT/'docs/MSE_BATCH_TEST_RESULTS.json',stage/'MSE_BATCH_TEST_RESULTS.json')
    sums='\n'.join(record[k]+'  '+name for k,name in [('setupSha256',setup.name),('vst3Sha256','G Boy Advance 2.vst3 DLL'),('standaloneSha256','G Boy Advance 2.exe'),('sourceZipSha256','G-Boy-Advance-2-Source.zip')])+'\n'
    (stage/'SHA256SUMS.txt').write_text(sums)
    print(json.dumps(record,indent=2))
if __name__=='__main__':main()
