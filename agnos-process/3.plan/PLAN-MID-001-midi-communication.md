# PLAN-MID-001: Live exchange with the JX-10

## Overview
Sending of edits to the JX-10 at a limited rate, following of the changes made on it, and behaviour of the Tones and of
the Patch being edited, tested without hardware. It follows PLAN-BLD-001 and has no user interface: the display waits
for the design system. The points marked "to be validated on the hardware" in the requirements stay open at its end.

Order: `src/midi` (TASK-MID-001 to TASK-MID-003), `src/midi_juce` (TASK-MID-004), then `src/editor` (TASK-MID-005,
TASK-MID-006, TASK-TON-001, TASK-PAT-001); then TASK-MID-007, asked by the owner before the editor window,
then TASK-MID-008 to TASK-MID-010, from what it showed.

## References
- **Requirements**: RQ-MID-001 to RQ-MID-014, RQ-TON-001 to RQ-TON-004, RQ-PAT-001 to RQ-PAT-005
- **ADRs**: ADR-MID-001, ADR-BLD-001, ADR-PRM-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-MID-001: Add simulated ports
- **Tier**: M
- **Status**: Done
- **Description**: Interfaces of the `midi` layer for the list of ports, the inputs and the outputs, with a simulated version that records what is sent, injects what is received, and can refuse, block or disappear.
- **Requirement refs**: RQ-MID-001, RQ-MID-010, RQ-MID-012
- **ADR refs**: ADR-MID-001 (DEC-MID-001), ADR-BLD-001 (DEC-BLD-003)
- **Acceptance Criteria**:
  - Given two simulated ports with the same name, When the second one is opened by its identifier, Then only the second one is open.
  - Given a simulated port that refuses to open, When it is opened, Then a failure with its reason is given and no port.
  - Given an open input, When it is closed while a message is being delivered, Then the closing returns after the delivery and no later message is delivered.
  - Given an open output, When it disappears, Then the change of the list is notified and the next sending reports a failure.
- **Dependencies**: TASK-SYX-002
- **Assignee**: AI
- **Verification**: Clean copy of the commit: 32 tests of the `core` preset pass, 0 skipped, 11 of them for the simulated ports, one or more for each criterion. The closing without a wait and the removal that leaves a sending blocked were put in on purpose and detected. Reviewed by a second agent: 3 defects found and corrected, each with a test that failed before.
- **Assumptions**: A port object is held until its destruction, even when its device has gone: opening it again gives "already used" if the list has it. An input opened twice is refused by the simulated ports, whereas a system can share it.

### TASK-MID-002: Implement the paced queue
- **Tier**: M
- **Status**: Done
- **Description**: Queue of the keys that wait to be sent, without thread, lock or clock: the time is an argument, and the content of a message is made when it leaves.
- **Requirement refs**: RQ-MID-005, RQ-MID-006, RQ-MID-012
- **ADR refs**: ADR-MID-001 (DEC-MID-003)
- **Acceptance Criteria**:
  - Given a delay of 20 ms, When 10 keys are added at the same time, Then each one leaves at least 20 ms after the end of the previous message.
  - Given a message of 67 bytes whose sending starts at 0 ms and returns at once, When the next key is asked for at 41 ms, then at 42 ms, Then nothing is given, then the key.
  - Given keys K1, K2 and K3 waiting, When K1 is added again, Then the order stays K1, K2, K3 and K1 leaves once.
  - Given a waiting key, When the delay goes from 20 ms to 50 ms, Then the key leaves at least 50 ms after the end of the previous message.
  - Given an empty queue whose last message ended more than one delay ago, When a key is added, Then it can leave at once.
- **Dependencies**: TASK-MID-001
- **Assignee**: AI
- **Verification**: Clean copy of the commit: 40 tests of the `core` preset pass, 0 skipped, 8 of them for the queue, with the figures of the criteria (20 ms; nothing at 41 ms, the key at 42 ms; 50 ms). Four faults put in on purpose were all detected. Reviewed by a second agent: no defect, 3 minor remarks applied.
- **Assumptions**: The user of the queue calls messageSent() before the next take(), and remembers the key that is being sent (DEC-MID-007).

### TASK-MID-003: Run the sending thread
- **Tier**: L
- **Status**: Done
- **Description**: Thread that exists only while an output is open, asks its source for the next message and is the only one to use the output. It uses `std::thread` with a stop flag, since `std::jthread` is missing from some macOS compilers.
- **Requirement refs**: RQ-MID-001, RQ-MID-005, RQ-MID-009, RQ-MID-010, RQ-MID-011, RQ-MID-012
- **ADR refs**: ADR-MID-001 (DEC-MID-003)
- **Acceptance Criteria**:
  - Given a thread that waits with nothing to send, When a message becomes available and the thread is woken, Then the message leaves, and this 1000 times in a row without a missed wake-up.
  - Given an output whose sending does not return, When 1000 changes are requested, Then all of them return while the sending is still blocked.
  - Given 80 waiting messages, When the thread is stopped, Then it ends after the current message at most and nothing leaves afterwards.
  - Given an NRPN change made of three controllers, When it is sent, Then the three leave in order without another message between them.
  - Given an output that reports a failure, When a message is sent, Then the failure is reported once and the thread sends nothing more.
- **Dependencies**: TASK-MID-002
- **Assignee**: AI
- **Verification**: Clean copy of the commit: 48 tests of the `core` preset pass, 0 skipped, 8 of them for the thread, one or more for each criterion. Reviewed by a second agent: no defect in the code; the rules of the contract and 3 checks (nothing after the current message, failure at the second controller, interruption of a pause) were completed, and detect the 3 faults that the earlier tests missed.
- **Assumptions**: A stop during a sending lets the messages of the same change leave, so that an NRPN change is never cut.

### TASK-MID-004: Connect the system devices
- **Tier**: L
- **Status**: Done
- **Description**: `midi_juce` adapter over `juce_audio_devices` for the list, the opening, the sending, the reception and the disappearance of ports, with one SuperJX user at a time for each output of a process.
- **Requirement refs**: RQ-MID-001, RQ-MID-010, RQ-BLD-004
- **ADR refs**: ADR-MID-001 (DEC-MID-001, DEC-MID-002), ADR-BLD-001 (DEC-BLD-003)
- **Acceptance Criteria**:
  - Given an identifier that no device has, When it is opened as an input or an output, Then a failure is given and no port.
  - Given a machine without a MIDI device, When the ports are listed, Then both lists are given without error.
  - Given an output identifier already reserved in the process, When it is reserved again, Then the answer is "already used"; and after its release, it can be reserved.
  - Given the bytes of a SysEx message and of a controller, When they are converted to JUCE messages and back, Then they are identical.
  - Given the plugin, When it is created then destroyed without a chosen port, Then no device is opened.
- **Dependencies**: TASK-MID-001, TASK-BLD-002
- **Assignee**: AI
- **Verification**: Clean copy of the commit: 62 tests of the `plugin` preset pass, 0 skipped, 9 of them for the adapter and 1 for the plugin without a chosen port; VST3 and standalone program linked. Reviewed twice by a second agent, the second time with the real JUCE code over simulated Windows devices: an input reopened after an unplugging works again, no deadlock at the closing, no output left reserved.
- **Assumptions**: The opening of a real port and its unplugging are checked by hand and are not part of the automated tests (RQ-MID-012); no automated test covers the reaction to an unplugging. A short unplugging that JUCE does not see is accepted as a limit (ADR-MID-001).

### TASK-MID-005: Exchange changes with the synthesizer
- **Tier**: L
- **Status**: Done
- **Description**: Editing session of the `editor` layer: values changed by one thread only, choice between the SysEx and NRPN encoders, application of the received messages, rule between a received value and a value to send.
- **Requirement refs**: RQ-MID-001 to RQ-MID-004, RQ-MID-006 to RQ-MID-010, RQ-MID-012, RQ-MID-013, RQ-TON-001
- **ADR refs**: ADR-MID-001 (DEC-MID-003 to DEC-MID-007)
- **Acceptance Criteria**:
  - Given "LPF Cutoff" of Tone A changed 100 times during one delay, When the queue is sent, Then at most two messages leave and the last one holds the last value.
  - Given NRPN chosen, When "LPF Cutoff" of Tone A becomes 64, Then the controllers 99, 98 and 6 are sent with 0, 23 and 64; and for Tone B, with 1, 23 and 64.
  - Given a Tone change that waits, When the transport or the control channel changes, Then it leaves once, with the new transport and channel.
  - Given messages that wait, When another output is chosen, Then none of them is sent to either port and the values are kept.
  - Given no output, When 50 parameters change and an output is then opened, Then the values are kept and nothing is sent.
  - Given an IPR message for Tone B on the control channel, When it is received, Then only this parameter of Tone B changes, one notification is given and nothing waits to be sent.
  - Given a message on another control channel, When it is received, Then nothing changes.
  - Given a PGR message for Tone A received alone, When it is applied, Then the values are kept and reported as unconfirmed until an APR message arrives.
  - Given a Patch APR message, When it is received, Then `33H` and `34H` are unknown and are not sent until they are set.
  - Given "Resonance" of Tone A set to 60 by the user and still waiting, When the value 90 is received for it, Then the session keeps 60, and 60 is sent.
  - Given a value received before a value of the same parameter was sent but applied after it, When it is applied, Then it is ignored.
  - Given a message received by another thread, When it is not yet applied, Then no value has changed and no observer was called.
  - Given an observer that changes a value during its notification, When it is notified, Then the change is accepted without blocking.
  - Given an open input that receives messages without interruption, When the session is destroyed, Then the destruction ends and no message is applied afterwards.
  - Given NRPN chosen, When the availability of "Portamento time" is asked, Then the answer is "unavailable" with the reason.
- **Dependencies**: TASK-SYX-002, TASK-MID-003
- **Assignee**: AI
- **Verification**: Clean copy of the commit: 91 tests of the `core` preset pass, 0 skipped, 43 of them for the session, one or more for each criterion; the `plugin` preset passed too (104 tests, before the last correction of the tests). Reviewed twice by agents that did not write it: one defect found and corrected (an older received value replaced a newer one of the user), then none in the code; the faults put in on purpose are detected, except a thread that cannot start, which is not simulated, and the input closed after the state, detected in one run out of two.
- **Assumptions**: NRPN messages use the control channel and controller 6 (RQ-MID-003), to be validated on the hardware. A change with the origin `synth` is refused. The inbox holds 4096 messages; beyond, the oldest is lost and the whole sound becomes unconfirmed. A Patch change that waits when NRPN is chosen leaves as SysEx with its newest value. After a program change of the Patch, the program numbers of the Tones keep their last value.

### TASK-MID-006: Add the starting sound
- **Tier**: L
- **Status**: Done
- **Description**: Initial values in the description file, checked at its reading, and used by a new editing session instead of unknown values.
- **Requirement refs**: RQ-MID-014, RQ-PRM-001, RQ-PRM-005
- **ADR refs**: ADR-PRM-001 (DEC-PRM-006), ADR-MID-001 (DEC-MID-006)
- **Acceptance Criteria**:
  - Given the description file, When it is read, Then the starting Tone has 59 bytes and the starting Patch 51, with the values of RQ-MID-014.
  - Given an initial value outside the range or the steps of its parameter, When the file is read, Then it is refused and the parameter is named.
  - Given a new session, When its values are read, Then they are those of the starting sound, and the three parts are unconfirmed.
  - Given a new session, When an output is chosen, Then no message is sent.
- **Dependencies**: TASK-MID-005
- **Assignee**: AI
- **Verification**: Clean copy of the commit: 94 tests of the `core` preset pass, 0 skipped; `plugin` preset: 108 pass. Each criterion has its scenario. All the values were compared with RQ-MID-014 by a second agent with its own table: no difference; the undescribed bytes of a Tone are those of the 4 Tone messages of the JX-10 files. Of its 9 faults, 3 wrong raw values were not detected: a check of every raw value was added and detects them.
- **Assumptions**: The two undescribed bytes of a Patch are `00H`, to be validated on the hardware. The starting Patch also holds `33H` and `34H`, after the 51 bytes of its message.

### TASK-TON-001: Edit both Tones
- **Tier**: M
- **Status**: Done
- **Description**: Copy, A+B link and naming of the Tones in the editing session.
- **Requirement refs**: RQ-TON-001 to RQ-TON-004, RQ-MID-006, RQ-MID-008
- **ADR refs**: ADR-MID-001 (DEC-MID-003 to DEC-MID-005)
- **Acceptance Criteria**:
  - Given two different Tones, When A is copied to B, Then B equals A, A is unchanged and one APR message for group `02` is sent.
  - Given a waiting change of Tone B, When A is copied to B, Then only the APR message is sent to Tone B.
  - Given a waiting copy of A to B, When the Resonance of B becomes 80, Then the last value sent for it, in the APR message or after it, is 80.
  - Given the link on, When the Resonance of A becomes 80, Then both are 80 and the messages are one for each group with SysEx, or one with the number 280 with NRPN.
  - Given the link on, When the Resonance of A is received from the synthesizer, Then that of B is unchanged and nothing is sent.
  - Given different values, When the link is turned on, Then no value changes.
  - Given the name "PAD", When it is set, Then the 10 name bytes are "PAD" and seven spaces; and a name with "é" or of 11 characters is refused and the earlier one kept.
- **Dependencies**: TASK-MID-006
- **Assignee**: AI
- **Verification**: Clean copy of the commit: 102 tests of the `core` preset pass, 0 skipped, one or more for each criterion; `plugin` preset: 115 pass, before the last test was added. Reviewed by a second agent: no defect in the code; 6000 random sequences of changes, copies, links, names, receptions, settings and failures against a simulated JX-10 without a wrong last value. Of its 22 faults, 4 were not detected: 3 are by an added scenario, the last one belongs to TASK-PAT-001 (`33H` and `34H`).
- **Assumptions**: A name leaves as one IPR message for each character. A copy that is sent does not confirm the values: only a received APR message does (RQ-MID-013). With NRPN, a copy is kept and not sent. The link applies to the described parameters only, not to the names.

### TASK-PAT-001: Edit the Patch parameters
- **Tier**: M
- **Status**: Done
- **Description**: Patch parameters, choices spread over two parameters, sending of a complete Patch and its name in the editing session.
- **Requirement refs**: RQ-PAT-001 to RQ-PAT-005, RQ-MID-004, RQ-MID-006
- **ADR refs**: ADR-MID-001 (DEC-MID-003 to DEC-MID-005)
- **Acceptance Criteria**:
  - Given control channel 1, When "Portamento time" becomes 64, Then the message `F0 41 36 00 24 30 01 16 40 F7` is sent.
  - Given T-Voice then Split chosen during one delay, When the queue is sent, Then the last values sent for `18H` and `33H` are `01H` and `00H`.
  - Given a bend range of 12, When it is sent, Then `34H` is `01H`; and for 7, `17H` is `60H` and `34H` is `00H`.
  - Given a Patch in X-Fade mode with waiting changes, When it is sent whole, Then its APR message leaves first, then `33H` = `01H` and `34H`, and none of the earlier changes leaves on its own.
  - Given a waiting Patch change, When NRPN is chosen, Then it still leaves as SysEx.
  - Given a name of 19 characters, When it is set, Then it is refused and the earlier name is kept.
- **Dependencies**: TASK-MID-006, TASK-TON-001
- **Assignee**: AI
- **Verification**: Clean copy of the commit: 108 tests of the `core` preset pass, 0 skipped, one or more for each criterion; `plugin` preset: 122 pass; editor tests in random order: 25 runs, 0 failure. Reviewed by a second agent: no defect in the code; 9 of its 10 faults detected, and the last one (`33H` and `34H` before the APR message) since a test was corrected.
- **Assumptions**: A name leaves as one IPR message for each character. The sending of a Patch does not confirm it. A whole Patch asked for with NRPN or without an output is refused, not kept for later.

### TASK-MID-007: Write the hardware check program
- **Tier**: M
- **Status**: Done
- **Description**: Console program for the owner's tests on a real JX-10, neither distributed nor part of the plugin, that uses the layers of the editor: it lists the ports, moves the LPF cutoff of Tone A by SysEx then by NRPN, asks the owner what is heard, shows what the JX-10 sends, and writes everything in a report file.
- **Requirement refs**: RQ-MID-001, RQ-MID-002, RQ-MID-003, RQ-MID-007, RQ-MID-008, RQ-MID-010, RQ-BLD-004
- **ADR refs**: ADR-MID-001 (DEC-MID-002, DEC-MID-007), ADR-BLD-001 (DEC-BLD-003)
- **Acceptance Criteria**:
  - Given simulated ports and scripted answers, When the whole check runs, Then only messages of one parameter change leave: no APR, bulk dump, program change nor name.
  - Given the SysEx step, When it runs, Then the cutoff of Tone A goes to the announced values by IPR messages on the chosen control channel, sent by the editing session.
  - Given the answer "no sound change" at the NRPN step, When the check goes on, Then it tries controller 38, then the two other channels with controllers 6 and 38, and stops at the first one that is heard.
  - Given a message received at any time, When it arrives, Then the report has its time, its bytes and its meaning if it is an IPR or APR message; and the messages received just after a sending are marked as a possible repetition.
  - Given a port that cannot be opened or that disappears, When it happens, Then the program says so and ends without blocking, with its report written.
- **Dependencies**: TASK-MID-004, TASK-MID-005
- **Assignee**: AI
- **Verification**: `plugin` preset: 204 of 204 tests pass; `core` preset on a clean copy: 162 of 162; 0 skipped; 20 new scenarios, one or more for each criterion. 9 faults put in on purpose, all detected. Code read by a second agent: no defect, no other message than the cutoff changes. The program lists the ports of the computer and stops on `q`. Not tried: a real port, a real console window, macOS.
- **Assumptions**: No default channel, since no document gives the control channel. Values 0, 127 and 64, for 1.5 s each. "Possible repetition": received at most 500 ms after a sending. A message that has not left after 10 s is a port failure, and any port failure ends the check. Controllers 6 and 38 may move DCO 2 Wave or Env 1 Sustain (FACT-NRS-008, FACT-NRS-038): the program tells the owner to judge the cutoff only.

### TASK-MID-008: Correct the size of whole Patches
- **Tier**: L
- **Status**: Done
- **Description**: The JX-10 sends whole Patches with 53 data bytes, which the codec refused, and program numbers without a zero before them. The codec and the editing session follow what the JX-10 sends, and still accept the sizes of the manuals.
- **Requirement refs**: RQ-SYX-004, RQ-SYX-005, RQ-PAT-004, RQ-MID-006, RQ-MID-007
- **ADR refs**: ADR-MID-001 (DEC-MID-003, DEC-MID-007)
- **Acceptance Criteria**:
  - Given every SysEx message received in the reports of the hardware check, When it is decoded then encoded, Then the bytes are identical.
  - Given a Patch of 53 data bytes, When it is received then sent, Then the same single message leaves, with the changes made in between.
  - Given a Patch of 51 data bytes, When it is sent again, Then its 51 bytes leave, and no value is made up for `33H` and `34H`; and when the JX-10 gives it back with 53, both become known.
  - Given a Tone or Patch number, When it is sent, Then the message has 10 bytes; and 10 or 11 are accepted.
- **Dependencies**: TASK-MID-007, TASK-IDX-012
- **Assignee**: AI
- **Verification**: The 11 scenarios concerned failed on the earlier code. `plugin` preset: 206 of 206 tests pass; `core` preset on a clean copy: 164 of 164; 0 skipped. The 635 SysEx messages of the reports (575 IPR, 30 PGR, 30 APR) come back identical. Not tried on the JX-10: the sending.
- **Assumptions**: The two sizes are the only ones accepted for a Patch. That the JX-10 accepts what is sent is not tried yet.

### TASK-MID-009: Add whole Patches to the hardware check
- **Tier**: M
- **Status**: Done
- **Description**: A step of the hardware check program, before the listening, sends a Patch of 53 data bytes, one of 51, then the number of the first Patch, and asks what the display of the JX-10 shows. Each part of the check can be left out.
- **Requirement refs**: RQ-SYX-004, RQ-SYX-005, RQ-PAT-004, RQ-MID-010
- **ADR refs**: ADR-MID-001 (DEC-MID-002)
- **Acceptance Criteria**:
  - Given a Patch received from the JX-10, When the step runs, Then only three messages leave: this Patch with another name, X-Fade and 12 semitones, in 53 data bytes; the same one without `33H` and `34H`; and its number in 10 bytes.
  - Given a JX-10 that ignores the Patch of 53 data bytes, When the step goes on, Then the user is asked to set X-Fade and 12 semitones before the second Patch.
  - Given no input, or no Patch received, When the step runs, Then nothing is sent.
  - Given the answers of the user, When the check ends, Then the summary gives the name, the key mode and the bender range shown after each Patch.
- **Dependencies**: TASK-MID-008
- **Assignee**: AI
- **Verification**: `plugin` preset: 207 of 207 tests pass; `core` preset on a clean copy: 165 of 165; 0 skipped. One new scenario with four cases, one or more for each criterion except the absence of an input, seen in an earlier scenario. One fault put in on purpose, another Patch replacing the first one, is detected. Not tried yet on the JX-10.
- **Assumptions**: The display follows a received Patch. A received Patch is only edited, not stored, as an edit of the panel (FACT-VEC-064, FACT-VEC-112): the program advises the PROTECT switch.

### TASK-MID-010: Complete old Patches when sent
- **Tier**: L
- **Status**: Done
- **Description**: A Patch received with 51 data bytes gets `00H` for `33H` and `34H` when it is sent, so that the JX-10 does not keep the X-Fade and the bend range of its earlier Patch. It replaces the sending of 51 data bytes of TASK-MID-008.
- **Requirement refs**: RQ-PAT-004, RQ-SYX-004, RQ-MID-006, RQ-MID-011
- **ADR refs**: ADR-MID-001 (DEC-MID-003, DEC-MID-007)
- **Acceptance Criteria**:
  - Given a Patch received with 51 data bytes, When it is sent, Then both values become `00H`, the observer is told, and one message of 53 data bytes leaves.
  - Given one of both values set before, When the Patch is sent, Then this value is kept.
  - Given a refused sending, When it is asked, Then both values stay unknown.
- **Dependencies**: TASK-MID-009, TASK-IDX-013
- **Assignee**: AI
- **Verification**: `plugin` preset: 207 of 207 tests pass; `core` preset on a clean copy: 165 of 165; 0 skipped; one or more cases for each criterion. The 955 SysEx messages received in the three reports come back identical. The completed Patch itself was not sent to the JX-10, which accepted another one of 53 data bytes.
- **Assumptions**: `00H` for both values, announced to the owner before the test. Whether the JX-10 takes the rest of a message of 51 data bytes is unknown, and no longer matters.
