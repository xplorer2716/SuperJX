<!-- TASK-DOC-011, RQ-DOC-009, ADR-DOC-002. Source of the PDF: change this file, then run tools/manual/build_manual.py -->

# SuperJX User Manual

## SuperJX in short

SuperJX is an editor for the Roland Super JX-10 with the Vecoven 3.x firmware. It shows the whole sound of the synthesizer in one
window. You move a slider with the mouse, and the JX-10 follows. You change something on the JX-10, and the window follows.

<img alt="The window of SuperJX: the Lower Tone on the left, the Upper Tone on the right, the Patch below" src="../images/superjx-window.jpg" width="720">

With SuperJX, you can:

- see and change every parameter of both Tones and of the Patch;
- choose the Patches and the Tones, and rename them;
- copy a Tone to the other one, or edit both together;
- in a music program, also called a DAW: play the JX-10 from a track, automate its parameters, and find its sound again with your project.

**SuperJX makes no sound itself.** The JX-10 plays, and its audio outputs give the sound, as always. SuperJX only exchanges MIDI messages
with it.

**SuperJX does not back up your JX-10.** It neither loads nor saves sound files yet. Back up the memory of your synthesizer with another
tool before you start.

## What you need

- **A Roland JX-10 with the Vecoven 3.x firmware.** The original firmware, the 4.x firmware, the Kiwi-SJX and the MKS-70 are not
  supported.
- **A MIDI interface** with at least one input and one output, connected to your computer. Many audio interfaces have both.
- **Two MIDI cables**, one for each direction. With one cable only, SuperJX can speak to the JX-10 but not hear it, or the reverse.
- **A computer**: Windows 10 or later, a Mac with Apple silicon, or Linux on a 64-bit PC.
- **For the plugin**: a DAW that accepts VST3 instruments.

SuperJX was tried with a real JX-10 on Windows: the standalone program, and the plugin in FL Studio. In Cubase, the window and the automation
were tried, but not yet the playing from a track. The versions for macOS and Linux are built and checked by automatic tests, but nobody
has reported a trial with a synthesizer yet.

## Standalone program or plugin?

SuperJX comes in two forms. They have the same window and edit the same sounds.

- **The standalone program** starts by itself, like any other program.
- **The plugin** lives inside your DAW, on a track, like a virtual instrument.

| You want to... | Use |
|---|---|
| Make or change sounds, without any other music program | Standalone program |
| Play the JX-10 from another keyboard, without a DAW | Standalone program |
| Move the parameters with the knobs of a controller | Standalone program |
| Record notes on a track and have the JX-10 play them | Plugin |
| Automate the filter or any other parameter in a song | Plugin |
| Find the sound of the JX-10 again when you open a song | Plugin |

**Use one at a time.** On Windows, a MIDI port usually belongs to one program at a time. If the standalone program is open, the plugin
cannot reach the JX-10, and the reverse.

## Installation

Download SuperJX from its [releases page](https://github.com/xplorer2716/SuperJX/releases). Take the file for your computer whose name
ends in `release.zip`:

| Your computer | File |
|---|---|
| Windows | `windows-x64-release` |
| Mac with Apple silicon | `macos-arm64-release` |
| Linux | `linux-x64-release` |

Open the `.zip` file and copy its content to a folder of your choice. It holds the standalone program, the plugin `SuperJX.vst3` and
this manual.

SuperJX is free and does not have a paid certificate. Your system therefore shows a warning at the first start. This is expected.

### Windows

- **Standalone program**: double-click `SuperJX.exe`. If you see *Windows protected your PC*, click **More info**, then **Run anyway**.
- **Plugin**: copy `SuperJX.vst3` into `C:\Program Files\Common Files\VST3`. Then ask your DAW to scan its plugins again.

### macOS

- **Standalone program**: open `SuperJX.app`. macOS blocks it. Open **System Settings > Privacy & Security**, go to the bottom, and
  click **Open Anyway**.
- **Plugin**: copy `SuperJX.vst3` into the folder `Library/Audio/Plug-Ins/VST3` of your home folder. macOS also blocks it, without
  asking. Open the program **Terminal**, paste this line, and press Enter:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/SuperJX.vst3
```

Then ask your DAW to scan its plugins again.

### Linux

- **Standalone program**: allow the file `SuperJX-...-x86_64.AppImage` to be run as a program, in its properties, then double-click it.
  If nothing appears, start it from a terminal with the option `--appimage-extract-and-run`.
- **Plugin**: copy `SuperJX.vst3` into the folder `.vst3` of your home folder. Then ask your DAW to scan its plugins again.

## Prepare the JX-10

### Connect the cables

![Cable 1 goes from the MIDI OUT of the JX-10 to the IN of the interface, cable 2 from the OUT of the interface to the MIDI IN of the JX-10](images/cables.svg)

The rule is simple: **an OUT always goes to an IN**.

- **Cable 1**: from **MIDI OUT** of the JX-10 to an **IN** of your interface. The JX-10 speaks.
- **Cable 2**: from an **OUT** of your interface to **MIDI IN** of the JX-10. The JX-10 listens.

Do not use the MIDI THRU of the JX-10: it only repeats what the JX-10 receives.

### Check the MIDI settings of the JX-10

The JX-10 has a list of MIDI functions. To change one:

1. Press the **MIDI** edit button.
2. Press **PARAM**, then turn the alpha dial until the function is shown.
3. Press **VALUE**, then turn the alpha dial to change it.

Set these functions:

| Function | Value |
|---|---|
| 15 CONTROL CHANNEL | A channel from 1 to 16, for example 1 |
| 13 UPPER CHANNEL | The same channel |
| 14 LOWER CHANNEL | The same channel |
| 16 PATCH PROGRAM CHANGE | ON |
| 21 SYSTEM EXCLUSIVE | ON |
| 22 SYSEX APR | ON |
| 23 SYSEX IPR | ON |
| 17 TONE CC | ON, needed for the NRPN transport only |

To keep these settings when the JX-10 is switched off, set its **Protect** switch to OFF, press **WRITE**, then **ENTER**. Set the
Protect switch back to ON.

## Understand the MIDI ports

This is the part where most people get lost. Take two minutes to read it: the rest is easy afterwards.

### What is a port?

A **MIDI port** is a door of your computer. MIDI messages come in or go out through it. An **input port** only lets messages in, and an
**output port** only lets them out. Your MIDI interface adds its own ports to your computer, often with the name of its brand.

A MIDI message is a small order, such as "play this note" or "open the filter". It is never a sound.

### Input for whom?

The words IN and OUT depend on who is speaking. SuperJX speaks **from the point of view of the computer**:

- **Output** is the way *out* of the computer. It leads to the **MIDI IN** of the JX-10.
- **Input** is the way *into* the computer. It comes from the **MIDI OUT** of the JX-10.

So the word changes at each end of the same cable. This is normal.

### The three ports of SuperJX

| In SuperJX | What it does | Connected to | Where |
|---|---|---|---|
| **Output** | SuperJX speaks to the JX-10 | MIDI IN of the JX-10 | Program and plugin |
| **Input** | SuperJX listens to the JX-10 | MIDI OUT of the JX-10 | Program and plugin |
| **Controller input** | SuperJX listens to you | Your keyboard or controller | Program only |

**You need both Output and Input.** Without the Output, nothing that you do reaches the JX-10. Without the Input, SuperJX does not
see the sound of the JX-10, nor what you change on its panel.

**The Controller input is optional.** Use it if you play the JX-10 from another keyboard. If you only play on the keys of the JX-10, leave
it on "None". It can never be the same port as the Input.

The plugin has no Controller input: your DAW already receives your keyboard and gives its notes to the plugin.

### Which name is which?

Your computer gives a name to each port. Here is what Windows shows with an audio interface, the RME Babyface, and a keyboard connected by USB,
the Novation ReMOTE SL. **Your names will be different**, but you will find the same kinds:

| Name in the list | What it is | Choose it for |
|---|---|---|
| Babyface Midi Port 1 | The MIDI sockets of the interface, where the cables of the JX-10 are | Input and Output |
| ReMOTE SL | The keyboard, by its USB cable | Controller input |
| MIDIIN2 (ReMOTE SL), MIDIOUT2... | More ports of the same keyboard, for special uses | Nothing |
| Microsoft GS Wavetable Synth | A small synthesizer inside Windows | Nothing |

If you do not know which name is the right one, unplug the USB cable of the device and look at the list again: its names are gone.

### The channel

Several instruments can share one cable. Each message therefore has a **channel**, a number from 1 to 16, like the channel of a
television. The **Control channel** of SuperJX must be the same as the function *15 CONTROL CHANNEL* of the JX-10. Otherwise, the
JX-10 does not listen.

## Set up the standalone program

![In the standalone program, your keyboard goes to the Controller input, and the Output and the Input go to the JX-10](images/ports-standalone.svg)

1. Close your DAW and any other program that uses MIDI.
2. Start SuperJX.
3. Open the menu **MIDI > Control channel** and choose the channel of your JX-10. Do this before you choose the ports.
4. Open **MIDI > Output** and choose the port that leads to the JX-10.
5. Open **MIDI > Input** and choose the port that comes from the JX-10. The input and the output often have the same name.

As soon as both ports are open, SuperJX loads the Patch A1 of the JX-10, and the window shows its sound. **If you have an edited sound on
the JX-10 that you want to keep, write it into its memory first.**

<img alt="The MIDI lines, at the top right of the window, once the three ports are chosen" src="images/midi-lines.png" width="328">

The MIDI lines at the top right show your ports: **IN** is the Input, **OUT** the Output, and **CTRL** the Controller input. A light in front of each one brightens when a message passes. You can also click these
lines to choose the ports: a tick shows the port in use.

<img alt="The menu of the MIDI lines in the standalone program: the JX-10 is on the Babyface, the ReMOTE SL plays" src="images/menu-standalone.png" width="357">

SuperJX remembers your choices for the next start. It then opens the same ports but loads nothing: press **UP** or **DOWN**, or choose
a Patch, to fill the window.

### Play from another keyboard

1. Open **MIDI > Settings...**
2. In **Controller input**, choose the port of your keyboard.
3. Leave **Playing channel** on "Same as control channel".
4. Click **OK**, then play: the JX-10 sounds.

<img alt="The settings of the standalone program, with the ReMOTE SL as Controller input" src="images/settings.png" width="656">

If your controller has knobs, the table of the same window links each parameter to a knob: choose the number of the knob, called CC, on the
line of the parameter.

## Set up the plugin

![In a DAW, the track gives its notes to SuperJX, which opens the ports of the JX-10 itself](images/ports-plugin.svg)

The plugin is an instrument: you put it on a track, as you would do with a virtual synthesizer. But the sound comes from the JX-10,
not from the DAW. To hear it in your mix, connect the audio outputs of the JX-10 to your audio interface, and record them on an audio
track.

**The plugin opens the MIDI ports of the JX-10 itself.** It does not go through the MIDI settings of your DAW. The DAW must therefore
leave these two ports alone. If it uses them, SuperJX shows **FAILED** in the MIDI lines.

### In every DAW

1. In the MIDI settings of the DAW, turn off the input and the output that are connected to the JX-10. Keep your other keyboards on.
2. Add SuperJX to a track, as an instrument, and open its window.
3. Click the MIDI lines at the top right of the window.
4. Choose the **Control channel** first, then the **Output** and the **Input** of the JX-10.
5. Play on the track: the JX-10 sounds.

<img alt="The menu of the MIDI lines in the plugin: there is no Controller input" src="images/menu-plugin.png" width="344">

Your ports are saved with your project, together with the whole sound. When you open the project again, SuperJX sends this sound to
the JX-10. It does not change the memory of the JX-10.

### FL Studio

1. Open **Options > MIDI Settings**.
2. In the list **Input**, select the port of the JX-10 and turn off **Enable**.
3. In the list **Output**, leave the port of the JX-10 without a port number.
4. Open **Options > Manage plugins**, click **Find installed plugins**, then add SuperJX to the **Channel rack**.

FL Studio does not pass the SysEx messages that the JX-10 needs. This is why SuperJX speaks to the JX-10 directly.

### Cubase

1. Open **Studio > Studio Setup > MIDI Port Setup**.
2. Deactivate the input and the output of the JX-10.
3. Add an instrument track, and choose SuperJX as its instrument.

The names of the menus can differ with the version of your DAW.

### Play, record and automate

- **Notes**: SuperJX sends the notes, the pedal, the pitch bend and the modulation of the track to the JX-10, on the control channel. This
  is why the Upper, Lower and control channels of the JX-10 must be the same.
- **Buffer**: a DAW gives its notes to a plugin in small groups, one for each audio buffer. For the best timing, choose a small buffer in
  the audio settings of the DAW, such as 128 or 256 samples.
- **Automation**: move a control in the window of SuperJX while the DAW records its automation. The names that start with "A" belong to
  the Upper Tone, those with "B" to the Lower Tone.
- **Export**: the JX-10 plays in real time. Record its audio on a track before you export your song: a fast export cannot play it.
- **One plugin for one JX-10**: a second SuperJX on the same output says that it is in use, and sends nothing.

## First steps

### Find your way in the window

A **Patch** of the JX-10 holds two **Tones**, which can play together. The window follows this order:

- **LOWER [B]**, in blue on the left: the first Tone;
- **UPPER [A]**, in orange on the right: the second Tone;
- **the Patch**, at the bottom: how both Tones are played together;
- **the main display**, at the top: the name and the number of the Patch, then the last parameter that you moved.

**Leave the mouse on the name of a control for one second**: a text tells what it does.

### Choose a sound

- Press **UP** or **DOWN**, between both Tones, to go to the next or the previous Patch, from A1 to H8.
- Or click the number of the Patch, at the right of its name, and choose it in the list. The number of a Tone works in the same way.

If you have changed the sound, SuperJX asks before it replaces it. If you do not want this question, click the MIDI lines and choose
**Confirm the loss of edits** to remove its tick.

### Change a sound

- Drag a slider, or click a key.
- For a small step, turn the big **alpha dial**: it moves the last parameter that you touched.
- **COPY** replaces a Tone by the other one, in the way of the arrow.
- **LINK** gives your next changes to both Tones.
- Double-click a name to change it. Press Enter to accept it, or Escape to give up.

### Keep your sound

What you change is **temporary** until you write it into the JX-10. If you choose another Patch or switch the JX-10 off, it is lost.

SuperJX cannot write it for you. On the JX-10:

1. Set the **Protect** switch to OFF.
2. Press **WRITE**, and turn the alpha dial until **WRITE VOICE** is shown.
3. Press **ENTER**. The Patch and both its Tones replace those in the memory.
4. Set the **Protect** switch back to ON.

**Take care**: several Patches can use the same Tone. If you write a Tone, it changes in all of them. The Tones 51 to 100 cannot be
replaced. To write to another place, choose WRITE PATCH, WRITE UPPER or WRITE LOWER instead.

## Something does not work

### The MIDI lines

| You see | What it means | What to do |
|---|---|---|
| **No input**, **No output** | No port is chosen | Click the line and choose one |
| **FAILED** | The port cannot be used | Click the line: the menu may tell why. See below |

<img alt="Both ports have failed: another program uses them" src="images/ports-failed.png" width="328">

The reason can be:

- **"is in use"**: another SuperJX already uses this port. Remove it, or choose another port.
- **"cannot be opened"**: another program probably uses this port. Close it, or turn the port off in your DAW, then choose the port again.
- **"is missing"**: the interface is not there. Connect it and switch it on.
- **"was disconnected"**: the interface was unplugged. Connect it again.

### I move a slider, and the JX-10 does not change

1. Is the **Output** chosen, and does its light brighten when you move the slider?
2. Does cable 2 go from the OUT of the interface to the MIDI IN of the JX-10?
3. Is the control channel the same in SuperJX and in the JX-10?
4. Are the functions 21 and 23 of the JX-10 on ON?

### I change something on the JX-10, and SuperJX does not follow

1. Is the **Input** chosen, and does its light brighten?
2. Does cable 1 go from the MIDI OUT of the JX-10 to the IN of the interface?
3. Are the functions 21, 22 and 23 of the JX-10 on ON?

If neither direction works, the two cables or the two ports are probably exchanged.

### The number of the Patch is "--"

SuperJX does not know which Patch is in use. Press **UP** or **DOWN**: the Patch A1 is loaded.

### The Patch does not change when I choose it

Check that the function 16 of the JX-10 is on ON, and that the control channel is the right one.

### The notes of my track do not sound

1. Is the **Output** open in the window of the plugin?
2. Are the functions 13, 14 and 15 of the JX-10 on the same channel?
3. Is the volume of the JX-10 up, and are its audio outputs connected?

### The sound arrives damaged, or parts of it are missing

Click the MIDI lines, open **Delay between messages**, and choose a longer delay. 20 ms suits most setups. Then choose **Send sound** in the
same menu, or choose the Patch again.

### The display says "NOT SENT: NEEDS SYSEX"

The transport is on NRPN, which carries the Tones only. Press the key **SYSEX** at the top right, then choose **Send sound** in the menu
of the MIDI lines.

### Some controls are grey

With NRPN, the Patch, the names and the copies are not available: press **SYSEX**. The keys UP and DOWN are grey if no output is open, or
if there is no Patch further in this direction.

### I still need help

Look at the [questions and problems already reported](https://github.com/xplorer2716/SuperJX/issues), or write a new one. Give your system,
your DAW, and the version of SuperJX: you find it in the window **About SuperJX...**, at the end of the menu of the MIDI lines.

## Glossary

**Automation**
: Movements of a control that the DAW records and plays again with the song.

**CC**
: Control change: the MIDI message of a knob, a wheel or a pedal. Each one has a number.

**Channel**
: Number from 1 to 16 in a MIDI message. An instrument only listens to its own channel.

**DAW**
: Music program that records and arranges, such as FL Studio or Cubase.

**MIDI**
: Language of electronic instruments. It carries orders, such as notes, but no sound.

**NRPN**
: Another way to send the parameters, for a connection that lets no SysEx through. It carries the Tones only.

**Patch**
: Complete sound of the JX-10: two Tones and the way they are played. There are 64, from A1 to H8.

**Plugin**
: Program that works inside a DAW. VST3 is the kind of plugin that SuperJX is.

**Port**
: Door of the computer for MIDI messages, in one direction only.

**SysEx**
: System exclusive: messages that only one model of instrument understands. SuperJX uses them for everything that belongs to the JX-10.

**Tone**
: One of the two layers of a Patch. The JX-10 has 100 Tones; you can replace the first 50.

---

SuperJX is free software under the GNU AGPL version 3 licence, without any warranty. Roland and the other names belong to their owners;
SuperJX is not made by Roland.
