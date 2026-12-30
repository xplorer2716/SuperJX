# FTR-PRM-001: JX-10 parameter descriptions

## Overview
Description of every Tone and Patch parameter of the JX-10 with Vecoven 3.x ROM, held as data. It is the only place
that knows parameter numbers, ranges and value names. Source: `spec_jx10_editor_vst3.md` N3.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: FTR-SYX-001, FTR-MID-001, FTR-TON-001, FTR-PAT-001, future user interface and host automation

---

## Functional Requirements

### RQ-PRM-001: Parameter description outside the code
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL read, from a data file separate from the source code, the identifier, full name, short caption, section, SysEx number, control number and allowed values of each parameter.
- **Rationale**: ROM 4.x has other parameters; supporting it must not change the code (specification N3). The full name is for the display of 32 characters (RQ-GUI-009); the caption, of 5 letters at most under a slider, is for the controls (RQ-GUI-003).
- **Priority**: Must
- **Acceptance Criteria**: Given a parameter added to the data file only, When SuperJX is rebuilt, Then the parameter can be read and encoded without a source code change.
- **Dependencies**: None

### RQ-PRM-002: Tone parameter coverage
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The data file SHALL describe the 44 Tone parameters of the Vecoven 3.x ROM and the Tone name of 10 characters.
- **Rationale**: SysEx numbers and values: FACT-VEC-249 to FACT-VEC-294, confirmed by FACT-FRA-007 to FACT-FRA-050. Control numbers: decimal columns of FACT-NRS-002 to FACT-NRS-045; the hexadecimal values of the Lower column are wrong in FACT-NRS-012 and FACT-NRS-013 (`9A` and `9B` for 138 and 139). Waves of both DCOs: `20H` is Square and `60H` is Saw. FACT-VEC-251, FACT-VEC-256, FACT-MKF-085 and FACT-MKF-086 (the last two, OCR text) say the reverse, but the owner saw both waves exchanged on the JX-10 (2026-12-28), and real files agree. These are files of the JX-8P (format `21`), whose Tones have the same bytes: SAWTONE, "pure sawtooth bleep" (FACT-SXN-012, FACT-SXN-019), SAWBASS (FACT-SXN-017, FACT-SXN-018) and O.B.SAWS (FACT-SXJ-033) hold `60H` for both DCOs. No file in format `24` proves it alone, but the JX-10 does: `60H` and `20H` sent by SuperJX are read SAWT and SQUA (owner, 2026-12-28).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the data file, When the Tone parameters are listed, Then there are 44, each with one SysEx number and one control number, all different.
  - Given "LPF Cutoff", When it is read, Then its SysEx number is `22H` and its control number is 23.
  - Given "VCA Env Mode", When it is read, Then its SysEx number is `3AH` and its control number is 47.
  - Given the waveform of either DCO, When its value is `00H`, `20H`, `40H` or `60H`, Then it is Noise, Square, Pulse or Saw.
  - Given the JX-8P files of SAWTONE, SAWBASS and O.B.SAWS, When the bytes `0CH` and `11H` of their Tone are shown, Then both their DCOs are Saw.
- **Dependencies**: RQ-PRM-001

### RQ-PRM-003: Patch parameter coverage
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The data file SHALL describe the 33 Patch parameters of the Vecoven 3.x ROM and the Patch name of 18 characters.
- **Rationale**: FACT-VEC-212 to FACT-VEC-245. They have no control number: only SysEx reaches them. The factors 61 to 68 of a Patch (MIDI send settings, FACT-VEC-341) have no documented SysEx number: they are not covered. The JX-10 numbers the notes of its split points from 0 for A0, 21 less than MIDI: 7 is E1 and 38 is B3 (FACT-HWT-196). The table of the MKS-70, from 21 to 108 (FACT-MKE-081, OCR text), is therefore read as notes, A0 to C8, and not as the values sent.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the data file, When the Patch parameters are listed, Then there are 33, each with one SysEx number, all different.
  - Given "Upper chromatic shift", When the value `68H` is read, Then it means -24 semitones, and `18H` means +24.
  - Given both split points, When their range is read, Then it goes from 0, the note A0, to 87, the note C8.
- **Dependencies**: RQ-PRM-001

### RQ-PRM-004: Position of stepped values
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a value of a stepped parameter is received, SuperJX SHALL show the last position whose value is lower than or equal to it, and keep the received value.
- **Rationale**: The positions are sent as `00H`, `20H`, `40H`, `60H` (FACT-VEC-250), but each one covers a range of 32 values (FACT-MKF-085, OCR text). Positions and ranges serve display and editing: replacing a received value would break the exact conversion (RQ-SYX-003, RQ-SYX-010).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given "DCO1 Range", When `3FH` is received, Then the position is 8' and the value stays `3FH`; `40H` gives 4'.
  - Given "DCO1 Range" set to 8' by the user, When it is encoded, Then the value is `20H`.
- **Dependencies**: RQ-PRM-001

### RQ-PRM-006: Displayed scale of continuous values
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL show each value of a continuous parameter on the scale of the JX-10 display, given by the data file, and keep the raw value for editing, sending and saving.
- **Rationale**: Owner's choice (2026-12-23): the user reads the same number as on the JX-10. Scales: 00 to 99 (FACT-VEC-100 to FACT-VEC-106, FACT-VEC-065, FACT-VEC-072, FACT-VEC-085, FACT-VEC-088), -12 to +12 (FACT-VEC-099), -50 to +50 (FACT-VEC-100, FACT-VEC-065, FACT-VEC-082, FACT-VEC-083), 01 to 99 (FACT-VEC-089), 1 to 100 (FACT-VEC-072), and notes where C4 is the middle C and `+` a sharp (FACT-VEC-067). No document gives the conversion: each displayed value takes an equal share of the raw values, like the steps (RQ-PRM-004). The supplied Tones agree: `3EH`, `40H` and `42H`, the most frequent DCO1 tunes, all give 0. **Hardware**: compare some raw values with the display; a gap of one unit is possible.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given "LPF Cutoff", When its raw value is `00H`, `40H` or `7FH`, Then `00`, `50` or `99` is shown.
  - Given "DCO1 Tune", When its raw value is `00H`, `40H` or `7FH`, Then `-12`, `00` or `+12` is shown.
  - Given "Upper Split Point", When its raw value is 7, 38, 39 or 40, Then `E1`, `B3`, `C4` or `C+4` is shown (FACT-HWT-196).
  - Given "Upper Tone Number", When its raw value is 0, Then `1` is shown.
  - Given "LPF Cutoff" received as `41H`, When it is shown then sent, Then `50` is shown and `41H` is sent.
- **Dependencies**: RQ-PRM-001, RQ-PRM-004, RQ-SYX-010

### RQ-PRM-007: Help text of each parameter
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The description of each parameter that has a control SHALL hold a help text in English of at most 220 characters, with the facts on which it rests.
- **Rationale**: Asked by the owner on 2026-12-29 for RQ-GUI-024, with the manuals as the source: the tables of the Vecoven manual (FACT-VEC-065 to FACT-VEC-091, FACT-VEC-099 to FACT-VEC-106), completed by an article of Roland's product specialist on the sound (FACT-PRG-004 to FACT-PRG-006, FACT-PRG-010, FACT-PRG-014, OCR text). The text stays with the other data of the parameter (RQ-PRM-001). The two extensions share the control, hence the text, of the key mode and of the bend range; the two Tone numbers have no control.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given the descriptions, When they are read, Then each parameter that has a control has a text, and none exceeds the limit.
  - Given a description whose text is empty or too long, When it is read, Then it is refused, as in RQ-PRM-005.
- **Dependencies**: RQ-PRM-001, RQ-PRM-005, RQ-GUI-015

### RQ-PRM-005: Rejection of an invalid description
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the data file holds a missing field, a repeated number or a value above 127, THEN SuperJX SHALL refuse the whole file and name the faulty entry.
- **Rationale**: A wrong number would change another parameter of the synthesizer without notice. The manual itself writes the maximum as `F7H (0-127)` where `7FH` is meant (FACT-VEC-247).
- **Priority**: Must
- **Acceptance Criteria**: Given two parameters with the same SysEx number, When the file is read, Then it is refused and the message names both.
- **Dependencies**: RQ-PRM-001
