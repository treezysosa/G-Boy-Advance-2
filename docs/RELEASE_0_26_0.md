# 0.26.0 — Piano-roll editing and larger keyboard

## Direct MIDI drops

The piano roll itself accepts **one `.mid` or `.midi` file**. Hover shows a drop
hint inside the grid; dropping uses the same bounded importer as LOAD MIDI.
Notes become editable and use the current factory sound or loaded SoundFont.
The main plugin and Loop Generator stay open. Import stops loop audition; PLAY
starts it again. Invalid files retain the previous notes and zoom. Main-window
and other Loop Generator drop areas remain available.

DAW drags must provide a real MIDI file. FL Studio's `.fsc` score/clipboard data
needs exporting as MIDI first. Actual FL Studio 20.8.3 drag handoff remains an
owner acceptance check; the host still controls its own plugin editor lifetime.

## Draw, select and erase

- **Draw:** click empty grid space to add a note. Drag horizontally before
  release to set its length. The adjacent length menu sets the click default.
- **Select:** click a note to select it; drag to move it, or drag its right edge
  to resize. Double-click empty space to add. Existing notes remain movable in
  Draw mode too.
- **Erase:** click or drag across notes. Right-click erases in any tool.
  Delete/Backspace and DELETE NOTE remove the selected note.
- Grid snap applies to drawing and dragging. START, LENGTH, MIDI NOTE and VELOCITY
  fields edit the selected note. Up/Down moves its pitch by a semitone.
- A complete gesture commits **one Undo entry** on release, including an erase
  stroke across several notes. Ctrl/Cmd+Z and Ctrl/Cmd+Y (or Shift+Z) undo/redo.
  Empty loops remain editable; Undo can restore erased notes.

The roll shows the actual 4/8/16-bar performed region, with bar/beat lines,
semitone lanes and pitch labels. Notes repeated from a shorter source become
independent timeline notes on the first edit: editing bar 13 does not also edit
bar 5. The original bank remains unchanged and Undo restores the earlier source,
root and region length. Manual edits detach a source variation's link so the
key selector transposes its edited notes instead of requesting a fresh take.
Offline composer's explicit GENERATE NEW workflow remains available.

Edits publish prepared note data on the control thread. If another source is
loaded during a gesture, that stale gesture is rejected. Committing an edit
restarts an active loop audition safely; it does not promise seamless live
playhead continuation. Project and scene state retain the actual edited notes.

## Zoom and navigation

**TIME -/+** changes horizontal zoom from the full region up to 64x. **PITCH -/+**
changes semitone row size. **FIT** returns to the full timeline and note range.
Horizontal and vertical scrollbars pan the zoomed grid. Ctrl/Cmd+mouse wheel
zooms time around the cursor; Shift+wheel scrolls time; normal wheel scrolls
pitches. Zoom/scroll affect the view only, with no MIDI, audio or history changes.
Clicking the pitch strip auditions that pitch through the selected instrument.

The edit budget is 4096 notes across the performed region. Very short, densely
repeated imports can exceed this; shorten the region or import a longer MIDI
clip before editing. MIDI export retains its existing 16384-note output budget.

## Larger keyboard

The lower keyboard is **116 pixels tall**, spans multiple octaves with scroll
buttons, and reuses the main instrument's bevelled key rendering.

**Choose loop key** preserves the previous key-selection behavior: clicking any
octave selects its tonic, generating in composer mode or transposing imported /
edited MIDI. **Play instrument** plays ordinary MIDI notes through the selected
synth or SoundFont without regenerating the loop. The root menu remains available
while playing. Switching mode releases only keys owned by this keyboard.
Keyboard mode saves in projects/scenes; older files default to key selection.

The default window is larger and resizes to the available display. A scrollable
browser keeps the full keyboard, transport and export controls reachable on
smaller windows. The main plugin window layout is unchanged.

## Compatibility and validation

654 factory sounds, 50 skins, all 20 loop genres, 64 sound parameter IDs and 754
host program slots remain. Offline composition, source variations, MIDI/WAV
handoff, user presets and SoundFont support are retained. Windows releases remain
x64 only. No generation, file I/O, allocation or locking is added to the audio
callback by the editing UI.

An optional MIDI `rootReference` records the pitch frame of a performed edit, so
editing after transposition and then returning to the earlier key keeps the
expected register. Projects/scenes without it use the previous transposition
behavior. Notes and metadata are serialized without embedding audio. A newly
edited region can change repeat-boundary articulation; Undo restores the source.

Local checks pass **213,028 performed-region assertions** over all 5,760
take/key/length combinations, including actual Player MIDI equivalence, cropped
notes, independent repeats, imported meter, empty loops, bounded expansion and
pitch-frame changes. The same checks pass AddressSanitizer / UndefinedBehaviorSanitizer
(unsupported LeakSanitizer disabled). The existing **633,182 playback checks**
also pass. Native UI gesture code passes the local compile check.

The final Visual Studio 2022 x64 build passed all **15 Windows / 12 core suites**.
There are **88 native piano-roll checks** within **8,780 JUCE integration
assertions**. Direct drops (including Unicode filenames and invalid-file
retention), drawing, length/move/velocity edits, erase strokes with grouped
undo, independent repeated bars, empty regions, stale gestures, view-only
zoom/pan, transposed edits, project/scenes, MIDI/WAV exports and the larger
synth/SoundFont keyboard passed. Native normal, zoomed and compact-window
screenshots were inspected. All existing 602 composer integration checks passed.

The actual VST3 passed **pluginval strictness 10** and **Steinberg 47/47**.
The installer passed a pinned 0.19.3 upgrade, same-version reinstall, installed
diagnostics, three-second standalone launch and uninstall with user data retained.
Standalone audio-device and actual FL Studio 20.8.3 file-drag/wrapper behavior
still require the owner's computer. The FL64-named automated host is a test
host, not FL Studio.

Reference comparison covers **846 scenes / 14,327,808 finite float samples**, all
bit-identical to the pinned comparison runtime. Matched synthetic callback
measurements varied by about -1.62% for synth and -0.12% for SoundFont cost
reduction on this runner; these do not establish a performance improvement.
The piano-roll cache and note preparation run on the UI/control side; no new
DSP processing is introduced by the editor.

[Successful Windows/core workflow](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52212236563).
Tested runtime commit: `ec7ac3ddec0013f68f5087d024fd8122e9160a46`.
The final source snapshot changes only README and these validation notes.

| Tested payload | SHA-256 |
| --- | --- |
| Setup executable | `7c10f806a9badfac0c8fd3bcfeb014a30facf2bae35c7d04198d876f0ddc5899` |
| Native VST3 DLL | `751f58f39e38c2e5913095008ad4fa90117240cd395df47b1bd1ac1042b61eed` |
| Standalone executable | `2f870207eb1d4d678c70a771a7214c2d74aa8bd6cb9d7ab8476a1d87f1bae79e` |

Native and portable payload bytes match these tested hashes; PE headers confirm
AMD64 and module metadata reports 0.26.0. Download archives pass ZIP CRC checks.
The separate versioned source ZIP contains all 240 repository files, including
the final validation documentation. The CI record's `sourceZipSha256` identifies
the earlier CI source archive, before this documentation-only update. Prepared
installer/portable ZIPs include the final notes without changing runtime bytes.

Human listening, real DAW/device handoff, native macOS builds, signing and the
owner's distribution licensing decision remain pending. No general percentage
CPU improvement is claimed by this editor update.

## Build and installation

Source branch: `feature/piano-roll-0260`. Use Visual Studio 2022 C++, a Windows
SDK, CMake 3.24+, Git and pinned JUCE 8.0.6. README.md has offline configuration
and packaging options. Build/test with:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1
```

Outputs: `build/GBoyAdvance2_artefacts/Release/VST3/G Boy Advance 2.vst3/` and
`build/GBoyAdvance2_artefacts/Release/Standalone/G Boy Advance 2.exe`.

Close FL Studio/standalone, extract the installer ZIP and run
`G-Boy-Advance-2-Setup-x64.exe`. Open FL64.exe, rescan and use a new instance. The
complete bundle installs to `C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\`.
User presets, SoundFonts and Loop Scenes remain under
`%APPDATA%\Treezy Audio\G Boy Advance 2\`; back up this folder with projects.
