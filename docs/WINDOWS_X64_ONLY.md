> Historical 0.22.0 architecture transition. Current 0.23.0 runtime changes are documented in [RELEASE_0_23_0.md](RELEASE_0_23_0.md); Windows distribution remains x64 only.

# Windows x64-only distribution

At the owner's request, current Windows releases support 64-bit x64 only.
32-bit installers/portable downloads and dedicated Windows x86 CI jobs are
retired. Win32 CMake configuration, x86 PowerShell architecture arguments and
x86 Inno Setup targets are rejected. The existing x64 install directory, product
GUID, VST3 identity and all parameter/program IDs remain stable.

The C++ runtime, tests, factory patches and skins are unchanged from the tested
0.22.0 source revision `3ffe21eaab7a697056c6b137beed9ef91c8eb6a7`.
The x64 DLL remains SHA256
`1877a97b0fde809be0e4bd102d990a94e5f8a95dd4a559a7c45cd3233a74600e`;
the standalone remains
`5d5dad5536e173a0bc1a81e07976d303e77a3e32a4535c57293a78653685548e`.
All 654 factory patches, 50 skins, SoundFont support and MIDI/loop features remain.
No new sound, CPU improvement or DAW compatibility claim is made by this change.

Use FL Studio's 64-bit launcher, FL64.exe. Close FL Studio, extract the x64
installer ZIP and run the setup EXE. The VST3 installs to
`C:\Program Files\Common Files\VST3\G Boy Advance 2.vst3`.
A previously installed 32-bit edition is a separate Windows application and can
be removed through Installed apps; the x64 installer does not delete it.

Build with `powershell -ExecutionPolicy Bypass -File scripts/build-windows.ps1`.
The default and only Windows architecture is x64. The existing universal Mac
source targets remain 64-bit and are unaffected; native Mac validation remains
pending. Diagnostic tools still recognize legacy 32-bit hosts to explain an
incorrect DAW launcher, without providing a 32-bit plugin.

The dedicated Windows profile check verifies x86 rejection, real JUCE x64
configuration, the exact previously validated payload, x64 packaging and the
installer's upgrade/reinstall/launch/uninstall retention behavior. The native Windows check [passed](https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52059157087) from
`de1c021081c1b4e1e038170e154ae1d73f63a223`: all four PowerShell entry points,
direct Win32 configuration and x86 installer preprocessing reject the retired
target; real JUCE x64 configuration succeeds. Packaging retains the exact DLL
and standalone hashes above. Upgrade from 0.19.3, reinstall, diagnostics,
standalone liveness and uninstall preserve user presets, SoundFont data, skin
history and Loop Exports. No new audio/DAW test is claimed for an unchanged
runtime. The repackaged x64 setup SHA256 is `5af6b93ffd1926c83ce278dbb9bf177e05526b56b8e3e9222c984ff77c73c81d`. The previous full x64 audio/VST3 test
record remains in RELEASE_0_22_0.md. Historical source/release documents and old
GitHub build records retain their original facts.
