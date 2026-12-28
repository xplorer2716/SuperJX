# FTR-SYX-001: JX-10 SysEx messages

## Overview
Conversion between the SysEx messages of the JX-10 and the values of Tones and Patches, without any MIDI device.
Source: `spec_jx10_editor_vst3.md` sections 4.3 and 6, N4.

All the messages start with `F0 41 <operation> <channel> 24` and end with `F7`; the level is `20` for a Tone and `30`
for a Patch.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: FTR-MID-001, FTR-TON-001, FTR-PAT-001, future library

---

## Functional Requirements

### RQ-SYX-001: Encoding of one parameter
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a parameter value is to be sent, the codec SHALL produce an IPR message (`36`) with the control channel, the level, the group, the parameter number and the value.
- **Rationale**: FACT-VEC-247 (Tone), FACT-VEC-210 (Patch). Group `01` is Upper (Tone A) and `02` is Lower (Tone B): FACT-VEC-247 and FACT-MKF-085 agree, against the CTRLR panel cited in the specification. The group of a Patch is always `01`.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given control channel 1, When Tone A "LPF Cutoff" = 64 is encoded, Then the message is `F0 41 36 00 24 20 01 22 40 F7`.
  - Given the same for Tone B, When it is encoded, Then the seventh byte is `02`.
- **Dependencies**: RQ-PRM-002, RQ-PRM-003

### RQ-SYX-002: Decoding of parameter changes
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN an IPR message is received, the codec SHALL give each parameter and value it holds, in their order.
- **Rationale**: One IPR message can hold several pairs on the MKS-70 (FACT-MKE-085, FACT-MKF-085, OCR text), but the Vecoven manual shows one (FACT-VEC-247): SuperJX sends one and accepts several. The IPR messages of the supplied JX-8P files hold up to seven.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an IPR message with two pairs, When it is decoded, Then two changes are given in the same order.
  - Given a pair whose parameter number is undescribed, When it is decoded, Then it is given with its number, and the other pairs are kept.
- **Dependencies**: RQ-PRM-002, RQ-PRM-003

### RQ-SYX-003: Conversion of a whole Tone
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a whole Tone is sent or received, the codec SHALL convert it to or from an APR message (`35`) with 59 data bytes, the byte at position N being parameter N.
- **Rationale**: FACT-VEC-207, FACT-VEC-209, FACT-GBC-055.
- **Priority**: Must
- **Acceptance Criteria**: Given `DemoTone.syx` (FACT-SXT-001), When it is decoded then encoded, Then the 67 bytes are identical.
- **Dependencies**: RQ-PRM-002

### RQ-SYX-004: Conversion of a whole Patch
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a whole Patch is sent or received, the codec SHALL convert it to or from an APR message (`35`) with 53 data bytes, the parameters `00H` to `34H`; it SHALL also accept 51 data bytes, and then report that `33H` and `34H` are not in the message.
- **Rationale**: The JX-10 sends 53 bytes (FACT-HWT-006), as does an MKS-70 with the ROM of Roland; the 51 of the manuals (FACT-VEC-205, FACT-MKE-083) are an error of Roland, whose own table has 53 parameters (FACT-HWT-133). Messages of 51 bytes made by programs that follow the manuals are accepted. The JX-10 also accepts 53 bytes (FACT-HWT-134).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given each message received from the JX-10 in the reports of the hardware check, When it is decoded then encoded, Then the bytes are identical.
  - Given a Patch APR message of 53 data bytes, When its parameters are read, Then `00H` to `34H` have a value.
  - Given a Patch APR message of 51 data bytes, When its parameters are read, Then `00H` to `32H` have a value and `33H` and `34H` are marked as unknown.
- **Dependencies**: RQ-PRM-003

### RQ-SYX-005: Conversion of program numbers
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a Tone or Patch number is sent or received, the codec SHALL convert it to or from a PGR message (`34`).
- **Rationale**: The JX-10 sends 10 bytes (FACT-HWT-007), as the Vecoven manual shows (FACT-VEC-204, FACT-VEC-206, FACT-VEC-208). The MKS-70 manual (FACT-MKE-083, FACT-MKE-084, OCR text) and the 62 PGR messages of the supplied JX-8P files (FACT-SXJ-001) have 11, with `00` before the number. SuperJX sends 10 and accepts both. A number sent alone did not bring a Patch back on a JX-10 in Patch edit mode (FACT-HWT-135): nor did it have an answer with the normal display (FACT-HWT-202), so that SuperJX selects a Patch by a program change and a Tone by a parameter of the Patch (ADR-SYC-001). The panel numbers the Tones from 1 to 100, the messages from 0 to 99 (FACT-MKE-079).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the Tone number 12 for Tone B on control channel 1, When it is encoded, Then the message is `F0 41 34 00 24 20 02 0C 00 F7`.
  - Given the same message with `00` before the number, or with another last data byte, When it is decoded, Then the number is 12.
- **Dependencies**: None

### RQ-SYX-006: Decoding of Tones in a bulk dump
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a bulk dump message (`37`) of a Tone is received, the codec SHALL give its memory (internal or cartridge), its number and its 59 data bytes.
- **Rationale**: FACT-VEC-297. The Patches of a bulk dump are excluded: they have 48 bytes (FACT-VEC-296) against 53 in an APR message, and no document explains the difference. A real dump is needed.
- **Priority**: Should
- **Acceptance Criteria**: Given a bulk dump message made from the bytes of `DemoTone.syx`, When it is decoded, Then the Tone is the same as with the APR message.
- **Dependencies**: RQ-SYX-003

### RQ-SYX-007: Conservation of undescribed bytes
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The codec SHALL keep the received value of the bytes that no parameter describes and send it back unchanged.
- **Rationale**: Bytes `0AH`, `17H`, `18H`, `19H` and `39H` of a Tone (FACT-GBC-059) and `25H` and `2EH` of a Patch (FACT-MKE-082, OCR text) are undescribed; losing them could change a sound (specification N1).
- **Priority**: Must
- **Acceptance Criteria**: Given a Tone whose byte `17H` is `55H`, When it is decoded then encoded, Then byte `17H` is `55H`.
- **Dependencies**: RQ-SYX-003, RQ-SYX-004

### RQ-SYX-008: Rejection of an unsupported message
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a message is truncated, holds a data byte above `7FH`, or comes from another device or format, THEN the codec SHALL refuse it, give the first reason in the order format, length, value, and change no value.
- **Rationale**: 1 of the supplied files is one byte short. The JX-8P uses the format `21`, whose conversion belongs to the library (specification L4). Tone files made by GB-800 can hold `FFH` in undescribed bytes (FACT-GBC-061): they are refused here, and their repair belongs to the library.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an APR message with 58 data bytes, When it is decoded, Then the reason is "length".
  - Given a JX-8P file, even one byte short, When it is decoded, Then the reason is "format".
  - Given an IPR message with an odd number of parameter bytes, When it is decoded, Then the reason is "length".
- **Dependencies**: None

### RQ-SYX-009: Message separation in a byte stream
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a file or a byte stream is read, the codec SHALL give each complete SysEx message and ignore the bytes outside messages.
- **Rationale**: The supplied files hold 1, 2 or 44 messages (FACT-SXJ-063), and one has a byte outside its messages. Same need as in Xplorer (FACT-XPC-1959).
- **Priority**: Must
- **Acceptance Criteria**: Given two messages separated by other bytes, When the stream is read, Then two messages are given.
- **Dependencies**: None

---

## Non-Functional Requirements

### RQ-SYX-010: Accuracy on real patch files
- **Category**: Non-Functional
- **NFR Type**: Reliability
- **EARS Type**: Ubiquitous
- **Statement**: The codec SHALL give back, byte for byte, each JX-10 file of `agnos-process/0.facts/patches/` that it decodes.
- **Metric**: 100 % of the files in format `24`, 0 crash on all the files
- **Measurement Method**: Automated test over the whole folder, without hardware
- **Priority**: Must
- **Acceptance Criteria**: Given all the files of the folder, When each one is decoded then encoded, Then those in format `24` are identical and the others are refused with a reason.
- **Dependencies**: RQ-SYX-001 to RQ-SYX-009
