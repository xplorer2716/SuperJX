# PLAN-GUI-001: Editor window

## Overview
Window that edits both Tones and the Patch of a JX-10, in the plugin and in the standalone program. Functional work first,
look later (owner, 2026-12-23): the panel has its colours and its grooves at once, its grain and its wordmark at the end.

Order, in two sessions of at most ten tasks:
1. Session EDT: TASK-GUI-001 to TASK-GUI-003, TASK-DSN-004 (PLAN-DSN-001), then TASK-GUI-004 to TASK-GUI-009. **First trial by
   the owner on the JX-10 after TASK-GUI-005**, in the standalone program.
2. Next session: TASK-DSN-006, TASK-GUI-010, TASK-GUI-011, TASK-DSN-007, then the look (TASK-DSN-011, TASK-DSN-012).

What TASK-DSN-006 and TASK-DSN-007 describe and the window needs earlier is drawn here: canvas (TASK-GUI-002), connection state
(TASK-GUI-004), section titles and Tone letters (TASK-GUI-005). These two tasks keep the rest.

Not covered: saving of the MIDI settings (RQ-STA-003, RQ-DAW-007), so that the ports are chosen again at each start; host
parameters (FTR-DAW-001); library.

## References
- **Requirements**: RQ-GUI-001 to RQ-GUI-020, RQ-DSN-005, RQ-DSN-006, RQ-DSN-008, RQ-DSN-012, RQ-DSN-014, RQ-MID-001, RQ-MID-002, RQ-MID-004, RQ-MID-010, RQ-TON-002 to RQ-TON-004, RQ-PAT-001 to RQ-PAT-003, RQ-PAT-005
- **ADRs**: ADR-GUI-001, ADR-DSN-001, ADR-MID-001, ADR-PRM-001, ADR-BLD-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-GUI-001: Host the editing session
- **Tier**: L
- **Status**: Done
- **Description**: Relay owned by the processor, which holds the session, applies its messages on the message thread, remembers the state of both ports and tells one listener. The session gives its transport and its channel, which it only accepts today.
- **Requirement refs**: RQ-MID-001, RQ-MID-002, RQ-MID-007, RQ-MID-010, RQ-MID-012, RQ-GUI-012
- **ADR refs**: ADR-GUI-001 (DEC-GUI-001, DEC-GUI-002), ADR-MID-001 (DEC-MID-002, DEC-MID-006)
- **Acceptance Criteria**:
  - Given a simulated input that receives a change, When the message loop runs, Then the listener is told once and the session holds the value.
  - Given no listener, When an open output disappears, Then a listener set afterwards reads the failure with the name of the port.
  - Given a request of `dispatch()` that waits, When the relay is destroyed, Then nothing is called afterwards.
  - Given a processor created then destroyed, When the MIDI devices are looked at, Then none was used.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: `ctest --preset plugin`: 211 of 211 passed, `ctest --preset core`: 165 of 165, clean copy of `core`: all passed, none skipped. Relay told once for each change, on the message thread; failure read by a later listener with the name of its port; nothing told after the destruction (`SessionRelayTests.cpp`); no MIDI device used by a new processor (`ProcessorTests.cpp`).
- **Assumptions**: The transport and the channel are told as changes of the connection, as the ports are, since the same display shows them.

### TASK-GUI-002: Open the scaled window
- **Tier**: M
- **Status**: Done
- **Description**: Window of the plugin with the logical canvas, its single transform, its limits of size, and a panel with its gradient and its grooves, drawn once for each size. It replaces the plain JUCE window.
- **Requirement refs**: RQ-GUI-015, RQ-DSN-008, RQ-DSN-010, RQ-DSN-013
- **ADR refs**: ADR-DSN-001 (DEC-DSN-007, DEC-DSN-010), ADR-GUI-001
- **Acceptance Criteria**:
  - Given the window at 100 %, When its width is doubled, Then its height is doubled and the canvas keeps its logical size.
  - Given a size requested below `canvas.scaleMinimum` or above `canvas.scaleMaximum`, When it is applied, Then the limit is used.
  - Given the window drawn twice at the same size, When the panel is looked at, Then its image was computed once.
- **Dependencies**: TASK-GUI-001
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 214 of 214 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. Doubled width gives doubled height and an unchanged logical canvas; sizes at 10 % and 500 % give 75 % and 200 %; the same image is returned for the same scale (`EditorWindowTests.cpp`).
- **Assumptions**: New tokens with the values of the mockup: `stroke.groove` 1.8, `material.edgeLight` 0.13, `material.edgeShadow` 0.50. The vertical grooves take the thickness and the lit edge of the horizontal ones (1.6 and 0.35 in the mockup). The grain and the rounded lower edge of the panel wait for the work on the look.

### TASK-GUI-003: Compute the control layout
- **Tier**: M
- **Status**: Done
- **Description**: Table of the controls of a Tone and of the Patch, with their kind, parameters, steps and rectangles, and of the section titles, from the descriptions and the tokens, by the rules of the mockup.
- **Requirement refs**: RQ-GUI-001, RQ-GUI-002, RQ-GUI-003, RQ-GUI-007, RQ-DSN-012
- **ADR refs**: ADR-GUI-001 (DEC-GUI-003), ADR-PRM-001, ADR-DSN-001
- **Acceptance Criteria**:
  - Given the descriptions, When the table of a Tone is computed, Then it holds 44 controls, each in the section of its parameter, inside the column and without overlap.
  - Given both columns, When their rectangles are compared, Then they differ only by the distance between the columns.
  - Given the descriptions, When the table of the Patch is computed, Then its 31 controls cover the 33 parameters, and that of the key mode has six steps.
  - Given "LPF Cutoff", "DCO1 Waveform", "Upper Hold" and "Upper Chromatic Shift", When their kinds are read, Then they are a slider, a selector, a key and a slider.
  - Given any control, When its pointer targets are read, Then none is narrower or lower than `size.targetMinimum`.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 218 of 218 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. 44 controls in the column and 31 in the Patch area for 33 parameters, no overlap, no target under 24 units, kinds of the four examples as written (`ControlLayoutTests.cpp`).
- **Assumptions**: New tokens with the values of the mockup: `layout.patchOffset`, `layout.titleOffset`, `layout.controlOffset`, `layout.envelopeSpace`, `size.toggleHeight`. Both columns are one table and `columnDistance()`. Sections start on whole units. A key is operated with its light. One expectation of a new test was corrected: the scale of PART A and PART B is in two parts, on both sides of ASSIGN, as on the mockup.

### TASK-GUI-004: Connect the connection state
- **Tier**: L
- **Status**: Done
- **Description**: Display of the ports with its lights, menu of the ports and of the channel, keys SYSEX and NRPN.
- **Requirement refs**: RQ-GUI-012, RQ-GUI-014, RQ-GUI-015, RQ-GUI-018, RQ-MID-001, RQ-MID-002, RQ-MID-010, RQ-DSN-005
- **ADR refs**: ADR-GUI-001 (DEC-GUI-002, DEC-GUI-005), ADR-DSN-001 (DEC-DSN-005)
- **Acceptance Criteria**:
  - Given a port open, not chosen and failed, When the three states are drawn, Then each has its own text and its own light: the port name, NO INPUT or NO OUTPUT, FAILED.
  - Given a port name of 40 characters that failed, When its line is written, Then it holds its first 9 characters and FAILED, in 20 characters.
  - Given the menu open, When another output or another channel is chosen, Then the session uses it and the display shows it.
  - Given SysEx chosen, When the key NRPN is pressed, Then its light alone is on and the session uses NRPN.
  - Given the window closed then opened, When the display is read, Then it shows the same state.
- **Dependencies**: TASK-GUI-001, TASK-GUI-002, TASK-DSN-004
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 228 of 228 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. Texts and lights of the three states, name of 40 characters that failed, choices of the menu, key NRPN, and window closed then opened checked with simulated ports (`ConnectionPanelTests.cpp`). The menu was not opened on a screen: the tests run the action of its items.
- **Assumptions**: New tokens with the values of the mockup: `layout.connectionWidth`, `layout.headerTitleOffset`, `layout.stateOffset`, `size.transportWidth`. A character of a port name that the display does not have is shown as `?`. The menu opens with the mouse only; the keyboard focus of the displays comes with TASK-GUI-008.

### TASK-GUI-005: Connect the Tone columns
- **Tier**: L
- **Status**: Done
- **Description**: Both columns with their letter, title, section titles and 44 controls each, which read and change the session. The place of the envelopes stays empty until TASK-GUI-010.
- **Requirement refs**: RQ-GUI-001, RQ-GUI-002, RQ-GUI-003, RQ-DSN-006, RQ-DSN-014, RQ-TON-001
- **ADR refs**: ADR-GUI-001 (DEC-GUI-003, DEC-GUI-004), ADR-DSN-001 (DEC-DSN-005)
- **Acceptance Criteria**:
  - Given each control of each Tone, When it is moved, Then its parameter alone changes in the session, with a value of its description.
  - Given a change received from the synthesizer, When it is told, Then the control shows it and nothing is sent.
  - Given a raw value between two steps, When it is received, Then the light is that of the step that the JX-10 uses (RQ-PRM-004).
  - Given a window that opens, When its controls are read, Then they show the values of the session.
  - Given the standalone program and the JX-10, When the owner moves controls on both sides, Then each side follows the other.
- **Dependencies**: TASK-GUI-003, TASK-GUI-004
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 232 of 232 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. The first four criteria are checked with simulated ports on the 88 controls (`ToneColumnTests.cpp`). Image of the window compared by eye with the mockup: same places, texts and colours. Last criterion, on the JX-10 of the owner on 2026-12-27 (standalone program, SysEx): a Patch chosen on the panel gives its three names, its lit keys and 70 of its 71 slider values; 5 Tone controls moved on the panel are followed; 4 moved in the window, of both Tones, are read on the JX-10. About 550 changes per second on 8 sliders for 28 s: the JX-10 has the last value of each (FACT-HWT-198); not tried while notes are played. Gaps, outside this task: split points shifted by 21 notes, and resonance 32 shown as 25 for 24 on the JX-10 (RQ-PRM-003, RQ-PRM-006).
- **Assumptions**: New tokens with the values of the mockup: `layout.letterInset`, `layout.letterOffset`, `layout.titleGap`, `layout.nameInset`, `size.letterPlate`. The next tasks started before the trial, since the owner asked on 2026-12-24 to go on without them.

### TASK-GUI-006: Connect the Patch area
- **Tier**: M
- **Status**: Done
- **Description**: The 31 controls of the Patch, those of the key mode and of the bend range joining two parameters each, and the unavailable state of the area with NRPN.
- **Requirement refs**: RQ-GUI-007, RQ-GUI-013, RQ-PAT-001, RQ-PAT-002, RQ-PAT-003, RQ-MID-004
- **ADR refs**: ADR-GUI-001 (DEC-GUI-003, DEC-GUI-004), ADR-DSN-001
- **Acceptance Criteria**:
  - Given the key mode control, When T-Voice is pressed, Then both its parameters are set in the session, and its light alone is on.
  - Given a Patch whose extension values are unknown, When it is shown, Then the control shows the value that the known parameter gives.
  - Given NRPN chosen, When the area is shown, Then its controls do not move, no light is on and "NOT AVAILABLE WITH NRPN" is written; and SysEx chosen again gives them back with their values.
- **Dependencies**: TASK-GUI-005
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 238 of 238 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. The six key modes, the five bend ranges, an old Patch received without its last two values, the 29 other controls and the change to NRPN and back are checked with simulated ports (`PatchAreaTests.cpp`). Image of the window compared by eye with the mockup, with both transports.
- **Assumptions**: The reason replaces the name of a section that is too narrow for both (PERFORMANCE, CHASE PLAY). The places of the chromatic shift go from -24 to +24, the zero in the middle. `ControlSections` holds what the columns and the Patch area share.

### TASK-GUI-007: Fill the fluorescent displays
- **Tier**: M
- **Status**: Done
- **Description**: Patch name and last edited value on the main display, name of each Tone in its column, and measure of the time between a change and the end of its drawing.
- **Requirement refs**: RQ-GUI-008, RQ-GUI-009, RQ-GUI-016, RQ-PRM-006
- **ADR refs**: ADR-GUI-001 (DEC-GUI-004), ADR-DSN-001 (DEC-DSN-008)
- **Acceptance Criteria**:
  - Given "DCO1 LFO mod depth" of Tone B moved to the displayed value 80, or received with it, When the display is read, Then its second line holds `B DCO1 LFO MOD DEPTH` and `80`.
  - Given a whole Tone received or copied, When it is told, Then its name changes and the second line does not.
  - Given the link on, When a value is moved, Then the target on the second line is `A+B`.
  - Given every parameter with each of its values, When its line is written, Then it holds in 32 characters.
  - Given 50 changes per second for 60 seconds from a simulated input in the standalone program, When the times are read, Then 95 % are at most 100 ms.
- **Dependencies**: TASK-GUI-005, TASK-GUI-006
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 242 of 242 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. The first four criteria are checked with simulated ports (`DisplaysTests.cpp`), the fourth with every value of the 77 parameters. Last criterion, on 2026-12-28 with `superjx_window_timing`, 60 s on the screen in use of the virtual machine: 3000 changes of 3000 drawn, median 12.9 ms, 95 % at 19.3 ms, longest 34.2 ms, last value shown (55, hence 42); an empty window was drawn 61.6 times per second. The first try, on an unattended screen, could not measure. As an indication, JUCE by software needs 3 ms on average to draw one change, 17 ms at most.
- **Assumptions**: New tokens with the values of the mockup: `size.372`, `layout.displayInset`, `layout.displayOffset`. The value is at the right end of the line. A key mode or a bend range is shown as one parameter. The time is counted from the reception, a little before the notification.

### TASK-GUI-008: Enter names on the displays
- **Tier**: M
- **Status**: Done
- **Description**: Entry of the Patch name and of the Tone names at their place, with a cursor, the Enter key to apply and the Escape key to give up.
- **Requirement refs**: RQ-GUI-011, RQ-GUI-013, RQ-TON-004, RQ-PAT-005, RQ-DSN-005
- **ADR refs**: ADR-GUI-001 (DEC-GUI-006), ADR-DSN-001
- **Acceptance Criteria**:
  - Given a Tone name being typed, When an eleventh character or `é` is typed, Then it is not added.
  - Given a name being typed, When Escape is pressed or the display loses the keyboard, Then the earlier name is shown and nothing is sent.
  - Given a name being typed, When Enter is pressed, Then the session holds it, completed with spaces.
  - Given NRPN chosen, When a Tone name is double-clicked, Then no entry opens.
- **Dependencies**: TASK-GUI-007
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 245 of 245 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. The four criteria are checked on the displays of A, B and the Patch, by giving them the double click and the keys (`NameEntryTests.cpp`). Image of an entry looked at. Real keyboard focus not tried: tests have no window of the system.
- **Assumptions**: The cursor is a bar at the bottom of a cell, in `display.phosphorCore`; the ring of the keyboard is on the frame. A name received during an entry is shown when the entry ends. With NRPN, the reason is written on the line of the column for a Tone name, and in the titles of the Patch area only for the Patch name, since the main display still shows the edited values. The plugin now asks the host for the keyboard (`EDITOR_WANTS_KEYBOARD_FOCUS`).

### TASK-GUI-009: Connect the command strip
- **Tier**: M
- **Status**: Done
- **Description**: Key of the A+B link with its light, and both copy keys with their confirmation.
- **Requirement refs**: RQ-GUI-005, RQ-GUI-006, RQ-GUI-013, RQ-TON-002, RQ-TON-003
- **ADR refs**: ADR-GUI-001 (DEC-GUI-005), ADR-DSN-001 (DEC-DSN-005)
- **Acceptance Criteria**:
  - Given the link off, When its key is pressed, Then its light is on and no value changes; and when the Resonance of A is then moved, that of B moves with it.
  - Given "A > B" pressed, When the question is shown, Then it names Tone B; refused, no value changes; accepted, the column B shows the values and the name of A.
  - Given the window closed while the question is shown, When it is destroyed, Then no copy is made.
  - Given NRPN chosen, When the copy keys are shown, Then they are unavailable, with the reason.
- **Dependencies**: TASK-GUI-007
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 248 of 248 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. Link, both copies accepted and refused, window closed while the question is shown, and NRPN are checked with simulated ports (`CommandStripTests.cpp`). Images of the strip, of the question and of the NRPN state compared by eye with the mockup.
- **Assumptions**: New tokens with the values of the mockup: `size.40`, `size.46`, `size.141`, `size.291`, `layout.copyOffset`, `layout.copyKeyOffset`, `layout.linkOffset`, `size.commandKeyWidth`, `size.copyKeyHeight`, `size.linkKeyHeight`. The reason is written below the copy keys, on two lines. The link stays available with NRPN.

### TASK-GUI-010: Connect the envelopes
- **Tier**: M
- **Status**: Done
- **Description**: Drawing of TASK-DSN-006 placed in the four envelope sections and drawn again at each change of its four values.
- **Requirement refs**: RQ-GUI-004, RQ-GUI-016
- **ADR refs**: ADR-GUI-001 (DEC-GUI-004), ADR-DSN-001
- **Acceptance Criteria**:
  - Given an attack moved or received, When it is told, Then its envelope alone is drawn again.
  - Given Tone A copied to Tone B, When the envelopes are compared, Then those of B are those of A.
- **Dependencies**: TASK-GUI-005, TASK-DSN-006
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 253 of 253 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. `EnvelopeDisplayTests.cpp` counts the requests for a drawing of the four envelopes: an attack moved or received concerns its own only, another parameter none; after a copy, the values shown by B are those of A. Image compared by eye with the mockup: same places, line and glow.
- **Assumptions**: An unknown value is drawn at the bottom, as the cap of its slider. The place of an envelope comes from the identifiers of its four parameters, in the layout.

### TASK-GUI-011: Connect the alpha dial
- **Tier**: M
- **Status**: Done
- **Description**: Dial that changes step by step the last parameter that the user changed in the window.
- **Requirement refs**: RQ-GUI-017, RQ-GUI-009, RQ-GUI-013
- **ADR refs**: ADR-GUI-001 (DEC-GUI-004), ADR-DSN-001 (DEC-DSN-005)
- **Acceptance Criteria**: those of RQ-GUI-017.
- **Dependencies**: TASK-GUI-007, TASK-DSN-004
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 257 of 257 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. Each criterion of RQ-GUI-017 has its case in `AlphaDialTests.cpp`: one step from 80 gives 81 on the display and the slider and in the message sent; a received value does not change what the dial edits; a step starts from a copied value; nothing at a limit, before a first change, nor when unavailable. Turned with the pointer, the wheel and the arrow keys. Image compared by eye with the mockup: same place and look.
- **Assumptions**: A step goes to the next value that the JX-10 shows, since 28 of the 100 shown values stand for two values of the MIDI range. 36 steps for a turn. The dial is drawn as unavailable before the first change of the window, since it would do nothing (RQ-DSN-014). With the link on, it edits the parameter that was moved, and the other Tone follows. New tokens with the values of the mockup: `layout.dialInset`, `layout.dialOffset`, `layout.dialNameInset`, `layout.dialNameOffset`.

### TASK-GUI-012: Apply the owner's window corrections
- **Tier**: L
- **Status**: Done
- **Description**: Capitals only on the displays and in name entry, no reason below the copy keys, arrow to the left on the copy key of B, new line below the wordmark.
- **Requirement refs**: RQ-GUI-006, RQ-GUI-010, RQ-GUI-011, RQ-GUI-013, RQ-TON-004, RQ-PAT-005, RQ-DSN-013
- **ADR refs**: ADR-DSN-001 (DEC-DSN-008)
- **Acceptance Criteria**: those of RQ-GUI-006, RQ-GUI-010, RQ-GUI-011 and RQ-GUI-013.
- **Dependencies**: TASK-GUI-011
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 263 of 263 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. Window and component sheet images read at 100 %, SysEx and NRPN.
- **Assumptions**: Capitals are made by the drawing, so names and port names keep their data. A lower case letter already in an edited name is sent back as it was. The lower case entries of the segment table are zeros, so that its indexes and the mockup script stay valid.

### TASK-GUI-013: Draw the LFO waves
- **Tier**: M
- **Status**: Done
- **Description**: Drawing of the wave of the LFO above the LFO section of each Tone, sharing the glass, grid and line of the envelopes.
- **Requirement refs**: RQ-GUI-019, RQ-GUI-004, RQ-GUI-016
- **ADR refs**: ADR-DSN-001, ADR-GUI-001 (DEC-GUI-004)
- **Acceptance Criteria**: those of RQ-GUI-019.
- **Dependencies**: TASK-GUI-010
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 263 of 263 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. `LfoDisplayTests.cpp` covers the criteria; images read at 100 %.
- **Assumptions**: The width of a period follows the rate alone, so a long delay leaves less than one period at the lowest rate. Random has two steps for each period. The tokens of the envelopes are used as they are.

### TASK-GUI-014: Remove the LFO drawings
- **Tier**: M
- **Status**: Done
- **Description**: The drawing above each LFO section goes, with its code, its tests and its place in the component sheet, since the keys show the waves (owner, 2026-12-25). It undoes TASK-GUI-013.
- **Requirement refs**: RQ-GUI-004, RQ-GUI-019, RQ-GUI-020
- **ADR refs**: ADR-GUI-001 (DEC-GUI-004)
- **Acceptance Criteria**: the last one of RQ-GUI-004.
- **Dependencies**: TASK-GUI-013, TASK-DSN-015
- **Assignee**: AI
- **Verification**: GCC on Linux. New scenario seen failing (3 drawings for 2 in each column), then `plugin` 284 of 284 and `core` 166 of 166 passed, `core` in a clean copy, 0 skipped; 287 tests before, less the four of the LFO drawing. Capture read at 100 %: no display above the LFO. Not built with MSVC.
- **Assumptions**: The controls of the LFO keep their place, so that the third row stays aligned. `PlotDisplay` stays apart from `EnvelopeDisplay`, its only use now.

### TASK-GUI-015: Reorder the Lower and Upper parts
- **Tier**: M
- **Status**: Done
- **Description**: LOWER [B] is on the left and UPPER [A] on the right, as on the JX-10, and the Patch area reads KEYS, LOWER [B], UPPER [A], PERFORMANCE, CHASE PLAY. The copy keys follow the columns. Corrections of the owner on the first look: whole titles in the accent of their Tone, without a plate; caption of the link as those of the copies; split points SPLL then SPLU, in the order of the columns. Asked and approved by the owner on 2026-12-28.
- **Requirement refs**: RQ-GUI-001, RQ-GUI-005, RQ-GUI-006, RQ-GUI-007, RQ-DSN-006, RQ-DSN-011, RQ-DSN-014
- **ADR refs**: ADR-GUI-001 (DEC-GUI-003), ADR-DSN-001
- **Acceptance Criteria**: those of RQ-GUI-001, RQ-GUI-005, RQ-GUI-006, RQ-GUI-007 and RQ-DSN-006.
- **Dependencies**: TASK-GUI-014
- **Assignee**: AI
- **Verification**: 5 tests failed before the code, 4 before the first corrections of the owner and 1 before the order of the split points; then `plugin` 364 of 364, clean copy of `core` 206 of 206, none skipped. Window of the standalone program and component sheet read at 100 %. `set_example_sound.sh` follows the new places, but was not run: the picture of the README is to be made again on Linux.
- **Assumptions**: The colours follow their Tone. The text "A + B", the short names of the main display and of the copy question, the host parameters and the messages do not change. The upper copy key still copies A to B.

### TASK-GUI-017: Offer the delay in the connection menu
- **Tier**: M
- **Status**: Done
- **Description**: Submenu of the delay between messages in the menu of the connection state, shared with the menu bar, and choice of 10 ms in both and in the window of the settings. A saved delay is accepted from 10 ms instead of 20 ms, or a project saved with 10 ms would be refused as a whole. The initial delay stays 20 ms. Asked by the owner on 2026-12-29.
- **Requirement refs**: RQ-GUI-014, RQ-STA-016, RQ-STA-003, RQ-DAW-007, RQ-MID-005
- **ADR refs**: ADR-STA-001 (DEC-STA-002, DEC-STA-004), ADR-GUI-001 (DEC-GUI-005)
- **Acceptance Criteria**: those of RQ-GUI-014, and those on the delay in RQ-STA-016, RQ-STA-003 and RQ-DAW-007; and, Given a saved delay of 9 ms, When it is read, Then it is refused.
- **Dependencies**: None
- **Assignee**: AI, except the trial of 10 ms on the JX-10 (owner)
- **Verification**: 5 tests seen failing before the code, then `plugin` 415 of 415 and clean copy of `core` 228 of 228, none skipped. `check_document.py`: no fault. Test "The menu of the connection state sends the sound": the entry expected before "Send sound" is now the delay. 2026-12-29: the owner reports the trial of 10 ms on the JX-10 correct.
- **Assumptions**: The submenu follows that of the control channel. A version older than this one refuses a project or a settings file saved with 10 ms.

### TASK-GUI-018: Align the labels of the connection menu
- **Tier**: M
- **Status**: Done
- **Description**: The menu of the connection state uses the labels of the menu bar, "Input", "Output", "Control channel" and "Delay between messages", and "Controller input" as the window of the settings, in place of capitals. Both menus share the same constants. Asked by the owner on 2026-12-29.
- **Requirement refs**: RQ-GUI-014, RQ-STA-016, RQ-GUI-015
- **ADR refs**: ADR-STA-001 (DEC-STA-002), ADR-GUI-001 (DEC-GUI-005)
- **Acceptance Criteria**: that of RQ-GUI-014 on the labels.
- **Dependencies**: TASK-GUI-017
- **Assignee**: AI
- **Verification**: 2 tests seen failing before the code, then `plugin` 416 of 416 and clean copy of `core` 228 of 228, none skipped. `check_document.py`: no fault.
- **Assumptions**: The capitals of the other menus, those of the numbers and of the copy, do not change: the owner only named this one.

### TASK-GUI-019: Remove the capitals of the menu titles
- **Tier**: M
- **Status**: Done
- **Description**: The titles of the lists of the numbers, and the questions of a copy and of a loss of edits, are written as in a sentence. Asked by the owner on 2026-12-29.
- **Requirement refs**: RQ-GUI-015, RQ-GUI-006, RQ-SYC-002, RQ-SYC-003, RQ-SYC-005
- **ADR refs**: ADR-GUI-001 (DEC-GUI-005), ADR-SYC-001 (DEC-SYC-004)
- **Acceptance Criteria**: that of RQ-GUI-015 on the titles.
- **Dependencies**: TASK-GUI-018
- **Assignee**: AI
- **Verification**: 3 tests seen failing before the code, then `plugin` 417 of 417 and clean copy of `core` 228 of 228, none skipped. `check_document.py`: no fault.
- **Assumptions**: The question of the loss of edits, a menu of the same file as the list of the numbers, follows it.

### TASK-GUI-020: Name the firmware in the About window
- **Tier**: M
- **Status**: Done
- **Description**: Line "for Vecoven 3.x firmware" below the wordmark, in the About window only. New tokens `type.wordmarkNote` 9 and `type.wordmarkNoteSpacing` 1, those of the variant C chosen by the owner on 2026-12-29.
- **Requirement refs**: RQ-GUI-022, RQ-DSN-003, RQ-DSN-009
- **ADR refs**: ADR-GUI-002, ADR-DSN-001
- **Acceptance Criteria**: that of RQ-GUI-022 on this line.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: The test did not compile before the code, for want of the token; then `plugin` 420 of 420 and clean copy of `core` 228 of 228, none skipped.
- **Assumptions**: None

### TASK-GUI-021: Show help texts on the captions
- **Tier**: L
- **Status**: In Progress
- **Description**: Help text of each parameter in the description file, with its facts; one component that shows them after 1 second, on the captions, the displays and the commands; its look from the design system.
- **Requirement refs**: RQ-GUI-024, RQ-PRM-007
- **ADR refs**: ADR-GUI-001 (DEC-GUI-012), ADR-PRM-001, ADR-DSN-001
- **Acceptance Criteria**: those of RQ-GUI-024 and RQ-PRM-007.
- **Dependencies**: None
- **Assignee**: AI, the texts being read by the owner
- **Verification**: The 4 tests of the window fail when the code is disabled; `plugin` 424 of 424 and clean copy of `core` 228 of 228, none skipped. `check_document.py`: no fault. Text looked at in the component sheet. Left for the owner: the texts with a real pointer, in the standalone program and in a host.
- **Assumptions**: The titles of the sections, such as VCF, have no text.
