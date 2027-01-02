"""Shared source-package inventory, including build scripts and workflow files."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ROOT_FILES = {'CMakeLists.txt', 'README.md', '.gitignore', 'LICENSE', 'LICENSE.md', 'NOTICE', 'CHANGELOG.md'}
SOURCE_DIRS = {'Source', 'Tests', 'Tools', 'Presets', 'scripts', 'docs', 'packaging', '.github'}
REQUIRED = {
    'docs/DARK_EXPANSION_MIDI_TEST_RESULTS.json', '.github/workflows/finish-dark-expansion-0289.yml',
    'docs/DARK_EXPANSION_MIDI_SOURCES.json', 'docs/RELEASE_0_28_9.md',
    'Tests/DarkExpansionComposerTests.cpp', 'Tests/DarkExpansionMidiIntegrationTests.cpp', '.github/workflows/dark-expansion-0289.yml',
    'docs/WEST_COAST_MIDI_TEST_RESULTS.json', '.github/workflows/finish-west-coast-midi-0288.yml',
    'docs/WEST_COAST_MIDI_SOURCES.json', 'docs/RELEASE_0_28_8.md',
    'Tests/WestCoastComposerTests.cpp', 'Tests/WestCoastMidiIntegrationTests.cpp', '.github/workflows/west-coast-midi-0288.yml',
    'docs/FLINT_MIDI_TEST_RESULTS.json', '.github/workflows/finish-flint-midi-0287.yml',
    'docs/FLINT_MIDI_SOURCES.json', 'docs/RELEASE_0_28_7.md', 'Tests/FlintMidiIntegrationTests.cpp',
    '.github/workflows/flint-midi-0287.yml',
    'docs/DETROIT_MIDI_TEST_RESULTS.json', '.github/workflows/finish-detroit-midi-0286.yml',
    'docs/DETROIT_MIDI_SOURCES.json', 'docs/RELEASE_0_28_6.md',
    'Tests/DetroitComposerTests.cpp', 'Tests/DetroitMidiIntegrationTests.cpp',
    '.github/workflows/detroit-midi-0286.yml',
    'docs/FLORIDA_MIDI_TEST_RESULTS.json', '.github/workflows/finish-florida-midi-0285.yml',
    'docs/FLORIDA_MIDI_SOURCES.json', 'docs/RELEASE_0_28_5.md',
    'Tests/FloridaComposerTests.cpp', 'Tests/FloridaMidiIntegrationTests.cpp',
    '.github/workflows/florida-midi-0285.yml',
    'docs/DARK_MIDI_TEST_RESULTS.json', '.github/workflows/finish-dark-midi-0284.yml',
    'Source/loops/MusicalShuffle.h', 'Tests/MusicalShuffleTests.cpp',
    'Tests/RecallPlayer.cpp', 'Tests/CustomStartupTests.cpp', 'Tests/DarkMidiIntegrationTests.cpp',
    'docs/USER_MIDI_SOURCES.json', 'docs/RELEASE_0_28_4.md',
    'scripts/check-user-midi.py', '.github/workflows/dark-midi-0284.yml',

    'docs/COMPACT_LOOP_TEST_RESULTS.json', '.github/workflows/finish-compact-loop-0283.yml',
    'docs/RELEASE_0_28_3.md', '.github/workflows/compact-loop-ui-0283.yml',
    'Tools/HandoffHost/CMakeLists.txt', '.github/workflows/midi-handoff-validation-0282.yml', 'scripts/verify-midi-handoff-runtime.py',
    'docs/MIDI_HANDOFF_TEST_RESULTS.json', '.github/workflows/finish-midi-handoff-0282.yml',
    'Source/ConsoleLook.h', 'Source/MidiClipboard.h', 'docs/RELEASE_0_28_2.md',
    'docs/MSE_BATCH_TEST_RESULTS.json', '.github/workflows/finish-mse-batch-0281.yml',
    'Tests/CustomSoundsBatchTests.cpp', 'docs/RELEASE_0_28_1.md',
    'Tools/MaizeHost/CMakeLists.txt', 'Tools/MaizeHost/main.cpp', 'docs/CUSTOM_SOUNDS_TEST_RESULTS.json', 'scripts/test-custom-sounds-private.ps1', '.github/workflows/custom-sounds-private.yml', '.github/workflows/finish-custom-sounds-0280.yml',
    'Source/MaizePlayer.h', 'Source/MaizePlayer.cpp', 'Source/maize/LegacyHostAbi.h', 'Source/CustomSounds.h', 'Source/CustomSounds.cpp', 'Source/CustomSoundsPanel.h', 'Tests/CustomSoundsTests.cpp', 'docs/RELEASE_0_28_0.md', 'docs/MAIZE_COMPATIBILITY.md',
    'Tests/RemovedWoodwindPatches.h', 'scripts/verify-woodwinds-removal.py', 'docs/RELEASE_0_27_2.md',
    'Tests/FlintComposerTests.cpp', 'docs/RELEASE_0_27_1.md',
    'Source/loops/ComposerBasis.h', 'Tests/ComposerControlTests.cpp', 'Tests/ComposerControlIntegrationTests.cpp', 'docs/RELEASE_0_27_0.md',
    'Tests/MilwaukeeComposerTests.cpp', 'docs/RELEASE_0_26_1.md',
    'Source/ConsoleKeyboard.h', 'Source/loops/LoopRegion.h', 'Tests/LoopRegionTests.cpp', 'Tests/PianoRollTests.cpp', 'docs/RELEASE_0_26_0.md',
    'Source/loops/SourceVariation.h', 'docs/RELEASE_0_25_0.md',
    'Source/loops/Composer.h', 'Source/ComposerState.h', 'Source/ComposerControls.h',
    'Tests/ComposerTests.cpp', 'Tests/CompositionIntegrationTests.cpp',
    'scripts/bundle-verified-windows.py', 'docs/RELEASE_0_24_0.md',
    'scripts/append-poly-loop-bank.py', 'docs/RELEASE_0_23_1.md',
    '.github/workflows/package-workflow-0230.yml',
    'Source/PerformanceProfile.h', 'Source/PerformancePanel.h', 'Source/MidiNoteEditor.h',
    'Source/LoopScenes.h', 'Source/LoopScenes.cpp', 'Source/LoopScenesPanel.h', 'Source/loops/EditHistory.h',
    'Tests/WorkflowTests.cpp', 'Tests/PerformanceProfileBenchmark.cpp', 'docs/RELEASE_0_23_0.md',
    'Source/loops/EditableSequence.h', 'Source/MidiImport.h', 'Source/LoopExport.h', 'Tests/MidiTransferTests.cpp', 'scripts/transcribe-poly-source.py', 'docs/RELEASE_0_22_0.md',
    'docs/RELEASE_0_21_2.md',
    'Source/loops/LoopSelection.h', 'Source/loops/loop-bank.json', 'scripts/compile-loop-bank.py', 'scripts/expand-loop-bank.py', 'scripts/check-loop-bank.py', 'scripts/compare-performance.py',
    'Source/LoopBrowser.h', 'Source/LoopMidi.h', '.github/workflows/windows-x64-only.yml', 'Source/loops/LoopBank.h', 'Source/loops/LoopPlayer.h', 'Source/loops/LoopTypes.h',
    'Tests/LoopTests.cpp', 'Tests/LoopIntegrationTests.cpp', 'docs/LOOP_SOURCES.json', 'docs/LOOP_GENERATOR.md', 'scripts/transcribe-loop-sources.py',
    'docs/PLATFORMS_0_20_0.md', 'scripts/build-macos.sh', 'scripts/package-macos.sh', 'scripts/validate-macos.sh',
    'scripts/verify-platform.py', 'scripts/run-macos-carried-tests.py', '.github/workflows/platform-ports-0200.yml',
    'docs/RELEASE_0_19_3.md', 'scripts/verify-release-0193.py', '.github/workflows/finish-performance-0193.yml',
    'Tools/PresetAudition.cpp', 'Tools/listening-review.html', 'scripts/build-listening-pack.py',
    'docs/PRESET_LISTENING.md', 'Tools/test-listening-review.py', '.github/workflows/preset-listening.yml',
    'Source/ThemeArt.h', 'docs/RELEASE_0_19_2.md', 'docs/images/skins-0192.jpg',
    'scripts/verify-release-0192.py', '.github/workflows/finish-themed-skins-0192.yml',
    'Tests/StressSoundFontFixture.h', 'Tests/SoundFontStress.cpp', 'docs/RELEASE_0_19_1.md',
    'Tests/RemovedPercussionPatches.h', 'docs/RELEASE_0_18_3.md',
    'scripts/remove-percussion-0183.py', '.github/workflows/remove-percussion-0183.yml',
    'Presets/expansion-designs.json', 'docs/RELEASE_0_18_0.md',
    'docs/RELEASE_0_17_1.md',
    'Presets/brass-designs.json', 'docs/RELEASE_0_17_0.md',
    'docs/RELEASE_0_16_3.md',
    'Tests/PadStringBenchmark.cpp', 'Tests/SustainedProbe.cpp', 'docs/RELEASE_0_16_2.md', 'Tests/RemovedVocalStates.h', 'Presets/groove-designs.json', 'Presets/hiphop-designs.json', 'Tests/PlayBenchmark.cpp', 'Tests/PresetDiversityTests.cpp', 'Presets/diversity-refinements.json',
    'docs/FL_STUDIO.md', 'scripts/collect-windows-diagnostics.ps1',
    'Tests/ModalReferenceProbe.cpp', 'docs/PHASE_10_FINALIZATION.md', 'scripts/check-notices.py', 'scripts/sign-release-windows.ps1', 'docs/licenses/manifest.json',
    'Tests/HostTests.cpp', 'Tests/Benchmark.cpp', 'scripts/test-installer-windows.ps1',
    'scripts/validate-steinberg-windows.ps1', 'docs/PHASE_10.md', 'docs/RELEASE_CHECKLIST.md',
    'CMakeLists.txt', 'README.md', 'Source/PluginProcessor.cpp', 'Source/PluginEditor.cpp',
    'Source/PresetManager.cpp', 'Source/dsp/SynthEngine.cpp', 'Source/dsp/Effects.cpp', 'Source/dsp/Effects.h', 'Source/dsp/VocalEngine.h', 'Source/dsp/RetroEngine.h', 'Tests/RetroTests.cpp', 'Presets/retro-designs.json', 'Source/FactoryData.h',
    'Presets/factory.json', 'Presets/instrument-designs.json', 'Presets/factory-levels.json', 'Presets/factory-index.json', 'Tests/EngineTests.cpp', 'Tests/CoreSynthesisTests.cpp', 'Tests/AdvancedSynthesisTests.cpp', 'Tests/PluginTests.cpp', 'Tests/LibraryTests.cpp', 'Tests/EffectsTests.cpp', 'Tests/PresetTests.cpp', 'Tests/VocalTests.cpp', 'Presets/vocal-designs.json',
    'scripts/calibrate_presets.py', 'scripts/report_presets.py', 'scripts/build-windows.ps1', 'scripts/validate-windows.ps1', 'scripts/package-windows.ps1', 'packaging/installer.iss',
    '.github/workflows/build.yml', 'docs/PHASE_4.md', 'docs/PHASE_5.md', 'docs/PHASE_6.md', 'docs/PHASE_7.md', 'docs/PHASE_8.md', 'docs/PHASE_9.md',
}


def project_files():
    files = []
    for path in ROOT.rglob('*'):
        if not path.is_file():
            continue
        parts = path.relative_to(ROOT).parts
        if len(parts) == 1:
            include = parts[0] in ROOT_FILES
        else:
            include = parts[0] in SOURCE_DIRS and not any(
                part in {'__pycache__', '.git', 'Dependencies'} for part in parts[:-1])
        if include:
            files.append(path)
    names = {path.relative_to(ROOT).as_posix() for path in files}
    missing = REQUIRED - names
    if missing:
        raise RuntimeError('Source package is missing required files: ' + ', '.join(sorted(missing)))
    return sorted(files)
