# 0.28.1 — Multi-file MSE import

Open **START → Custom Sounds → IMPORT MSE FILES** and select several `.mse` files using Ctrl, Shift or Ctrl+A. You can also drag up to **512 MSE files together** onto the main plugin window or the Custom Sounds browser. A single matching player DLL can be included with that drop; it is configured before the batch starts.

The selection becomes one background import job. Each bank is copied into the managed library and gets its own Custom Sounds entry. The browser shows progress and a completion/failure summary. A missing or invalid file is reported while the remaining files continue. Repeated references to the same source path within a selection are copied once. Original files and existing presets are kept.

A multi-file import keeps the currently selected instrument and its settings. It does not load a player for every copied bank. After importing, select a library entry and click LOAD or PREVIEW. Single-file import retains its existing automatic loading behavior. Each bank uses the matching player configured when the batch begins.

File copying is interruptible during plugin shutdown; completed imports stay saved. Player lifetime and UI-thread export cleanup from 0.28.0 are retained. 634 factory presets, 19 factory categories, 50 skins, 64 parameter IDs and 754 host-program slots are unchanged. There is no MSE decoding/conversion in the importer; playback uses your compatible user-supplied Maize DLL.

Validation is in progress for this source snapshot. Release results are recorded after the Windows build and private real-bank tests run. Direct FL Studio 20.8.3 and physical audio-device checks remain separate. Prepared binaries are unsigned; distribution licensing was deferred by the owner.
