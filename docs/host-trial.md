# Trial of the plugin in a host, without a JX-10

<!-- TASK-DAW-003: RQ-DAW-001, RQ-DAW-004 to RQ-DAW-008, RQ-DAW-011, RQ-DAW-013, RQ-DAW-016, RQ-DAW-017, ADR-DAW-001 -->

For FL Studio and Cubase on Windows. A virtual MIDI port takes the place of the cable, and a MIDI monitor that of the JX-10.
About 15 minutes for each host. Write down the version of the host.

## Before

1. Build the plugin and copy `SuperJX.vst3` to the VST3 folder, as in [README.md](../README.md).
2. Create one virtual port, with loopMIDI for example. It is called "the port" below.
3. Open the input side of the port in a monitor that shows SysEx, such as MIDI-OX.
4. In the host, do not enable the port: SuperJX opens it by itself.

## In each host

| # | Do | Expect |
|---|---|---|
| 1 | Scan the plugins, add SuperJX to a track, open its window | It is an instrument, and its window opens |
| 2 | Look at the monitor after choosing the port as the MIDI output, in the menu of the connection state | "OUT" and the name of the port in the window, nothing in the monitor |
| 3 | Move "Resonance" of Tone A | `F0 41 36 00 24 20 01 23 xx F7` for each value |
| 4 | Open the list of the parameters to automate | 117 parameters: "A ...", "B ...", and those of the Patch without a letter |
| 5 | Record an automation of "A Resonance" by moving it in the window, then play it | The movement is recorded; at playback the monitor shows the same messages, and the slider moves |
| 6 | Stop, wait one minute, play the automation again | The messages come as before: the host has not put the plugin to sleep |
| 7 | Rename Tone A, then look at the title of the project | The host shows that the project is modified |
| 8 | Save, close, clear the monitor, open the project again | Same sound, same name, same port. Three long messages: `F0 41 35 00 24 30 01 ...`, `F0 41 35 00 24 20 01 ...`, `F0 41 35 00 24 20 02 ...` |
| 9 | Duplicate the track | The second plugin says "FAILED"; its menu says "Project sound not sent: ... is in use" |
| 10 | Remove the first track, choose the port again in the second plugin, then "Send sound" | The three long messages |

A host can give the state several times when it opens a project: the three messages can then come more than once. Write down how
many times.

## To report

For each host: its version, the number of each step that differs, and what was seen. A copy of the monitor helps for steps 3, 5 and 8.

Not covered: a real MIDI interface that the host also uses, and what a JX-10 does with these messages.
