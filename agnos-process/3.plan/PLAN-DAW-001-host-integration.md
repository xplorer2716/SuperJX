# PLAN-DAW-001: Host integration

## Overview
SuperJX in a VST3 host: automation, sound saved in the project and sent again to the JX-10. Everything is tested with
simulated ports and a simulated host, without a JX-10. The points marked **Hardware** in FTR-DAW-001 stay open at its end.

The prototype that came before this plan is the standalone program (owner, 2026-12-25). It shows the access to the ports and the
messages, not what depends on a host: category (DEC-DAW-001), infinite tail (DEC-DAW-002) and ports opened inside a host
(DEC-DAW-007, DEC-MID-002). The owner checks these three in TASK-DAW-003, which the other tasks do not wait for. If one fails, the
category is a small change, the tail touches TASK-DAW-004, and the ports are the largest one, limited by DEC-MID-001.

## References
- **Requirements**: RQ-DAW-001 to RQ-DAW-017
- **ADRs**: ADR-DAW-001, ADR-MID-001, ADR-PRM-001, ADR-BLD-001, ADR-GUI-001, ADR-DSN-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-DAW-001: Run the VST3 validator
- **Tier**: L
- **Status**: Done
- **Description**: Validator of Steinberg compiled at its fixed tag and run by CTest on the built plugin, in the `plugin` preset only; correction of the program without a name that it finds.
- **Requirement refs**: RQ-DAW-016, RQ-BLD-001, RQ-BLD-006
- **ADR refs**: ADR-DAW-001 (DEC-DAW-011), ADR-BLD-001
- **Acceptance Criteria**:
  - Given the plugin of before this task, When the validator runs, Then its test fails.
  - Given the built plugin, When `ctest --preset plugin` runs, Then the validator runs and none of its tests fails.
  - Given `DEPENDENCIES.md`, When it is compared with the build file, Then the validator is in the table of the tests with the same version.
  - Given the `core` preset, When it is configured, Then the VST3 SDK is not downloaded.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 293 of 293, `core` 174 of 174, clean copy of `core` 174 of 174, none skipped. Without the name of the program, the validator fails with "Program 000: has no name" (46 passed, 1 failed); with it, 47 passed, 0 failed. `DependenciesTests.cpp` failed before the row of `DEPENDENCIES.md`. The clean copy of `core` holds no `vst3validator` folder. Linux only: Windows is checked by the push, macOS by hand.
- **Assumptions**: The program is named "SuperJX": the Patches of the JX-10 are not host programs. The test that expects an empty name is changed, since this expectation is what the validator refuses. The validator is built in a project of its own, since its build files change global settings.

### TASK-DAW-002: Expose the host parameters
- **Tier**: L
- **Status**: Done
- **Description**: The 117 host parameters, made from the descriptions, with their names, texts, starting values and permanent identifiers, listed in a file of the repository. They do not act on the sound yet.
- **Requirement refs**: RQ-DAW-001, RQ-DAW-002, RQ-DAW-003, RQ-DAW-010
- **ADR refs**: ADR-DAW-001 (DEC-DAW-003, DEC-DAW-004), ADR-PRM-001 (DEC-PRM-003)
- **Acceptance Criteria**:
  - Given the plugin, When its parameters are listed, Then there are 88 Tone parameters and 29 Patch parameters, all automatable, with different names, and no Tone number.
  - Given the recorded list, When an identifier is removed, changed or added without being recorded, Then a test fails and names it.
  - Given the 117 identifiers, When their VST3 numbers are computed, Then all are different.
  - Given each value of each parameter, When the host asks for its text, Then it is that of the JX-10 (`displayText`), or the name of the key mode or the range in semitones.
  - Given a new plugin, When its parameters are listed and it is deleted, Then no port is opened.
- **Dependencies**: TASK-DAW-001
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 298 of 298 (VST3 validator included, 0 failed), `core` 176 of 176, clean copy of `core` 176 of 176, none skipped. `HostParametersTests.cpp` failed before the code (117 identifiers missing). The recorded list was made from the data file by a script apart from the plugin, and agrees with it. No port opened: `ProcessorTests.cpp`.
- **Assumptions**: The parameters of a Patch have no prefix in their name. A stepped parameter is a list of its steps; a raw value between two steps is that of the step that the JX-10 uses (RQ-PRM-004). The recorded list (`tests/plugin/host_parameters.txt`) also holds the values, whose order is a part of the meaning: a shift goes from -24 to +24. A typed text that no value has changes nothing.

### TASK-DAW-003: Try the plugin in real hosts
- **Tier**: M
- **Status**: Done
- **Description**: Short procedure for FL Studio and Cubase on Windows, without a JX-10: a virtual MIDI port and a MIDI monitor take its place. Done by the owner after TASK-DAW-002, then again after TASK-DAW-007.
- **Requirement refs**: RQ-DAW-001, RQ-DAW-004 to RQ-DAW-007, RQ-DAW-013, RQ-DAW-016
- **ADR refs**: ADR-DAW-001 (DEC-DAW-001, DEC-DAW-002, DEC-DAW-007), ADR-MID-001 (DEC-MID-002)
- **Acceptance Criteria**:
  - Given each host, When it scans its plugins, Then SuperJX is found as an instrument, can be added to a track and shows its window.
  - Given a port chosen in the window, When a control is moved, Then the monitor shows the SysEx message.
  - Given the automation menu of each host, When it is opened, Then the 117 parameters can be told apart.
  - Given the second trial, When automation is played after one minute of silence, then the project is saved, closed and opened again, Then the monitor shows the automated values, then the three messages of the sound.
- **Dependencies**: TASK-DAW-002; TASK-DAW-007 for the last criterion
- **Assignee**: Human (procedure written by the AI)
- **Verification**: Procedure written: `docs/host-trial.md`. 2026-12-28: the owner reports that the plugin works in FL Studio 20.8 Producer Edition on Windows, with the JX-10, once FL Studio does not use the MIDI ports of SuperJX, and that FL Studio sees the moves made in its window. 2026-12-29: the owner reports the whole task done and correct.
- **Assumptions**: The tasks of the code being done, one trial replaces both. The owner has both hosts on Windows. A virtual port is shared by several programs, which a real one may not be: the port taken by the host is not covered.

### TASK-DAW-004: Send the changes of the host
- **Tier**: L
- **Status**: Done
- **Description**: Mailbox without lock written by the audio thread, read by the sending thread while an output is open and by a timer of the message thread otherwise; the window shows the new values.
- **Requirement refs**: RQ-DAW-004, RQ-DAW-014, RQ-DAW-015, RQ-DAW-002
- **ADR refs**: ADR-DAW-001 (DEC-DAW-005, DEC-DAW-012), ADR-MID-001 (DEC-MID-003, DEC-MID-004, DEC-MID-006)
- **Acceptance Criteria**:
  - Given an open output, When the host sets "B Resonance" to 80, Then one message for Tone B is sent, and the window shows 80.
  - Given the A+B link on, When the host sets "A Resonance" to 80, Then Tone B is unchanged and nothing is sent for it.
  - Given the key mode set to T-Voice by the host, When it is sent, Then `18H` is `00H` and `33H` is `02H`.
  - Given no open output, When the host changes a value, Then the session holds it.
  - Given an output blocked for 5 s, When 10 000 callbacks bring 117 changes each, Then they allocate nothing and do not wait.
  - Given 10 parameters changed at each callback during 10 s of a simulated clock, When the messages are read, Then none waits more than 280 ms and the last value of each is sent.
- **Dependencies**: TASK-DAW-002
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 304 of 304, `core` 180 of 180, clean copy of `core` 180 of 180, none skipped. The tests did not compile before the code (no interface for the host). `HostChangesTests.cpp`: one message with the link on, `18H`=`00H` and `33H`=`02H`, limits of 70 and 280 ms kept during 10 s of a simulated clock. `HostAutomationTests.cpp`: 10 000 callbacks of 117 changes end while the output is still blocked, with 0 allocation. On the Mac of GitHub, the messages leave every 100 ms instead of 23 ms (TASK-CIN-003): the limits of RQ-DAW-015, checked with a simulated clock, are not proven on macOS. The window is told by the same path as for a value of the synthesizer, whose display `ToneColumnTests.cpp` checks; not seen in a real host.
- **Assumptions**: The `editor` layer gets the changes through an interface of its own, without JUCE. The locks that JUCE itself takes around its parameters are outside RQ-DAW-014. The blocked output is released by the test after the callbacks, not after 5 s: they would not end otherwise.

### TASK-DAW-005: Report the changes to the host
- **Tier**: L
- **Status**: Done
- **Description**: Values changed by the user or by the synthesizer given to the host from the message thread, with their gestures, and their echo ignored for one second; the project marked as modified for what has no parameter.
- **Requirement refs**: RQ-DAW-005, RQ-MID-008
- **ADR refs**: ADR-DAW-001 (DEC-DAW-010), ADR-MID-001 (DEC-MID-004)
- **Acceptance Criteria**:
  - Given an IPR message received for Tone A, When it is applied, Then the host is given this value once, between a start and an end of gesture.
  - Given values 10, 20 and 30 received from the synthesizer, When the host gives them back later, Then the value stays 30 and nothing is sent.
  - Given a value that the host sets by itself during this second, When it differs from those given, Then it is applied.
  - Given a raw value between two steps received, When the host gives its step back, Then the raw value is unchanged.
  - Given a change that came from the host, When it is applied, Then it is not given back.
  - Given a Tone renamed or a Tone number changed, When it is told, Then the host is told that the project is modified.
- **Dependencies**: TASK-DAW-004
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 307 of 307, `core` 180 of 180, clean copy of `core` 180 of 180, none skipped. `HostReportTests.cpp` checks each criterion with a simulated host and clock; 13 of its checks failed before the code. Not seen in a real host (TASK-DAW-003).
- **Assumptions**: With the link on, both Tones are reported. An echo that is read late, after a blocked sending, is still ignored. Another raw value of the same step is told as a modified project. Each change has its own gesture, a drag of the mouse included.

### TASK-DAW-006: Save the sound in the project
- **Tier**: L
- **Status**: Done
- **Description**: JSON text with the format number, the ROM family, the bytes of both Tones and of the Patch, and the MIDI settings; the whole text is checked before any value changes. Reading restores the sound and sends nothing yet.
- **Requirement refs**: RQ-DAW-006, RQ-DAW-007, RQ-DAW-012, RQ-SYX-007
- **ADR refs**: ADR-DAW-001 (DEC-DAW-006, DEC-DAW-009), ADR-STA-001 (DEC-STA-005)
- **Acceptance Criteria**:
  - Given Tone A whose byte `17H` is `55H`, When the state is saved then loaded in a new plugin, Then all the bytes of the sound are identical.
  - Given a change that still waits to be sent, When the state is saved, Then it holds the new value.
  - Given `33H` unknown, When the state is saved then loaded, Then it is still unknown.
  - Given a state saved with an output and channel 5, When it is loaded, Then they are chosen again, by identifier, else by name if one port only has it.
  - Given a state cut at any place, of a later format, of another ROM family or with a byte above 127, When it is loaded, Then no value changes, nothing is sent and the reason is kept for the window.
  - Given a loaded state, When the host reads its parameters, Then they have the values of the sound.
- **Dependencies**: TASK-DAW-005
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 312 of 312 (VST3 validator included), `core` 180 of 180, clean copy of `core` 180 of 180, none skipped. `ProjectStateTests.cpp` checks each criterion, the cut at every place included. The code was written before their first run: five faults put in it afterwards were all found, then removed. The choice of a port by its name is checked by `ProjectSendingTests.cpp` (TASK-DAW-007). Since that task, an unknown value stays unknown only if the sound is not sent.
- **Assumptions**: The settings are written by `MidiSettings`, as in the standalone program. A host can ask for the state from another thread: the session gives the whole sound under its lock. The state is set on the message thread, as the VST3 interface says. A loaded sound is unconfirmed and forgets the received program numbers. A choice of MIDI settings also marks the project as modified, else the host could close it without saving the port.

### TASK-DAW-007: Send the reloaded sound
- **Tier**: L
- **Status**: Done
- **Description**: The whole sound queued in one operation after a state is loaded and its output opened, the reason kept when it cannot be sent, and the command "Send sound" with this reason in the menu of the connection state.
- **Requirement refs**: RQ-DAW-008, RQ-DAW-009, RQ-DAW-010, RQ-DAW-011, RQ-DAW-013, RQ-DAW-017
- **ADR refs**: ADR-DAW-001 (DEC-DAW-008, DEC-DAW-009), ADR-MID-001 (DEC-MID-003), ADR-GUI-001, ADR-DSN-001
- **Acceptance Criteria**:
  - Given a saved state, When it is loaded with its output available, Then the APR messages of the Patch, of Tone A and of Tone B leave in this order, with SysEx or with NRPN chosen, and no message of operation `34` or `37` nor program change.
  - Given waiting changes, or two states loaded before the first message leaves, When the queue is emptied, Then only the last sound is sent.
  - Given an output that refuses to open, When a state is loaded, Then the sound is complete, the menu names the port and the reason, and nothing waits; When the port is available and "Send sound" chosen, Then the three messages leave.
  - Given two plugins set to the same output, When both are reloaded, Then only the first one sends and the second reports "in use".
  - Given a new plugin or the standalone program, When an output is chosen or restored, Then nothing is sent.
- **Dependencies**: TASK-DAW-006
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 318 of 318 (VST3 validator included), `core` 181 of 181, clean copy of `core` 181 of 181, none skipped. `WholeSoundTests.cpp`, `ProjectSendingTests.cpp` and `ConnectionPanelTests.cpp` check each criterion with simulated ports, and failed before the code. Windows: 318 of 318 for `f105fdd`, VST3 validator included (run 51818915686), after two corrections of what MSVC refuses. Not checked on a JX-10 nor in a real host.
- **Assumptions**: Unknown values of the Patch become 0 when it is sent, as in RQ-PAT-004. The menu uses the existing components and tokens. A project without an output reports nothing. If the output disappears while the three messages leave, the connection state says so, but the menu does not say that the sound is incomplete.

### TASK-DAW-008: Send the playing of the host
- **Tier**: L
- **Status**: Done
- **Description**: Notes, controllers, pitch bend and aftertouch of the host sent to the JX-10 as soon as the host gives them, and end of the held notes. Asked by the owner on 2026-12-29.
- **Requirement refs**: RQ-DAW-018, RQ-DAW-019, RQ-DAW-020, RQ-DAW-014, RQ-DAW-016
- **ADR refs**: ADR-DAW-001 (DEC-DAW-013, DEC-DAW-014), ADR-STA-002 (DEC-STA-007)
- **Acceptance Criteria**: those of RQ-DAW-018 to RQ-DAW-020.
- **Dependencies**: TASK-DAW-003
- **Assignee**: AI, except the trial in FL Studio and Cubase with the JX-10 (owner)
- **Verification**: 7 tests seen failing before the code, then `plugin` 432 of 432, VST3 validator included, and clean copy of `core` 231 of 231, none skipped. The first run of the copy failed one test of a real delay (RQ-STA-015) while the plugin was being compiled; alone, it passed 15 times. `check_document.py`: no fault. 2026-12-30: the owner reports that the plugin plays the JX-10 with what it is given. Tried by the owner in FL Studio, the pedal and the pitch bend included. In Cubase, a port that Cubase uses is shown as FAILED in SuperJX; the playing from a track of Cubase was not reported.
- **Assumptions**: The program changes of the host are not sent. The control channel is used, as by the controller input at first.
