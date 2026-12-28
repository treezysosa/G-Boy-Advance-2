# 0.28.0 — Custom Sounds (Windows x64)

Adds a **Custom Sounds** folder to START's preset browser for instruments played by a user-supplied, compatible exported Maize x64 player. The original DLL filename and its adjacent `.instruments` directory are preserved. This is standard player hosting; it does not decode, convert or alter the protection of MSE files.

## Use

1. Open **START → Custom Sounds → CHOOSE PLAYER DLL** and choose the matching exported Windows x64 player (for example, the player supplied with your library). The Maize authoring installer is not a playback DLL.
2. Click **IMPORT MSE**, or drop `.mse` files onto the main window or this browser. A player DLL and up to 31 banks can be dropped together; choose only one DLL at a time. Imports copy the original files into application data.
3. Select a custom instrument and click **LOAD** or **A PREVIEW**. MIDI, the keyboard and the Loop Generator use the selected sound. **EDIT PLAYER** opens its native instrument controls. SELECT provides the PLAYER, OUTPUT & VOICES, EFFECTS & MACROS and PERFORMANCE tabs; skins remain available there.
4. **SAVE AS** stores the current player state and output parameters as a custom preset. **RENAME** and **DELETE** manage this library. Deleting a preset retains cached assets used by saved projects.

Master volume, pitch MIDI, cutoff, resonance, output onset fade (macro C's Attack), reverb and the other existing output effects work after the player. The onset fade applies to the combined output when the first held note starts; it is not a replacement for a sampled instrument's per-note envelope. FM/vowel macro assignments and the synth glide knob are unavailable in this mode; use the player's own controls. Voice limits send note-offs to older held keys; the vendor engine controls release tails and its own sample processing.

The Loop Generator instrument menu includes custom presets. PREPARE WAV uses a separate player instance; drag FL PLAYLIST after rendering. Project states and saved loop scenes retain the custom preset/asset reference and opaque player settings. Keep the managed Custom Sounds directory when moving or backing up projects.

## Custom library notes

Imports stay available in START → Custom Sounds after restarting the plugin. New instances start with the normal synth preset; saved DAW projects restore their own custom selection. Use SAVE AS to keep edits from the native player as a named variation.

For backup, keep the entire `Custom Sounds` folder, including Players, Assets and Presets. Copying only `.gba2custom` metadata does not copy its instrument. DELETE removes a browser entry while retaining cached assets needed by projects. SoundFonts stay in the separate SoundFonts library; MSE files belong in Custom Sounds.

Choose the exported player DLL supplied with your instrument library, preserving its original name. The Maize authoring EXE and an unconfigured template are not substitutes. New imports use the configured player; existing cached instruments keep their paired player. EDIT PLAYER opens that player's controls. Source switching and WAV completion keep export players owned until UI-thread cleanup, so engine shutdown does not run on the WAV worker.

## Files and scope

`%APPDATA%\Treezy Audio\G Boy Advance 2\Custom Sounds\` contains `Players`, `Assets`, `Presets` and `library.json`. Custom `.gba2custom` files contain parameters and references, not audio; MSE banks remain separate files. Imports accept banks up to 1 GiB and player chunks up to 1 MiB. Installation, upgrade and uninstall must retain these user files.

The normal installer/source archive contains no third-party Maize engine or instrument library. Configure your own compatible player once. Different MSE libraries can require their matching player. This Windows-DLL path is not available in a Mac build. No CH1/CHL reader was added.

634 factory presets in 19 categories, all 50 skins and the 754 host-program slots remain unchanged. Woodwinds and Percussion stay removed. No parameter IDs changed. The built-in synthesis DSP was not modified. External library CPU/memory use depends on its player and instruments; this feature does not claim a percentage speed-up.

## Validation

The supplied exported Maize 2.5.6 player and test bank passed an isolated native Windows x64 playback/state probe (peak 0.487019 before and after restore, 1,205-byte player state). The full release passed **18 Windows / 15 core suites**, **9,155 JUCE integration checks**, pluginval strictness 10, Steinberg **47/47**, and installer upgrade/reinstall/uninstall checks. The supplied player/bank passed **123 private processor integration checks**. The exact production VST3 also played this bank at 44.1/48/96 kHz through a separate native host, retained its state across instances/reloads, and kept finite audio while its editor was open and state was captured. Both normal and FL64-named test hosts passed; the latter tests JUCE's filename compatibility path and is not FL Studio. The 826 retained synthesis scenes (14,082,048 finite floats) were bit-identical to the baseline. [Machine-readable results](CUSTOM_SOUNDS_TEST_RESULTS.json). Direct FL Studio 20.8.3 testing remains a user-side acceptance check. Prepared releases are unsigned; the owner deferred final JUCE/distribution licensing.
