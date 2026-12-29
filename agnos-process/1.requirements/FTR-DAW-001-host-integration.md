# FTR-DAW-001: Host integration

## Overview
Behaviour of the SuperJX plugin inside a VST3 host: automatable parameters, sound saved in the project, sound sent
again to the JX-10 when the project is opened. Source: `spec_jx10_editor_vst3.md` sections 4.4 (D1 to D3), 7 and 10.

A host is simulated in the automated tests. What only a real host or a real JX-10 can prove is marked
**Real host** or **Hardware** in the rationale of each requirement.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: JX-10 owners who work in a DAW; the VST3 host

---

## Functional Requirements

### RQ-DAW-001: Automation of Tone parameters
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The plugin SHALL give the host each of the 44 Tone parameters twice, once for Tone A and once for Tone B, as automatable parameters whose name starts with the Tone.
- **Rationale**: Specification D1. The name starts with "A" or "B" because hosts cut long names. **Real host**: the 88 parameters are listed, and their names can be told apart, in the automation menu.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the plugin, When its parameters are listed, Then there are 88 Tone parameters, 44 for each Tone, all automatable and with different names.
  - Given "A LPF Cutoff" and "B LPF Cutoff", When the host sets the first to 64, Then "B LPF Cutoff" is unchanged.
- **Dependencies**: RQ-PRM-002, RQ-TON-001

### RQ-DAW-002: Automation of Patch parameters
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The plugin SHALL give the host the Patch parameters as 29 automatable parameters, the key mode and the bend range being one parameter each, the Tone numbers being excluded.
- **Rationale**: Specification D1 does not limit automation to Tones. Key mode and bend range use two SysEx numbers each (RQ-PAT-002, RQ-PAT-003). A Tone number (`1DH`, FACT-VEC-226, and `26H`) selects another Tone of the memory, which would replace the sound of the project.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given the plugin, When its parameters are listed, Then there are 29 Patch parameters and no Tone number.
  - Given the key mode set to T-Voice by the host, When it is sent, Then `18H` is `00H` and `33H` is `02H`.
- **Dependencies**: RQ-PRM-003, RQ-PAT-002, RQ-PAT-003

### RQ-DAW-003: Permanence of automation identifiers
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: Each host parameter SHALL keep the same identifier and the same meaning in all the later versions of SuperJX.
- **Rationale**: Specification D1 and section 10: a project saved with one version must play its automation in the next one. VST3 forbids changing the assignment of an identifier.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the list of identifiers recorded in the repository, When a build removes or changes one of them, Then a test fails and names it.
  - Given all the host parameters, When their VST3 numbers are computed, Then all are different.
- **Dependencies**: RQ-PRM-001

### RQ-DAW-004: Sending of host changes
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the host changes a parameter, SuperJX SHALL change and send this parameter only, even if the A+B link is on.
- **Rationale**: Specification D1. VST3 forbids an automated parameter from changing another one; the link acts when the user edits, and both Tones are then reported to the host (RQ-DAW-005). This limits RQ-TON-003 to the changes made by the user. **Real host**: automation is followed while playing, also after a long silence.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an open output, When the host sets "B Resonance" to 80, Then one message for Tone B is sent.
  - Given the A+B link on, When the host sets "A Resonance" to 80, Then Tone B is unchanged and no message is sent for it.
- **Dependencies**: RQ-DAW-001, RQ-MID-006, RQ-TON-003

### RQ-DAW-005: Report of changes to the host
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user or the synthesizer changes the sound, the plugin SHALL give the new parameter values to the host, or tell it that the project is modified if the change has no host parameter.
- **Rationale**: Without it, the host records no automation (D1) and may close the project without saving the sound (D2, N1). A value given to the host comes back through the audio thread: it must not start a loop (specification M5). **Real host**: a movement on the JX-10 or the PG-800 is recorded as automation, and the project is marked as modified after a Tone is renamed.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an IPR message received for Tone A, When it is applied, Then the host is given this value once.
  - Given values 10, 20 and 30 received from the synthesizer, When the host gives them back later, Then the value stays 30 and no message is sent.
  - Given a Tone renamed, When the name is accepted, Then the host is told that the project is modified.
- **Dependencies**: RQ-DAW-001, RQ-MID-007, RQ-MID-008

### RQ-DAW-006: Sound saved in the project
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the host asks for the state of the plugin, SuperJX SHALL give the complete sound: the 59 bytes of each Tone and the 53 bytes of the Patch.
- **Rationale**: Specification D2. The bytes that no parameter describes are included (RQ-SYX-007), as are names and Tone numbers; the host parameters alone would lose them. The state is the one of SuperJX: an edit that the JX-10 did not transmit is not in it. **Real host**: a project saved, closed and opened again gives the same sound.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given Tone A whose byte `17H` is `55H`, When the state is saved then loaded in a new plugin, Then all the bytes of both Tones and of the Patch are identical.
  - Given a change that still waits to be sent, When the state is saved, Then it holds the new value.
  - Given `33H` unknown, after a Patch received with 51 data bytes, When the state is saved then loaded, Then it is still marked as unknown.
- **Dependencies**: RQ-SYX-003, RQ-SYX-004, RQ-SYX-007

### RQ-DAW-007: MIDI settings saved in the project
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the host gives back a saved state, SuperJX SHALL select the MIDI input, the MIDI output, the control channel, the transport and the delay between messages that were saved with it.
- **Rationale**: Without a port and a channel, the sound cannot be sent on reload (D3). The system identifier of a port can change with the USB socket or the computer, so its name is saved too. The choice of the confirmation is saved with them (RQ-SYC-006).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a state saved with an output and channel 5, When it is loaded, Then this output is opened and the messages use channel 5.
  - Given a state saved with a delay of 10 ms, When it is loaded, Then the session uses this delay.
  - Given a saved identifier that no longer exists and one port with the saved name, When the state is loaded, Then this port is opened.
- **Dependencies**: RQ-MID-001, RQ-MID-002

### RQ-DAW-008: Sound sent on project reload
- **Category**: Functional
- **EARS Type**: Complex
- **Statement**: WHILE SysEx is chosen and the output is open, WHEN the host gives back a saved state, SuperJX SHALL send the whole Patch (RQ-PAT-004), the APR message of Tone A, then that of Tone B.
- **Rationale**: Specification D3. The Patch leaves first, as when the JX-10 sends its own sound (FACT-VEC-158, FACT-VEC-203): it holds the Tone numbers, which could make the JX-10 reload its own Tones. With NRPN chosen, nothing is sent and the user is warned (RQ-GUI-021), as decided by the owner on 2026-12-26: NRPN has neither names nor Patch parameters, and the way to the JX-10 may not carry SysEx (RQ-MID-002, RQ-MID-004). A host can give several states in a row. **Hardware**: the order, and menus 21, 22 and "SYSEX IPR" set to receive (FACT-VEC-157, FACT-VEC-336). **Real host**: the moment at which each host gives the state.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a saved state with `33H` and `34H` known, When it is loaded, Then three messages leave in the stated order.
  - Given NRPN saved with the state, When it is loaded, Then the sound is complete, no message leaves, and the reason is reported.
  - Given this sound not sent, When SysEx is then chosen, Then nothing leaves before the user asks for it (RQ-DAW-017).
  - Given two states loaded before the first message leaves, When the queue is emptied, Then only the second sound is sent.
  - Given parameter changes that wait, When a state is loaded, Then they are not sent.
- **Dependencies**: RQ-DAW-006, RQ-DAW-007, RQ-PAT-004, RQ-SYX-003, RQ-MID-002, RQ-MID-004, RQ-MID-005, RQ-GUI-021

### RQ-DAW-009: Preservation of the synthesizer memory
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The plugin SHALL use only APR (`35`) and IPR (`36`) messages to send the sound of a project.
- **Rationale**: Specification D3. Only a bulk dump (`37`) is described as replacing the memory (FACT-MKE-069, OCR text, MKS-70); edited data stays temporary until a writing procedure on the front panel (FACT-MKE-034, OCR text, MKS-70; FACT-VEC-114). A program number (`34`) would select another sound. No JX-10 document states that an APR message leaves the memory intact. **Hardware**: compare two bulk dumps, before and after a reload.
- **Priority**: Must
- **Acceptance Criteria**: Given any saved state, When it is loaded, Then no message of operation `34` or `37` and no program change is sent.
- **Dependencies**: RQ-DAW-008

### RQ-DAW-010: Silence without a saved state
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the plugin is created without a state given by a host, THEN SuperJX SHALL send no message to the synthesizer before an action of the user.
- **Rationale**: A host creates the plugin to scan it, and a user adds it to an empty project: sending an initial sound would erase the unsaved edits of the JX-10. The standalone application is not a project: its start sends nothing either.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a new plugin, When it is created, its parameters are listed and it is deleted, Then no port is opened.
  - Given a new plugin, When the user chooses an output without an input, Then no message is sent before a change; with both, RQ-SYC-009 applies.
  - Given the standalone application with a saved output, When it starts, Then no message is sent.
- **Dependencies**: RQ-MID-009

### RQ-DAW-011: Reload without an available output
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the saved output cannot be opened, THEN SuperJX SHALL keep the sound of the project, report that it was not sent, and send it only when the user asks for it.
- **Rationale**: The JX-10 can be off, or its port taken by the host (specification section 7). A sound sent later without a request would replace what the user is playing. **Real host**: message shown when the host itself uses the port.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an output that refuses to open, When a state is loaded, Then the sound is complete, the report names the port and the queue is empty.
  - Given this output now available, When the user asks for sending, Then the messages of RQ-DAW-008 leave.
- **Dependencies**: RQ-DAW-008, RQ-MID-009, RQ-MID-010

### RQ-DAW-012: Rejection of an unreadable state
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a saved state is damaged or comes from an unknown later format, THEN SuperJX SHALL keep the current sound, report the reason and send nothing.
- **Rationale**: Specification N1; a sound read by half would be sent and then saved over the good one.
- **Priority**: Must
- **Acceptance Criteria**: Given a state cut in its middle, or a state of a later format, When it is loaded, Then no value changes, no message is sent and the reason is reported.
- **Dependencies**: RQ-DAW-006

### RQ-DAW-013: Single plugin per MIDI output
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a plugin is set to a MIDI output already used by another SuperJX plugin of the same process, THEN it SHALL report that the output is in use, keep its sound and send nothing.
- **Rationale**: A JX-10 has one sound being edited: two plugins would replace each other's sound at each reload, and double the rate of messages (RQ-MID-005). **Real host**: a duplicated track shows the message.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given two plugins set to the same output, When both are reloaded, Then only the first one sends and the second reports "in use".
  - Given the first plugin removed, When the user chooses the output again in the second, Then it is opened.
- **Dependencies**: RQ-MID-005, RQ-MID-010, RQ-DAW-011

### RQ-DAW-017: Sound sending on request
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user chooses "Send sound" in the menu of the connection state, SuperJX SHALL send the whole sound as on the reload of a project (RQ-DAW-008).
- **Rationale**: RQ-DAW-011 lets the user ask for the sending, and no command did it. The menu of RQ-GUI-014 is where the user goes when the port has failed: the reason why the sound of the project was not sent is written there too, the display having no room for it.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an open output, When "Send sound" is chosen, Then the messages of RQ-DAW-008 leave in the same order.
  - Given no open output, When the menu opens, Then "Send sound" is unavailable.
  - Given NRPN chosen, When the menu opens, Then "Send sound" is unavailable and a line says that it needs SysEx.
  - Given a project whose sound was not sent, When the menu opens, Then a line gives the reason, with the name of the port if it is the cause, until the sound is sent.
- **Dependencies**: RQ-MID-004, RQ-DAW-008, RQ-DAW-011, RQ-GUI-013, RQ-GUI-014, RQ-GUI-015, RQ-DSN-003, ADR-DSN-001

### RQ-DAW-018: Transmission of the playing of the host
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the host gives the plugin a note, a pitch bend, an aftertouch or a controller other than 6, 38 and 96 to 101, SuperJX SHALL send it to the synthesizer output on the control channel, without any other change.
- **Rationale**: Asked by the owner on 2026-12-29, who saw that the notes of the track do not reach the JX-10: a musician expects an instrument to play, and FL Studio cannot play the JX-10 itself, since its ports must be left to SuperJX. Same channel as the controller input at first (RQ-STA-005); the plugin has no playing channel of its own yet. The excluded controllers carry NRPN and RPN values, which would change the sound of the JX-10 without SuperJX. A program change is not sent: it would load a Patch without the question of RQ-SYC-005. The notes of an export faster than real time are dropped, since they could not be played in time.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given control channel 5 and an open output, When the host gives a note 60 of velocity 100 on channel 1, then its end, Then both leave on channel 5.
  - Given an open output, When the host gives controller 1, controller 64, a pitch bend and an aftertouch, Then they leave in the same order.
  - Given an open output, When the host gives a program change, a SysEx message, a clock or controller 99, 98 or 6, Then nothing leaves.
  - Given no open output, When the host gives notes and an output is then opened, Then none of them leaves.
  - Given parameter changes that wait, When a note arrives, Then it leaves before them.
  - Given an export faster than real time, When the host gives notes, Then none leaves.
  - **Real host and hardware**: Given a track of FL Studio and of Cubase, When it is played, Then the JX-10 plays its notes, its pedal and its pitch bend.
- **Dependencies**: RQ-STA-005, RQ-STA-015, RQ-MID-001, RQ-DAW-014, RQ-DAW-020, ADR-DAW-001, ADR-STA-002

### RQ-DAW-019: End of the notes held by the host
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the output is closed or changed, the control channel changes, the plugin is removed, or messages of the host are lost, SuperJX SHALL first send the end of each note that the host holds, and release its hold pedal if it is down.
- **Rationale**: The end given later by the host would go elsewhere, and the note would sound for ever. Each note is ended by its own message, since no readable document says that the JX-10 knows "all notes off" (FACT-VEC-165).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given notes 60 and 64 held and the pedal down, When the output is closed, Then both ends and the pedal at 0 leave before it is closed.
  - Given a note held on channel 1, When channel 2 is chosen, Then its end leaves on channel 1.
  - Given a note already ended, When the output is closed, Then nothing leaves for it.
- **Dependencies**: RQ-DAW-018, RQ-STA-012, RQ-MID-001

---

## Non-Functional Requirements

### RQ-DAW-014: Audio thread load
- **Category**: Non-Functional
- **NFR Type**: Performance
- **EARS Type**: Ubiquitous
- **Statement**: The audio callback of the plugin SHALL hand over the changes and the playing of the host without allocating memory, waiting for a lock of SuperJX or calling a MIDI device.
- **Metric**: 0 allocation, 0 lock and 0 device call during 10 000 callbacks with 117 changes each
- **Measurement Method**: Automated test that counts the allocations and uses an output that blocks for 5 s; review of the code for the locks
- **Priority**: Must
- **Acceptance Criteria**: Given an output blocked in a sending, When the callback receives 117 changes, Then it returns without waiting and without allocation.
- **Dependencies**: RQ-DAW-004, RQ-MID-011

### RQ-DAW-015: Delay of automated changes
- **Category**: Non-Functional
- **NFR Type**: Performance
- **EARS Type**: State-driven
- **Statement**: WHILE the host changes N parameters continuously, SuperJX SHALL send a new value of each of them at least once every N + 2 sending periods, a period being the delay plus the duration of one message on the cable.
- **Rationale**: The delay starts at the end of the previous message (RQ-MID-005): counted in delays alone, the limit could not be met beyond 12 parameters. The key mode and the bend range count twice, since they use two messages each (RQ-DAW-002).
- **Metric**: With a delay of 20 ms and messages of 10 bytes, hence a period of 23.2 ms: at most 70 ms for 1 parameter, 280 ms for 10
- **Measurement Method**: Automated test with a simulated clock. The delay felt with a real host and the JX-10 is measured by ear or by recording
- **Priority**: Should
- **Acceptance Criteria**: Given 10 parameters changed at each callback during 10 s, When the sent messages are read, Then no parameter waits more than 280 ms and the last value of each one is sent.
- **Dependencies**: RQ-DAW-004, RQ-MID-005, RQ-MID-006

### RQ-DAW-016: Acceptance by VST3 hosts
- **Category**: Non-Functional
- **NFR Type**: Portability
- **EARS Type**: Ubiquitous
- **Statement**: The plugin SHALL pass the VST3 validator of Steinberg and be listed, loaded and opened by each host of the validation list.
- **Metric**: 0 failed test in the validator; 100 % of the hosts of the list, which holds at least two different ones
- **Measurement Method**: Validator of the VST3 SDK 3.8.0 at each build; manual procedure in each **real host**, whose list the owner chooses, since the specification targets no particular DAW
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the built plugin, When the validator runs, Then no test fails.
  - Given a host of the list, When it scans its plugins, Then SuperJX is found, can be added to a track and shows its window.
- **Dependencies**: RQ-BLD-002

### RQ-DAW-020: Delay of the playing of the host
- **Category**: Non-Functional
- **NFR Type**: Performance
- **EARS Type**: State-driven
- **Statement**: WHILE the host plays, SuperJX SHALL send each message as soon as the host gives it, without waiting for its place in the audio block, at most 2 ms after the call of the host or after the end of the message being sent if it is later.
- **Rationale**: Asked by the owner on 2026-12-29: no latency may be added to the notes, already late by one audio block of the host. Waiting for the place of each note in its block would keep the rhythm of a track exact, but would add up to one more block to what is played live. The notes of one block therefore leave together: with a long block, the rhythm is rounded to it, and a short one, such as 256 samples, is to be advised. A note lasts 1 ms on the cable, and a whole Tone being sent holds the notes for 21 ms.
- **Metric**: At most 2 ms at P99
- **Measurement Method**: Automated test of the times asked for with a simulated clock; the delay felt is judged on the JX-10
- **Priority**: Must
- **Acceptance Criteria**: Given a block with notes at the samples 0 and 240, When the sending thread asks for its messages, Then both are given at once in their order, and the thread asks again after 1 ms at most.
- **Dependencies**: RQ-DAW-018, RQ-STA-015
