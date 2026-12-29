# 0.28.2 — Persistent Loop Generator and MIDI clipboard

The Loop Generator stays open when you select another FL Studio instrument,
including when FL closes or recreates the main G Boy Advance 2 editor. The
browser retains its notes, scroll/zoom, controls, window size and playback.
Its theme no longer depends on the lifetime of the main editor. KEEP ON TOP
is enabled by default; disable it to let other windows cover the browser.

Close the Loop Generator with its own X to stop audition and hide the browser.
Reopening its cartridge restores the same browser. Removing the instrument
destroys its browser; separate instances have separate windows. A saved project
still restores playback stopped and does not automatically open any window.

## Copy notes to another instrument in FL Studio

1. In Loop Generator click **COPY MIDI**.
2. Select the destination instrument in FL Studio and open its **Piano Roll**.
3. Use **File → Paste from MIDI clipboard**, or **Ctrl+Shift+V**, then confirm
   FL's MIDI import options. Use an empty pattern if you want to retain its
   existing notes elsewhere.

The browser remains open during this handoff. MIDI data contains the current
edited/transposed/cropped/repeated notes and their durations/velocities. Copy
does not generate a new phrase, change the selected instrument, stop audition,
or start a WAV render. The persistent `.mid` file is also copied to the Windows
file clipboard, so Explorer folder paste remains available.

Ordinary **Channel Rack Ctrl+V / right-click Paste** uses FL Studio's internal
note clipboard, distinct from the Windows MIDI clipboard. This update does not
write that private clipboard. After importing into a Piano Roll, FL's own
Ctrl+A / Ctrl+C makes those notes available for Channel Rack paste. You can
also drag **MIDI TO INSTRUMENT** onto the destination Piano Roll. Dropping a MIDI
file on other FL targets can open import/create-channel options depending on
the target and FL version, so use the Piano Roll to retain the chosen instrument.

Image-Line documents the MIDI clipboard and file import workflows:

- [Piano Roll File menu](https://www.image-line.com/fl-studio-learning-content/fl-studio-online-manual/html/pianoroll_menu.htm)
- [MIDI import dialog](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/automation_midiimport.htm)

## Scope and validation

Windows x64 VST3 and standalone; no new audio parameters or host programs.
The 634 factory sounds, 19 categories, 50 skins, source phrases, synthesis,
SoundFonts and Custom Sounds batch import are retained.

Regression tests inspect both actual Windows clipboard payloads, compare the
MIDI bytes with the exported file, parse the MIDI, check Unicode file paths
and ensure invalid input retains the previous clipboard. UI tests cover
copy without rendering, all 50 independent browser themes, editor destruction
and recreation, two instances, explicit browser Close and instrument removal.
The separate VST3 host test exercises the compiled DLL's native cartridge button and
floating window across six editor attach/resize/hide/destroy/reopen cycles with
concurrent audio. An FL64-named test host covers JUCE's host detection only;
it is not FL Studio.

Automated validation passed **18 combined Windows / 15 core suites**, **9,339 JUCE integration checks**, pluginval strictness **10**, Steinberg **47/47**, and the **0.28.1 → 0.28.2** installer upgrade, reinstall, standalone launch and uninstall checks. The initial 16 Windows regression suites and the two corrected native-cartridge host tests together passed. Windows clipboard and persistent-browser checks passed, including the actual VST3 DLL under normal and FL64-named test hosts with concurrent audio. The FL64-named host is not FL Studio. [Machine-readable results](MIDI_HANDOFF_TEST_RESULTS.json).

Build logs and `release-verification.json` identify the tested runtime and
installer. Actual FL Studio 20.8.3 clipboard import/focus behavior requires
verification in that DAW; the Cloud build machine does not have it installed.

Close FL Studio and the standalone, extract the Windows installer ZIP and run
`G-Boy-Advance-2-Setup-x64.exe`. The installer updates the x64 VST3 and standalone
and retains user data. Open FL64.exe, rescan and create a new plugin instance.
Build from source with the commands in README. Distribution licensing and
code signing remain deferred; this is an unsigned prepared build.
