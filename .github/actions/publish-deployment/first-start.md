## Installation and first start

Each archive holds the VST3 plugin, the standalone program, the licence and the user manual, which you can also read first:
`SuperJX-...-User-Manual.pdf`, below. Take the `release` one; the `debug` ones are slower,
and are only for tests.

SuperJX is not signed: it is a free program without a paid certificate. Each system asks you to confirm the first start.

### Windows

- **Program**: start `SuperJX.exe`. If *Windows protected your PC* is shown, click **More info**, then **Run anyway**.
- **VST3 plugin**: copy `SuperJX.vst3` into `C:\Program Files\Common Files\VST3`, then scan the plugins again in your DAW.

### macOS (Apple silicon)

- **Program**: open `SuperJX.app`, which macOS blocks. Then open **System Settings > Privacy & Security**, go to the bottom and click
  **Open Anyway**.
- **VST3 plugin**: copy `SuperJX.vst3` into `~/Library/Audio/Plug-Ins/VST3`, then lift the block in the Terminal, since a DAW
  does not ask:

  ```
  xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/SuperJX.vst3
  ```

### Linux (x64)

- **Program**: `chmod +x SuperJX-*.AppImage`, then `./SuperJX-*.AppImage`. If nothing is shown, your distribution does not have
  FUSE 2: `./SuperJX-*.AppImage --appimage-extract-and-run`.
- **VST3 plugin**: copy `SuperJX.vst3` into `~/.vst3`, then scan the plugins again in your DAW.
