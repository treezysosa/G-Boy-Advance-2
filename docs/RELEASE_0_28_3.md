# 0.28.3 — Compact Loop Generator

Loop Generator now opens with a **1040 × 640** control surface. Composer
options sit beside the piano roll; the keyboard, playback, MIDI copy/drag and
WAV export controls remain visible below. The browser no longer has a whole-UI
scrollbar. All composer settings, including seed and chord locks, fit together.

The initial window fits the display's usable area with room for the Windows
title bar and taskbar. Smaller windows scale the complete layout down uniformly.
Larger windows give the piano roll and keyboard more space. At a normal desktop
size, you can resize down to about 832 × 512; the limit adapts on smaller displays.
Hover a help or status message to read its full text.

The source list still scrolls through its takes. The piano roll retains its own
time/pitch scrolling and zoom for navigating note data. Those do not hide the
browser's controls. Saved loop scenes use their existing browser.

The floating browser still stays open when the main plugin editor closes or
FL Studio switches instruments. COPY MIDI retains the Windows MIDI clipboard
workflow: destination Piano Roll → File → Paste from MIDI clipboard
(Ctrl+Shift+V). Ordinary Channel Rack Ctrl+V uses FL's internal clipboard.

This is a UI layout update. Synthesis, factory patches, SoundFont/Custom Sounds
playback, MIDI composition, parameter IDs and host programs are retained.
Resizing does not regenerate or edit a melody. No CPU percentage claim is made.

Responsive UI checks cover source/composer modes at 1040×640, 1000×600,
832×512, 760×480, 1280×720 and 1440×900. They check control visibility,
overlap, transformed click targets, composer scrollbars and unchanged notes.
The existing integration suite also exercises MIDI import/edit/export, audio,
clipboard, all 50 skins, browser lifetime and state. Separate hosts load the
compiled VST3 with concurrent audio. An FL64-named host tests JUCE host detection;
it is not FL Studio. Actual FL Studio 20.8.3 and physical display/DPI behavior
remain owner verification tasks.

Automated Windows validation passed **3 UI / native-host suites**, **28,039 integration checks**, pluginval strictness **10**, Steinberg **47/47**, and the **0.28.2 → 0.28.3** installer upgrade/reinstall/launch/uninstall checks. The CI source comparison verified that only the two intended UI headers changed under Source/Presets; the sound engine and preset data were retained. [Machine-readable results](COMPACT_LOOP_TEST_RESULTS.json).

Close FL Studio and the standalone, extract the Windows x64 installer ZIP and
run `G-Boy-Advance-2-Setup-x64.exe`. The installer retains user libraries and
updates the VST3 under `C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3\`.
Reopen FL64.exe and create a new plugin instance. Binaries are an unsigned
prepared build; distribution licensing remains deferred by the owner.
