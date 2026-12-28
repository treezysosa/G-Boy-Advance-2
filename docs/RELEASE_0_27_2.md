# G BOY ADVANCE 2 — 0.27.2

Woodwinds and its 20 factory presets are removed from the browser, category navigation and search. The 634 remaining factory sounds in 19 categories retain their exact names, tags, synthesis settings, levels and public host-program numbers. Flutes and Brass remain available.

All 754 host slots remain stable, including 120 reserved slots. Older Woodwinds projects restore their saved parameters under Saved Project; Save As keeps the restored sound as a user preset. User files, SoundFonts, 50 skins and Loop Generator features remain available. No DSP or automation parameter IDs changed.

## Install

Close FL Studio and standalone, extract the Windows x64 installer ZIP fully, then run G-Boy-Advance-2-Setup-x64.exe. Reopen FL64.exe and rescan if needed. The VST3 installs to `C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3`.

## Validation

[Windows/core build 52301841307](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52301841307), runtime commit `659d8978ab40db56e91919d1b35b4542bf375cad`, passed **18 Windows / 15 core suites**. The native application passed **9,140 JUCE integration checks**, including 444 library checks. Twenty captured 0.27.1 Woodwinds parameter fixtures passed edited project restore, audible notes, resave, host program echo, reserved-slot fallback and user Save As. These are parameter-state reconstructions, not exports from the old binary. Native browser checks verify the category is absent; both actual VST3 wrapper hosts passed.

Pluginval strictness **10** passed; the separate Steinberg validator passed **47 tests / 0 failures**. Installer checks passed the pinned 0.19.3 upgrade, same-version reinstall, diagnostic binary-hash report, three-second standalone launch and uninstall, preserving user presets, SoundFonts, loop scenes, exports and appearance preferences. Audio-device initialization was not tested by the launch smoke test.

The factory-removal proof retained every remaining parameter dictionary, generated patch row, level and public program identity exactly. The matched DSP probe passed **826 scenes / 14,082,048 finite float samples**, bit-identical to the reference for retained sounds. No DSP or performance improvement is claimed. The measured callback differences were about -0.17% for synthesis and +0.11% for SoundFonts, within timing noise.

The actual Windows x64 VST3, standalone and installer are prepared. Actual FL Studio 20.8.3/device acceptance remains untested here. Binaries are unsigned and the owner's JUCE distribution licensing decision remains deferred. Final README/release validation notes are updated after CI; runtime bytes remain those tested.
