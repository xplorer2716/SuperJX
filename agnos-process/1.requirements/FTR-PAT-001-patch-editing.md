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
- **Statement**: WHEN a whole Patch is sent, SuperJX SHALL send its APR message with 53 data bytes, after it has given `00H` to `33H` and `34H` if they are unknown.
- **Rationale**: `33H` and `34H` are unknown only after a message of 51 data bytes, as in old files (RQ-SYX-004). Sent without them, such a Patch leaves the X-Fade and the bend range of 12 semitones of the earlier one (FACT-HWT-134). The old file does not say whether its Patch used them: `00H` is the most likely value. 53 data bytes are accepted by the JX-10 (FACT-HWT-134).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a Patch in X-Fade mode, When it is sent, Then its APR message has 53 data bytes, with `33H` = `01H`, and no IPR message follows.
  - Given a Patch received with 51 data bytes, When it is sent, Then `33H` and `34H` become `00H`, this change is told, and one message of 53 data bytes leaves; a value set in the meantime is kept.
  - Given this Patch sent, When the JX-10 gives its own Patch with 53 data bytes, Then its values are taken and nothing is sent back.
- **Dependencies**: RQ-SYX-004, RQ-PAT-002, RQ-PAT-003

### RQ-PAT-005: Patch naming
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user names a Patch, SuperJX SHALL accept up to 18 characters from `20H` to `7EH`, complete the name with spaces and send it.
- **Rationale**: FACT-VEC-116, FACT-VEC-212, FACT-VEC-298. A lower case letter typed in the window is entered as its capital (RQ-GUI-011, FACT-VEC-119; owner, 2026-12-24).
- **Priority**: Must
- **Acceptance Criteria**: Given a name of 19 characters, When it is set, Then it is refused and the earlier name is kept.
- **Dependencies**: RQ-PAT-001
