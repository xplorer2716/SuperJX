# SuperJX

![Tested with a Roland JX-10](https://img.shields.io/badge/tested%20with-Roland%20JX--10-brightgreen)
![C++20 and JUCE](https://img.shields.io/badge/C%2B%2B20-JUCE-blue)
[![License: AGPL v3](https://img.shields.io/badge/license-AGPL--3.0-green)](LICENSE)

**An editor for the Roland Super JX-10 with the Vecoven 3.x ROM, as a VST3 plugin and as a standalone program.**

![Window of SuperJX: both Tones side by side, the Patch below them](docs/images/superjx-window.jpg)

A JX-10 plays two Tones at once, but its panel has one alpha dial, not one control for each parameter. SuperJX shows both
Tones and the whole Patch in one window, with the sections in the order of the PG-800 programmer: you see the complete sound,
and you can move anything in it.

> [!NOTE]
> SuperJX does not save the memory of your JX-10: back it up with another tool first. See
> [with what SuperJX was tested](#state-of-the-project).

## User manual

**[Read the user manual](docs/manual/superjx-user-manual.md)**: installation, standalone program or plugin, MIDI ports step by step, first sounds, and
help when something does not work.

It is also given as a PDF with each release after `2026.12.28-2353`: in every archive, and alone as `SuperJX-<version>-User-Manual.pdf`.

## Features

- Every parameter of the Lower [B] and Upper [A] Tones side by side, and the whole Patch.
- Works in both directions: what you change on the synthesizer moves in the window too.
- Patch and Tones chosen in the window or on the synthesizer: their numbers follow in both directions, and a question comes before
  an edited sound is lost.
- Names of the Patch and of the Tones typed on their displays.
- Changes sent by SysEx, or by NRPN for the Tones only.
- Copy of a Tone to the other one, and link to edit both together.
- Envelopes drawn as curves, wave shapes on their keys, fluorescent displays, alpha dial for fine steps.
- Window from 75 % to 200 %.
- In a VST3 host: automation of all the parameters; sound and MIDI settings saved in the project, and the sound sent to the JX-10 when
  the project is opened.
- In the standalone program: controller input that plays the JX-10, with a controller of your choice for each of the 117 parameters.

**Not there yet**: loading, saving and backup of sounds. The stock ROM, the 4.x
ROM, the Kiwi-SJX and the MKS-70 are not supported.

## State of the project

- **Windows**: main target, tested with a real JX-10: choice of the Patch and of the Tones, and changes in both directions.
- **VST3**: tested in FL Studio 20.8 Producer Edition on Windows, with a real JX-10, playing from a track included. In Cubase, the window and
  the automation were tried.
- **macOS and Linux**: built and checked by the automatic tests at each change, but not tried with a MIDI device.

## Installation

You need a Roland JX-10 with the Vecoven 3.x ROM, and a MIDI interface connected in both directions.

### Download

The [releases](https://github.com/xplorer2716/SuperJX/releases) hold one archive for each system, with the VST3 plugin, the
standalone program and the [user manual](#user-manual). You can also [build SuperJX from its source code](#build).

1. Take the archive of your system whose name ends in `release`: `windows-x64`, `macos-arm64` (Apple silicon) or `linux-x64`.
2. Start the program from any folder. Copy `SuperJX.vst3` whole to the VST3 folder of your system, then scan the plugins again in
   your host:

| System | VST3 folder |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` |
| Linux | `~/.vst3` |

SuperJX is not signed, so Windows and macOS ask you to confirm the first start: the text of each release says how.

A release named "pre-release" is a build to be tried, made at each change of the development branch. The window "About SuperJX" shows
your version, which is the date and the time of its source code in UTC, such as `2026.12.28-0930`.

### Build

You need:

- [Git](https://git-scm.com/) and [CMake](https://cmake.org/) 3.25 or later, and [Python](https://www.python.org/) 3 for one of the tests.
- A C++20 compiler:
  - **Windows** 10 or later: Visual Studio 2022 or later, with the workload "Desktop development with C++";
  - **macOS**: Xcode;
  - **Linux**: GCC and the [packages that JUCE needs](CONTRIBUTING.md#linux-packages).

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
- `VST3/` holds `SuperJX.vst3`. Install it as [above](#download).

## Use

In short; the [user manual](docs/manual/superjx-user-manual.md) explains each step:

1. Connect the MIDI IN and the MIDI OUT of the JX-10 to your interface. In its MIDI menus, our trials had `17 TONE CC`,
   `21 SYSTEM EXCLUSIVE`, `22 SYSEX APR` and `23 SYSEX IPR` on ON.
2. Start SuperJX. Choose the control channel, which must be the one of the JX-10, then the input and the output. They are in the
   MIDI lines at the top right, and in the menu "MIDI" of the standalone program.
   Once both ports are open, SuperJX loads the Patch A1 of the JX-10: write an edited sound into its memory first.
3. Choose the transport: SysEx carries everything. NRPN is for a connection that lets no SysEx through, and carries the Tones only;
   what is then not sent is written on the main display.
4. Move a control. The main display shows the parameter and its value.

On Windows, a MIDI port may be used by one program at a time: if a port cannot be opened, close the others.

### Edit the sound

- **Know what a control does**: leave the pointer on its caption for one second.
- **Load another Patch or Tone**: click on its number, at the right of its name; `--` means that the JX-10 has not told it yet. SuperJX
  asks before it loses an edited sound, unless "Confirm the loss of edits" is not ticked in the list. If a part of the answer of the
  JX-10 is lost on its way, SuperJX asks for the Patch a second time, once.
- **Go through the Patches**: "DOWN" and "UP", between the Tones, load the previous and the next Patch, from A1 to H8. If the number is `--`,
  they load A1.
- **Rename the Patch or a Tone**: double-click on its name, type, then press Enter. Escape gives up, and so does loading another sound
  before Enter. Names need SysEx.
- **Change a value step by step**: turn the alpha dial, which acts on the last parameter that you moved in the window.
- **Send the whole sound again**: "Send sound", in the menu of the MIDI lines. It needs SysEx.
- **Choose the delay between messages**: "Delay between messages", in the menu of the MIDI lines. 20 ms suits a JX-10; if a sound arrives
  damaged, choose a longer one.

### In a VST3 host

Not every host passes SysEx messages: Cubase does, FL Studio does not. So as not to depend on it, SuperJX opens the MIDI ports of the
JX-10 itself, whatever the host, and exchanges its messages with the JX-10 directly.

The host sees the controls that you move in the window of SuperJX, and lists all the parameters, so that you can automate them.

**FL Studio**: in its MIDI settings, turn off the ports that you choose in SuperJX. SuperJX then talks to the JX-10 directly, and FL Studio
does not intercept the messages. This setup is for FL Studio only.

**Play the JX-10 from a track**: SuperJX sends it at once the notes, the pedal, the pitch bend and the other controllers of its track, on the control
channel. The channels of both parts of the JX-10 must therefore be the same as its control channel. A short audio buffer,
such as 256 samples, gives the best timing.

Two SuperJX plugins cannot use the same MIDI output: the second one says that it is in use, and sends nothing.

### In the standalone program

- "MIDI > Settings..." chooses the port of a keyboard, of a controller or of a DAW, the channel that it plays, and the controller that moves
  each parameter. This port must be another one than the input from the JX-10. "All notes off" can be sent before what would leave a note
  held.
- The menu "MIDI" also has the delay between messages, and the menu "Options" the size of the window and the confirmation.
- The MIDI settings and the size of the window are kept for the next start.

## Contributing

Bug reports, trials on a real JX-10, ideas and code are welcome. Read [CONTRIBUTING.md](CONTRIBUTING.md) and the
[Code of Conduct](CODE_OF_CONDUCT.md) first.

[docs/architecture.md](docs/architecture.md) shows how the program is built: layers, classes, threads and main scenarios.

**The [AGNOS](https://github.com/spashx/agnos-marketplace) process is mandatory for every change**, written by a person or with an AI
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
