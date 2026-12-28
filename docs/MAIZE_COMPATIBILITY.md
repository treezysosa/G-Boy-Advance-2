# Maize player compatibility

The user-supplied exported x64 Maize 2.5.6 player successfully played the supplied MSE bank through the standard legacy plugin interface on native Windows. The isolated compatibility test returned finite, audible audio (peak 0.487019) and restored an opaque 1,205-byte state without opening the editor, producing the same peak. Test run: https://github.com/treezysosa/G-Boy-Advance-2/actions/runs/52391636155.

An earlier 2.3.2 authoring-template DLL was unconfigured and did not produce sound. An authoring installer alone does not establish a compatible playback engine. The successful test applies to the supplied exported player/bank pair; it does not establish universal MSE compatibility.

`MaizePlayer` implements original minimal host ABI declarations, loads a user-selected AMD64 player DLL and forwards ordinary MIDI/audio/state/editor calls. The player itself reads the MSE bank. No MSE decoder, activation bypass, extraction or conversion is implemented. Preserve the original DLL basename and its adjacent `<basename>.instruments` directory when staging instruments.

`CustomSounds` copies imports into a per-user managed library, writes bounded JSON preset references, creates players away from the audio callback and publishes ready players with an audio hazard pointer. Audio processing uses preallocated buffers. The selected external engine may have its own allocation/streaming behavior; that is outside the host adapter's guarantees. A faulty external DLL runs inside the plugin process, so use a compatible player from a trusted library source.

Public source and normal release packages must never include uploaded player DLLs or bank files. Private native CI fixtures are transferred as ciphertext to an ephemeral runner key, decrypted only in temporary runner storage and removed after testing. Public reports contain numerical results and an empty-library UI, not the instrument files. No player redistribution licence is inferred from an upload.

See [0.28.0 instructions](RELEASE_0_28_0.md). Full plugin acceptance results are recorded separately when run; the isolated test alone is not an FL Studio compatibility claim.
