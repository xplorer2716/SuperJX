# FTR-PAT-001: Patch editing

## Overview
Behaviour of the Patch being edited, independently of its display: key mode, split, balance, portamento and other
parameters. Source: `spec_jx10_editor_vst3.md` section 4.2 (P1).

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: JX-10 owners; future user interface and host automation

---

## Functional Requirements

### RQ-PAT-001: Patch parameter editing
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a Patch parameter changes, SuperJX SHALL keep its value and send it as an IPR message of level `30`.
- **Rationale**: Specification P1; FACT-VEC-210. With NRPN, the value is kept but not sent (RQ-MID-004).
- **Priority**: Must
- **Acceptance Criteria**: Given control channel 1, When "Portamento time" becomes 64, Then the message `F0 41 36 00 24 30 01 16 40 F7` is sent.
- **Dependencies**: RQ-PRM-003, RQ-SYX-001

### RQ-PAT-002: Key mode selection
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user chooses Dual, Split, Whole Upper, Whole Lower, X-Fade or T-Voice, SuperJX SHALL send the matching values of both parameters `18H` and `33H`.
- **Rationale**: The key mode is spread over two parameters (FACT-VEC-246).
- **Priority**: Must
- **Acceptance Criteria**: Given T-Voice chosen, When it is sent, Then `18H` is `00H` and `33H` is `02H`; and for Split, `01H` and `00H`.
- **Dependencies**: RQ-PAT-001

### RQ-PAT-003: Bend range selection
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user chooses a bend range of 2, 3, 4, 7 or 12 semitones, SuperJX SHALL send the matching value of `34H`, and that of `17H` except for 12.
- **Rationale**: The bend range is spread over two parameters (FACT-VEC-218, FACT-VEC-219): when `34H` is `01H`, every value of `17H` means 12 (FACT-MKE-081, OCR text).
- **Priority**: Must
- **Acceptance Criteria**: Given 12 chosen, When it is sent, Then `34H` is `01H` and `17H` keeps its value; and for 7, `17H` is `60H` and `34H` is `00H`.
- **Dependencies**: RQ-PAT-001

### RQ-PAT-004: Sending of a complete Patch
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a whole Patch is sent, SuperJX SHALL send its APR message, with `33H` and `34H` if both values are known; if only one is known, it SHALL follow as an IPR message.
- **Rationale**: Without `33H` and `34H`, X-Fade, T-Voice and the 12-semitone bend range would be lost. They are unknown only after a message of 51 data bytes (RQ-SYX-004), and no value is made up for them. To be validated on the hardware.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a Patch in X-Fade mode, When it is sent, Then its APR message has 53 data bytes, with `33H` = `01H`, and no IPR message follows.
  - Given a Patch received with 51 data bytes, When it is sent again, Then the same 51 bytes leave and no IPR message follows; and if `33H` is set before, it follows as an IPR message.
  - Given a Patch of 51 data bytes, from an old file, that was sent, When the JX-10 gives it back with 53, Then `33H` and `34H` become known, nothing is sent back, and the next sending has 53 data bytes.
- **Dependencies**: RQ-SYX-004, RQ-PAT-002, RQ-PAT-003

### RQ-PAT-005: Patch naming
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user names a Patch, SuperJX SHALL accept up to 18 characters from `20H` to `7EH`, complete the name with spaces and send it.
- **Rationale**: FACT-VEC-116, FACT-VEC-212, FACT-VEC-298.
- **Priority**: Must
- **Acceptance Criteria**: Given a name of 19 characters, When it is set, Then it is refused and the earlier name is kept.
- **Dependencies**: RQ-PAT-001
