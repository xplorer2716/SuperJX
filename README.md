# SuperJX

![Status: experimental](https://img.shields.io/badge/status-experimental-orange)
![C++20 and JUCE](https://img.shields.io/badge/C%2B%2B20-JUCE-blue)
[![License: AGPL v3](https://img.shields.io/badge/license-AGPL--3.0-green)](LICENSE)

**An editor for the Roland Super JX-10 with the Vecoven 3.x ROM, as a VST3 plugin and as a standalone program.**

![Window of SuperJX: both Tones side by side, the Patch below them](docs/images/superjx-window.jpg)

A JX-10 plays two Tones at once, but its panel has one alpha dial, not one control for each parameter. SuperJX shows both
Tones and the whole Patch in one window, with the sections in the order of the PG-800 programmer: you see the complete sound,
and you can move anything in it.

> [!WARNING]
> **SuperJX is experimental and has no release yet.** Back up the memory of your JX-10 with another tool before
> you use it. See [what was tried and what was not](#state-of-the-project).

## Features

- Every parameter of the Lower [B] and Upper [A] Tones side by side, and the whole Patch.
- Works in both directions: what you change on the synthesizer moves in the window too.
- Patch and Tones chosen in the window or on the synthesizer: their numbers follow in both directions.
- Changes sent by SysEx, or by NRPN for the Tones only.
- Copy of a Tone to the other one, and link to edit both together.
- Envelopes drawn as curves, wave shapes on their keys, fluorescent displays, alpha dial for fine steps.
- Window from 75 % to 200 %.
- In a VST3 host: automation of the parameters, sound saved in the project.
- In the standalone program: controller input that plays the JX-10 and moves its parameters.

**Not there yet**: loading, saving and backup of sounds. The stock ROM, the 4.x
ROM, the Kiwi-SJX and the MKS-70 are not supported.

## State of the project

- **Real JX-10**: a test program moved the LPF cutoff of both Tones and sent a complete Patch. The standalone program was tried
  with one JX-10: choice of the Patch and of the Tones, and changes in both directions.
- **Windows**: main target. **Linux**: built and tested, without a MIDI device. **macOS**: intended, never tried.
- **VST3**: built, not tried in a host yet.

## Installation

There is nothing to download yet: build SuperJX from its source code.

### You need

- A Roland JX-10 with the Vecoven 3.x ROM, and a MIDI interface connected in both directions.
- [Git](https://git-scm.com/) and [CMake](https://cmake.org/) 3.25 or later.
- A C++20 compiler:
  - **Windows** 10 or later: Visual Studio 2022 or later, with the workload "Desktop development with C++";
  - **macOS**: Xcode;
  - **Linux**: GCC and the [packages that JUCE needs](CONTRIBUTING.md#linux-packages).

### Build

```bash
git clone https://github.com/xplorer2716/SuperJX.git
cd SuperJX
cmake --preset plugin
cmake --build --preset plugin
```

On Windows, the script `build-superjx-release-no-tests.bat` can replace both commands of CMake: it leaves out the tests, and
shows where the result is.

The first command of CMake downloads the dependencies, at fixed versions. The result is in
`build/plugin/src/plugin/SuperJX_artefacts/Release/`:

- `Standalone/` holds the program. Run it from there, or copy it where you like.
- `VST3/` holds `SuperJX.vst3`. Copy it whole to the VST3 folder of your system, then scan the plugins again in your host:

| System | VST3 folder |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` |
| Linux | `~/.vst3` |

## Use

1. Connect the MIDI IN and the MIDI OUT of the JX-10 to your interface. In its MIDI menus, our trials had `17 TONE CC`,
   `21 SYSTEM EXCLUSIVE`, `22 SYSEX APR` and `23 SYSEX IPR` on ON.
2. Start SuperJX. Choose the input, the output and the control channel, which must be the one of the JX-10. They are in the
   MIDI lines at the top right, and in the menu "MIDI" of the standalone program.
3. Choose the transport: SysEx carries everything. NRPN is for a connection that lets no SysEx through, and carries the Tones only;
   what is then not sent is written on the main display.
4. Move a control. The main display shows the parameter and its value.

In the standalone program, "MIDI > Settings..." chooses the port of a keyboard or of a controller, and the controllers that move the
parameters. This port must be another one than the input from the JX-10.

To load another Patch or Tone, click on its number, at the right of its name; `--` means that the JX-10 has not told it yet. SuperJX asks
before it loses an edited sound, unless "Confirm the loss of edits" is not ticked in the list. If a name or a number has not followed,
choose the same number again: a MIDI interface can lose a part of the answer.

To rename the Patch or a Tone, double-click on its name. The standalone program remembers its MIDI settings.

On Windows, a MIDI port may be used by one program at a time: if a port cannot be opened, close the others.

## Contributing

Bug reports, trials on a real JX-10, ideas and code are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) and the
[Code of Conduct](CODE_OF_CONDUCT.md) first.

[docs/architecture.md](docs/architecture.md) shows how the program is built: layers, classes, threads and main scenarios.

**The [AGNOS](https://github.com/spashx/agnos) process is mandatory for every change**, written by a person or with an AI
assistant: requirement, decision and plan first, then tests, then code, each one naming the others.
[CONTRIBUTING.md](CONTRIBUTING.md#the-agnos-process) explains it.

## Help and security

[SUPPORT.md](SUPPORT.md) says where to ask. Report a vulnerability in private, as [SECURITY.md](SECURITY.md) explains, never in
a public issue.

## License

SuperJX is free software under the [GNU AGPL v3](LICENSE). The software that it uses is listed in
[DEPENDENCIES.md](DEPENDENCIES.md).

SuperJX is an independent project, not affiliated with Roland or Vecoven. Roland and JX-10 are names of their
owners, used here only to say which synthesizer the program works with.
