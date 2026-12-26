# FTR-MID-001: MIDI communication

## Overview
Exchange of values with the JX-10 through a MIDI input and a MIDI output, by SysEx or NRPN, without overloading the
synthesizer and without loops. Source: `spec_jx10_editor_vst3.md` section 4.3, N2.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: JX-10 owners; FTR-TON-001, FTR-PAT-001

---

## Functional Requirements

### RQ-MID-001: Choice of ports and channel
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user chooses a MIDI input, a MIDI output or a control channel from 1 to 16, SuperJX SHALL use it for the next messages without a restart and discard the messages that wait for the previous output.
- **Rationale**: Specification M2. SysEx messages carry the CONTROL CHANNEL set in the MIDI menu of the JX-10 (FACT-VEC-155, FACT-MKE-058, OCR text).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an open output, When another one is chosen, Then the first is closed and the next message goes to the second.
  - Given waiting messages, When another output is chosen, Then none of them is sent and the values are kept.
- **Dependencies**: None

### RQ-MID-002: Choice of editing transport
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user chooses SysEx or NRPN, SuperJX SHALL send the next Tone parameter changes with this transport, SysEx being the initial choice.
- **Rationale**: Specification M1. The choice says what the way to the JX-10 lets through, not what the JX-10 can do: it accepts SysEx, NRPN or both, as its menus are set (FACT-VEC-157, FACT-VEC-336), and SuperJX cannot read them. SysEx is the choice for a JX-10 that accepts both; NRPN is for a way without SysEx, such as a DAW that filters it. The choice does not limit what is received (RQ-MID-007, RQ-MID-015, RQ-STA-020, RQ-STA-021). SysEx reaches every parameter; the control of Tones by MIDI controllers needs firmware 3.02, and the editing of both Tones at once 3.03 (FACT-VEC-336); the JX-10 of the owner has 3.14 or 3.15.
- **Priority**: Must
- **Acceptance Criteria**: Given NRPN chosen, When "LPF Cutoff" of Tone A changes, Then an NRPN message is sent and no SysEx message.
- **Dependencies**: RQ-SYX-001, RQ-MID-003

### RQ-MID-003: NRPN number for each target
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a Tone parameter is sent by NRPN, SuperJX SHALL use its control number for Tone A, this number plus 128 for Tone B, and plus 256 for both Tones.
- **Rationale**: FACT-NRS-002 to FACT-NRS-045. The foot of the CC table (file of FACT-CCT-001) gives the form: controller 98 holds the control number and controller 99 holds 0 for Tone A, 1 for Tone B, 2 for both. The value is in controller 6, on the control channel: validated on the JX-10 for Tones A and B (FACT-HWT-003). The number 2, for both Tones, is still to be validated on the hardware.
- **Priority**: Must
- **Acceptance Criteria**: Given "LPF Cutoff" (control number 23), When it is sent to Tone A, Tone B and both, Then the NRPN numbers are 23, 151 and 279, that is 23 in controller 98 and 0, 1 and 2 in controller 99.
- **Dependencies**: RQ-PRM-002

### RQ-MID-004: Report of functions without transport
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE NRPN is chosen, SuperJX SHALL report as unavailable the sending of names, Patch parameters, whole Tones and whole Patches, and keep their changes without sending them, whatever made them.
- **Rationale**: Specification M6; a way that needs NRPN does not carry SysEx (RQ-MID-002), and a message sent for nothing would let the user believe that the JX-10 has the value. The user is warned by RQ-GUI-021. What NRPN cannot carry and still waits when NRPN is chosen is no longer sent (DEC-MID-005). Moreover, the NRPN table holds no name and no Patch parameter (FACT-NRS-002 to FACT-NRS-045).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given NRPN chosen, When the availability of "Portamento time" is asked, Then the answer is "unavailable" with the reason, and a new value is kept but not sent.
  - Given a Patch change and a Tone change that wait, When NRPN is chosen, Then the Tone change alone leaves, as NRPN, and the user is warned (RQ-GUI-021).
- **Dependencies**: RQ-MID-002, RQ-GUI-021

### RQ-MID-005: Delay between outgoing messages
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE messages wait to be sent, SuperJX SHALL leave at least the set delay, 20 ms at first, between the end of a message and the start of the next one, a byte lasting at least 0.32 ms.
- **Rationale**: Specification M4. 20 ms is enough for a JX-10, and 1 or 2 ms can freeze it (FACT-GBM-023). A Tone APR message lasts 21.4 ms at 31250 baud, more than the delay: counting from its start would leave no pause after it. The three controllers of an NRPN change count as one message. Same value as in Xplorer (FACT-XPR-179).
- **Priority**: Must
- **Acceptance Criteria**: Given a delay of 20 ms, When 10 messages are requested at the same time, Then each one starts at least 20 ms after the end of the previous one.
- **Dependencies**: None

### RQ-MID-006: Replacement of outdated waiting values
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a parameter changes while its previous value still waits, SuperJX SHALL send it once, at the same place in the queue, with the value it has when it leaves.
- **Rationale**: At 20 ms per message, a fast knob movement would otherwise build up seconds of delay.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given 100 changes of one parameter during one delay, When the queue is sent, Then at most two messages leave and the last one holds the last value.
  - Given a whole Tone that waits, When one of its parameters changes, Then the last value sent for it is the new one.
- **Dependencies**: RQ-MID-005

### RQ-MID-007: Following of changes made on the synthesizer
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a valid IPR or APR message is received on the chosen input and control channel, SuperJX SHALL update the Tone or Patch concerned, except the parameters that have a newer value to send, and give one notification.
- **Rationale**: Specification M3. The JX-10 sends its edits as SysEx, including those of the PG-800 (FACT-VEC-006), if its menu 21 is on SEND or ON; the APR messages also depend on the menu 22 (FACT-VEC-157, FACT-VEC-158). Firmware 3.02 adds the menus 17 "TONE CC" and 23 "SYSEX IPR" (FACT-VEC-336, FACT-VEC-341), whose values are not described. A waiting value reaches the synthesizer last: keeping it makes both sides equal.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an IPR message for Tone B, When it is received, Then only this parameter of Tone B changes and one notification is given.
  - Given a value of the user that waits, When another value of the same parameter is received, Then the value of the user is kept and sent.
  - Given a Patch APR message of 51 data bytes, When it is received, Then `33H` and `34H` are unknown and are not sent until they are set.
  - Given a message on another control channel, When it is received, Then nothing changes.
- **Dependencies**: RQ-SYX-002, RQ-SYX-003, RQ-SYX-004

### RQ-MID-008: Loop prevention
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a value comes from the synthesizer, THEN SuperJX SHALL NOT send it back.
- **Rationale**: Specification M5.
- **Priority**: Must
- **Acceptance Criteria**: Given a received APR message, When the Tone is updated, Then the queue stays empty.
- **Dependencies**: RQ-MID-007

### RQ-MID-009: Operation without a synthesizer
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE no output is open, SuperJX SHALL accept every change, keep it, and put no message in the queue.
- **Rationale**: Specification N2; messages queued offline would flood the synthesizer at connection.
- **Priority**: Must
- **Acceptance Criteria**: Given no output, When 50 parameters change and an output is then opened, Then the values are kept and none of these changes is sent.
- **Dependencies**: RQ-MID-001

### RQ-MID-010: Report of a port failure
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a port cannot be opened, disappears or is already used by another SuperJX session of the same process, THEN SuperJX SHALL report the name of the port and go on without it.
- **Rationale**: A MIDI port can already be taken by the DAW, notably on Windows (specification section 7).
- **Priority**: Must
- **Acceptance Criteria**: Given a port that refuses to open, When it is chosen, Then a failure with its name is reported and the edited values are unchanged.
- **Dependencies**: RQ-MID-001

### RQ-MID-013: Report of an unconfirmed program change
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a PGR message is received, SuperJX SHALL update the program number and report as unconfirmed the values of this Tone, or of the Patch and both Tones for a Patch, each until its own APR message arrives.
- **Rationale**: A PGR message holds a number, not the values; the APR messages that should follow depend on the menu 22 of the JX-10 (FACT-VEC-157, FACT-VEC-158). A program change of a Patch reloads its Tones too (FACT-VEC-158), and their messages follow those of the Patch (FACT-VEC-203).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a PGR message for Tone A, When it is received alone, Then its values are kept and reported as unconfirmed; and when its APR message arrives, Then they are confirmed.
  - Given a PGR message for the Patch, When it is received, Then the Patch and both Tones are unconfirmed; and when the APR message of Tone A arrives, Then only Tone A is confirmed.
- **Dependencies**: RQ-SYX-005, RQ-MID-007

### RQ-MID-014: Neutral starting sound
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE no sound was received from the synthesizer nor loaded, SuperJX SHALL hold the starting sound below, report it as unconfirmed and never send it by itself.
- **Rationale**: SuperJX cannot ask the JX-10 for its sound (RQ-GUI-012), and an APR message needs all the bytes (RQ-TON-002, RQ-PAT-004). Sound chosen by the owner on 2026-12-23, since no document gives one: a steady saw wave, both Tones being heard. A change made on it is sent alone (RQ-MID-006) and applies to the sound that the JX-10 is playing. The bytes that no parameter describes have, for a Tone, the values of the real JX-10 files, `20H` for `0AH` and `7FH` for the four others; for a Patch, `00H`, to be validated on the hardware, since no real file holds them.
- **Values**, as shown by the JX-10; every parameter that is not listed is 0, Off, None or centred:

| Part | Values |
|---|---|
| Both Tones, "INIT TONE" | DCO-1 and DCO-2 range 8', wave Saw; DCO-1 level 99, DCO-2 level 0; LPF cutoff 99; VCA level 99, envelope mode Env2+; envelope modes of DCO, mixer and VCF Env2+; LFO Triangle, rate 50; ENV-1 and ENV-2 attack 0, decay 50, sustain 99, release 10 |
| Patch, "INIT PATCH" | Dual; balance 50; lowest note of the Upper part C4, highest note of the Lower part B3; total volume 99; bend range 2; Tone numbers 1 and 2; both parts Poly 1, hold and bender On; Chase Play time 1 |

- **Priority**: Must
- **Acceptance Criteria**:
  - Given a new session, When its values are read, Then all the parameters have the values above and the three parts are unconfirmed.
  - Given a new session, When an output is chosen, Then no message is sent; and when "LPF Cutoff" of Tone A then changes, Then one IPR message leaves.
  - Given a new session, When the APR message of Tone A arrives, Then only Tone A has the received values and is confirmed.
- **Dependencies**: RQ-PRM-001, RQ-MID-009, RQ-MID-013, RQ-SYX-007

### RQ-MID-015: Following of NRPN changes from the synthesizer
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN an NRPN change of a Tone parameter is received on the synthesizer input and the control channel, SuperJX SHALL treat it as the IPR message of the same parameter and value (RQ-MID-007), a value already held giving no notification.
- **Rationale**: On the panel of the JX-10, each step of a Tone parameter is sent as IPR, then as NRPN (FACT-HWT-008). If its menus or the way let only NRPN through, the window would not follow the panel. When both arrive, the second one repeats the first. **Hardware**: a JX-10 with its menu 21 on OFF still sends NRPN.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given controllers 99, 98 and 6 with the values 1, 23 and 64 on the control channel, When they are received, Then "LPF Cutoff" of Tone B is 64, one notification is given and nothing is sent.
  - Given an IPR message, When the NRPN change of the same value follows, Then one notification is given in all.
  - Given an IPR message of 10 then one of 11, each followed by its NRPN change, When they are received, Then the values 10 and 11 are each notified once, in this order.
  - Given a value of the user that waits, When an NRPN change of the same parameter is received, Then the value of the user is kept and sent.
- **Dependencies**: RQ-MID-003, RQ-MID-007, RQ-MID-008

---

## Non-Functional Requirements

### RQ-MID-011: Duration of a change request
- **Category**: Non-Functional
- **NFR Type**: Performance
- **EARS Type**: State-driven
- **Statement**: WHILE messages wait to be sent, a parameter change SHALL return to its caller without waiting for them.
- **Metric**: 100 % of 1000 changes return while the output is blocked, 99 % of them in less than 1 ms
- **Measurement Method**: Automated test with a simulated output
- **Priority**: Must
- **Acceptance Criteria**: Given an output whose sending does not return, When 1000 changes are requested, Then all return, 99 % of them in less than 1 ms.
- **Dependencies**: RQ-MID-005

### RQ-MID-012: Test coverage without hardware
- **Category**: Non-Functional
- **NFR Type**: Maintainability
- **EARS Type**: Ubiquitous
- **Statement**: The acceptance criteria of FTR-MID-001 SHALL be verified with simulated ports and, except for RQ-MID-011, a simulated clock.
- **Metric**: 100 % of the criteria, 0 real MIDI device
- **Measurement Method**: Automated tests on a machine without MIDI
- **Priority**: Must
- **Acceptance Criteria**: Given a machine without a MIDI device, When the tests run, Then all of them pass and none is skipped.
- **Dependencies**: RQ-BLD-003
