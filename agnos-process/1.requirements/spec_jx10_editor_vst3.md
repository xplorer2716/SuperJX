# VST3 editor / librarian for the Roland JX-10 (Vecoven 3.x ROM) — High-level specification

Version 0.1, 2026-12-23. Input to an AGNOS project. Items marked "to be confirmed" are not decisions.

## 1. Objective
Edit Tones A (Upper) and B (Lower) simultaneously, edit Patches and manage a sound library. Open-source project, licensed under AGPL-3.0.

## 2. Scope
- Target: JX-10 with Vecoven 3.x ROM (exact version to be confirmed).
- Out of scope for V1: stock ROM, ROM 4.x (different parameters), Kiwi-SJX, MKS-70, editing of the Vecoven functions (arpeggiator, chords, C1/C2).
- Connection: MIDI IN and OUT connected to the computer.
- Deliverables: VST3 plugin (Windows, macOS) and standalone application. No particular DAW targeted.

## 3. Priorities
1. Reliable A/B editor.
2. Library and backup.

## 4. Functional requirements

### 4.1 Tone editing (priority 1)
- E1. Display A and B side by side, with sections and drawn envelopes.
- E2. Edit each Tone independently.
- E3. Copy A to B and B to A.
- E4. Link A+B: a setting applies to both. To be confirmed: identical value (proposed) or preserved offset.
- E5. Name the Tones.
- E6. Read the current state of both Tones and of the Patch from the synth (feasibility to be checked against the firmware).

### 4.2 Patch editing (priority 1)
- P1. Mode (Whole, Dual, Split), split point, balance, portamento and other Patch parameters.

### 4.3 MIDI communication (priority 1)
- M1. Configurable editing transport: **SysEx** or **NRPN**.
- M2. Choice of ports and MIDI channel.
- M3. Follow in real time the changes made on the synth (including from the PG-800).
- M4. Throttle outgoing messages so as not to overload the synth.
- M5. Do not create loops: a received value is not sent back.
- M6. Indicate when a function is unavailable with the selected transport.

### 4.4 DAW integration (priority 1)
- D1. Automatable parameters, distinct for A and B.
- D2. Complete sound saved in the project.
- D3. On reload, send the project's sound to the synth, without writing to its memory.

### 4.5 Library (priority 2)
- L1. Manage Tones and Patches separately.
- L2. Organize and search (name, tags, favorites, banks).
- L3. Import and export `.syx` files.
- L4. Import JX-8P sounds (format conversion).
- L5. Back up and restore the whole synth memory, with confirmation before overwriting.

## 5. Non-functional requirements
- N1. No sound is lost without confirmation.
- N2. Works without a connected synth (editing and library).
- N3. Parameter descriptions held in data external to the code (to prepare for 4.x).
- N4. Automated tests of the MIDI encoding with real `.syx` files, without hardware.
- N5. The user interface is in English.

## 6. Protocol data (to be validated on the hardware)
- Parameter in SysEx: `F0 41 36 0n 24 ll 0g pp vv F7`. `0n` = MIDI control channel (0-15 for channels 1-16), `ll` = 20 (Tone) or 30 (Patch), `0g` = 01 or 02.
- JX-8P: format byte `21` instead of `24`.
- The 3.21 manual also describes the dumps (APR, bulk `37H`).
- NRPN: distinct numbers exist for A, B and A+B (cutoff example: 23, 151, 279). Full table: `SuperJX_NRPN.pdf`.
- Contradiction to resolve: the CTRLR `MKS-PG800` panel sends its "A" panel to group 02.

## 7. Risks to address first
| Risk | Verification |
|---|---|
| Some DAWs or VST3 hosts do not pass SysEx through | Prototype; direct access to the MIDI port from the plugin |
| NRPN does not cover everything (dumps, names, Patch; feedback from the synth) | Read the NRPN table, capture the traffic |
| MIDI port already taken by the DAW (notably on Windows) | Prototype on both systems |
| JX-10 MIDI buffer overflow | Measure the minimum delay between messages |
| ROM version (3.00 to 3.14 and later) | Record the version, read the release notes |

Consequence: real-time following (M3) and backup (L5) may require SysEx, even if editing is done with NRPN.

## 8. Proposed technical choices (not decided)
JUCE, C++. Check that the JUCE and VST3 licenses are compatible with AGPL-3.0.

## 9. Data to provide to the project
- Vecoven 3.21 manual and `SuperJX_NRPN.pdf`: https://www.vecoven.com/superjx/downloads/files/
- MIDI captures from the JX-10 (PG-800, Patch change, bulk dump).
- `.syx` files: Tones, Patches, full backup, JX-8P sounds.
- Screenshots of existing editors (for inspiration, without copying their graphics).
- CTRLR `MKS-PG800` panels (check the rights before any reuse).

## 10. V1 acceptance criteria
- Each parameter of Tones A and B changed in the application changes the sound of the correct Tone.
- A reloaded DAW project reproduces the same sound.
- A full backup followed by a restore gives an identical memory (dump comparison).

## 11. Open questions
- Exact ROM version.
- Behavior of the A+B link (E4).