# Changelog

All notable changes to this project will be documented in this file.

It holds no version: the notes of each [release](https://github.com/xplorer2716/SuperJX/releases), written by GitHub from the commits,
tell what changed since the previous one.

## Added

- Initial project structure.
- CMake build with strict warnings and tests that need no MIDI device.
- VST3 plugin and standalone program.
- Script `build-superjx-release-no-tests.bat`, which builds both on Windows without the tests.
- Editor window that can be resized from 75 % to 200 %, with the choice of the MIDI ports, of the control channel and of the
  transport (SysEx or NRPN).
- Editing of all the parameters of both Tones, side by side, LOWER [B] on the left and UPPER [A] on the right as on the JX-10, which follows the changes made on the synthesizer.
- Editing of all the parameters of the Patch, except with NRPN, which cannot carry them.
- Parts LOWER [B] and UPPER [A] of the Patch in the colours of their Tone; the keys that concern both Tones are white.
- Shape of each wave above its name, on the keys of the waveforms of the DCOs and of the LFO.
- Fine grain on the metal of the panel.
- Drawing of the envelopes of both Tones.
- Alpha dial, which changes the last parameter moved in the window, step by step.
- Fluorescent displays with the names of the Patch and of both Tones, and with the last edited value, in the look of a lit
  JX-10: blue-green light with a wide haze, visible unlit segments, dust on the glass.
- Entry of the names on their displays, after a double click, in capitals as on the JX-10. The Enter key applies the name; an entry
  that is still open is given up when another Patch or Tone is loaded.
- Numbers of the Patch and of both Tones at the right of their names, which follow the JX-10. A click opens the list, to load another
  Patch or Tone. A question comes first if an edit would be lost; the list, and the menu "Options" of the standalone program, can turn
  it off. If the answer of the JX-10 to a Patch chosen in the window is cut, SuperJX asks for this Patch a second time.
- Keys "UP" and "DOWN" of the group PATCH, between the Tones, which load the next and the previous Patch.
- Patch A1 loaded once both MIDI ports have been chosen and opened, if no sound is known nor edited.
- Copy of a Tone to the other one, after a confirmation, and link that gives the same changes to both.
- Standalone program without any audio device nor audio setting, with a menu bar: MIDI ports, control channel, transport,
  delay between messages and size of the window.
- The standalone program restores its MIDI settings (ports, control channel, transport, delay) and the size of its window at
  its start, and saves them at each choice.
- Parameters of both Tones and of the Patch listed by the host of the plugin, which can automate them: each change is sent to the JX-10,
  and the changes of the window and of the JX-10 are given to the host.
- The project of the host holds the whole sound and the MIDI settings, and gives them back: the sound is then
  sent to the JX-10. If its output cannot be opened, the menu of the connection state says why.
- Delay between messages also in the menu of the connection state, hence in the plugin, with a choice of 10 ms in all the menus.
- Notes, controllers, pitch bend and aftertouch of the track of the host sent to the JX-10 by the plugin.
- Command "Send sound" in the menu of the connection state: sends the whole sound to the JX-10.
- With NRPN chosen, no SysEx message leaves: what needs it, a project included, is kept and not sent. The main display then says
  "NOT SENT: NEEDS SYSEX", and the menu of the connection state gives the reason.
- Controller input in the standalone program, for a keyboard, a controller or a DAW: notes, controllers, program changes and
  clock are sent to the JX-10 at once, on a channel of their own if needed. The SysEx and NRPN parameter messages of a controller
  change the sound, the window and the JX-10.
- About window, from the menu "Help" of the standalone program and from the end of the menu of the connection state: version,
  addresses, licence, and the list of the third-party components. It names the Vecoven 3.x firmware.
- Version of each build derived from its commit, the same in the About window and in the properties of the Windows files.
- Help texts on the captions, the names, the numbers and the lines of the ports, when the pointer rests on them for one second.
- User manual, also as a PDF in each archive and beside the archives of each release.
- Icon of the standalone program.
- Archives for Windows, macOS (Apple silicon) and Linux, with the plugin and the program, in the releases of GitHub.
- On Windows, no Microsoft runtime to install.
- Window "MIDI > Settings..." in the standalone program: the three ports, the channels, the transport, the delay, "all notes off"
  before what would leave a note held, and a controller for each of the 117 parameters.
- The changes made on the JX-10 are followed by NRPN too.
- State of the MIDI ports printed beside their lights, with names cut to their width, in place of a fluorescent display. The light
  of a port brightens when a message passes. A click on these lines opens the menu of the ports, that of the controller included
  in the standalone program.

## Fixed

- The keys SAW and SQUARE of both DCOs show and send the wave of their name: they were exchanged.
- The split points show and send the notes of the JX-10, instead of notes 21 semitones away.
- The single program of the plugin has a name, which the VST3 validator asks for.

<!--
Sections to use (only those that apply):
## Added       for new features.
## Changed     for changes in existing functionality.
## Deprecated  for soon-to-be removed features.
## Removed     for now removed features.
## Fixed       for any bug fixes.
## Security    in case of vulnerabilities.
-->
