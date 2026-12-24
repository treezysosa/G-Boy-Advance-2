# 0.21.1 — loop variety and CPU work

129 selectable Sound-created performances, six to eight per style. Random uses
per-style unused-take sets, including a separate All Styles set, and avoids an
immediate repeat when a cycle starts again. Used stable IDs persist in project
state. Closing the browser and changing key/length preserve that history.

The source archive retains 134 transcriptions. All original 34 IDs, indices and
notes remain unchanged for saved projects. Five older near-duplicate sources are
compatibility-only. Two new sections failed numerical transcription checks and
were excluded. Pitch/rhythm comparison ignores velocity and transposition and
checks four- and eight-bar phrases. The highest retained sequence overlap is
84.62%; this metric does not replace human listening.

The main editor and loop browser use a lightweight current-SoundFont display
snapshot instead of copying the bank's complete instrument lists on timer ticks.
The loop browser updates its selected piano key/list row only when they change
and avoids idle piano-roll repaints. DSP inlines oscillator helpers and collects
the active voice list once per stable render segment, retaining original mix
order, envelopes, voice limits, oscillator quality, oversampling and effects.

Local C++ checks cover all retained takes, shuffle cycles and playback. The
846-scene reference probe produced 14,327,808 bit-identical float samples before
and after the DSP changes. Native Windows performance, integration, validation
and installer checks are pending; no percentage performance guarantee is made.
The SF2 audio engine itself is unchanged. Owner FL Studio/hardware acceptance
and human listening remain pending. Mac builds remain unverified.

Build from the source using `scripts/build-windows.ps1` (x64 by default; pass
`-Architecture x86` for Win32). The repository workflows compile both native
Windows architectures and package VST3/standalone installers. Install matching
bitness for the DAW. User presets, SoundFont library preferences and all 50
skin IDs are retained; factory synthesis parameters and host IDs are unchanged.
