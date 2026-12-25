# FTR-TON-001: Tone editing

## Overview
Behaviour of the two Tones being edited, A (Upper) and B (Lower), independently of their display. Source:
`spec_jx10_editor_vst3.md` section 4.1 (E2 to E5). The display (E1) waits for the design system; reading the state of
the synthesizer (E6) waits for a hardware test.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: JX-10 owners; future user interface and host automation

---

## Functional Requirements

### RQ-TON-001: Independent editing of both Tones
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a parameter of one Tone changes, SuperJX SHALL change this Tone only and send the change to it.
- **Rationale**: Specification E2 and first V1 acceptance criterion. With the menu 51 COMPATIBILITY on 2, the JX-10 sends the SysEx of Tone A to the selected Tone (FACT-VEC-162, FACT-VEC-298): the documentation must ask for OFF or 1.
- **Priority**: Must
- **Acceptance Criteria**: Given Tones A and B, When the Resonance of B becomes 80, Then that of A is unchanged and one message for group `02` is sent.
- **Dependencies**: RQ-PRM-002, RQ-SYX-001, RQ-MID-002

### RQ-TON-002: Copy between Tones
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user copies a Tone to the other, SuperJX SHALL copy all its values and its name, and send the result as one APR message if the transport allows it (RQ-MID-004).
- **Rationale**: Specification E3. One message of 67 bytes replaces 44 messages. APR messages are received if menu 22 is on RCV or ON (FACT-VEC-157).
- **Priority**: Must
- **Acceptance Criteria**: Given two different Tones, When A is copied to B, Then B equals A, A is unchanged and one APR message for group `02` is sent.
- **Dependencies**: RQ-SYX-003, RQ-TON-001

### RQ-TON-003: Linked editing of both Tones
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the A+B link is on, SuperJX SHALL give the same value to both Tones when the user changes a parameter of either one.
- **Rationale**: Specification E4: the owner confirmed the option "identical value" on 2026-12-23. It is what the A+B numbers of the JX-10 do (FACT-NRS-002).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the link on and SysEx chosen, When the Resonance of A becomes 80, Then both are 80 and one message for each group is sent.
  - Given the link on and NRPN chosen, When the Resonance of A becomes 80, Then one message with the number 280 is sent.
  - Given different values, When the link is turned on, Then no value changes.
  - Given the link on, When a value of Tone B is received from the synthesizer, Then Tone A is unchanged and nothing is sent; the same goes for a value of Tone B set by the host, which is sent to Tone B only (RQ-DAW-004).
- **Dependencies**: RQ-TON-001, RQ-MID-003

### RQ-TON-004: Tone naming
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user names a Tone, SuperJX SHALL accept up to 10 characters from `20H` to `7EH`, complete the name with spaces and send it.
- **Rationale**: Specification E5; FACT-VEC-116, FACT-VEC-249, FACT-GBC-056. Firmware 3.0 corrects names with non-ASCII characters (FACT-VEC-298). A lower case letter typed in the window is entered as its capital (RQ-GUI-011, FACT-VEC-119; owner, 2026-12-24).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the name "PAD", When it is set, Then the 10 name bytes are "PAD" and seven spaces.
  - Given a name with "é" or of 11 characters, When it is set, Then it is refused and the earlier name is kept.
- **Dependencies**: RQ-SYX-001, RQ-MID-004
