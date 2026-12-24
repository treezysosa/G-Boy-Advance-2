# Loop Generator — 0.21.0

Build and validation are in progress. Native release results will be recorded after their checks pass.

The Loop Generator cartridge mirrors ROM Hacks across the volume knob. Both use the same vector component and current skin. Click the cartridge or press F4 to open a separate resizable browser. Closing that browser or the plugin editor stops loop audition.

Select a style and 4, 8 or 16 bars. RANDOM MELODY chooses another existing source take and starts playback. Click a key on the browser's one-octave piano to choose its tonic and audition another take in that key. The source's major/minor character appears beside KEY. The main piano continues to play the instrument normally.

PLAY LOOP / STOP LOOP and STOP control audition. The selected synth preset or SoundFont instrument supplies the sound; no generated audio samples are bundled or played. Preset changes, volume and the instrument's global synthesis/effect controls act on playback. Release and effect tails can remain after Stop. Loop notes use MIDI channel 16; use channels 1–15 for independent live playing during audition.

DAW TEMPO uses the host BPM when available, falling back to the manual 40–240 BPM slider. Audition is free-running, without host transport/seek synchronization. SAVE MIDI writes the selected source melody, transposition and length to a standard MIDI file on channel 1. Put that MIDI on a DAW track playing G Boy Advance 2 for arrangement-aligned playback. The file contains notes and tempo, without patch audio.

The bank contains 34 original Sound-generated eight-bar piano performances, transcribed to note events, two per style: Hip Hop, Detroit Hip Hop, Milwaukee Hip Hop, Atlanta Trap, Trap, West Coast Hip Hop, Florida Hip Hop, Pop, Funk, Disco, Country, Rock, Indie Rock, City Pop, Soul, 70s Soul and Boom Bap.

This is a finite melody bank: Random selects existing takes, rather than composing unlimited new music inside the plugin. Four bars crops the source to its first four bars; eight bars plays the complete source phrase; sixteen bars repeats the eight-bar phrase twice. Piano-key selection transposes the existing notes. Sound created the source music; runtime code selects, transposes, crops, repeats, retimes and plays its transcriptions. Runtime remains offline, without Sound credentials or a network connection.

Project state saves the stable take ID, root, bar length, manual tempo and DAW-tempo preference. Reloading restores those choices with playback stopped. Existing 64 parameter IDs, 754 program slots, 654 factory presets and 50 skins remain unchanged. Loop recipes do not replace synthesis-only user presets.

`docs/LOOP_SOURCES.json` records source WAV hashes, section boundaries, transcription hashes, note counts and numerical source-key checks. Original WAV/continuation pairs are retained privately and are not runtime dependencies. The development transcription tool requires NumPy and SciPy; building and running the plugin do not.

The local standalone C++ test passed 126,792 checks covering 34 takes/17 styles, 4/8/16 bars, twelve roots, three rates, multiple tempos, buffer partition invariance, note release, bounded storage and allocation-free playback. Native JUCE/UI, VST3 host, validator and installer results are pending. Source clips received numerical pitch/key checks; human listening and owner DAW/hardware acceptance remain pending.
