# FTR-GUI-001: Editor window

## Overview
Window of the plugin and of the standalone application: Tones A and B side by side, Patch, fluorescent display and
connection state. It shows and starts what FTR-TON-001, FTR-PAT-001 and FTR-MID-001 define, with the appearance of
FTR-DSN-001. Source: `spec_jx10_editor_vst3.md` E1, E3 to E5, P1, M1 to M3, M6, N1 to N3 and N5. The library
(section 4.5) is not part of it.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: JX-10 owners

---

## Functional Requirements

### RQ-GUI-001: Display of both Tones side by side
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL show at the same time Tone B in a left column titled "LOWER [B]" and Tone A in a right column titled "UPPER [A]", each parameter at the same place in both columns.
- **Rationale**: Specification E1. The same place allows a comparison without reading the captions. The JX-10 shows the Lower Tone on the left of its display (FACT-VEC-140) and has only the words LOWER and UPPER on its panel; the letters are those of the MKS-70, where A is the Upper Tone (FACT-MKE-025, OCR text, FACT-MKE-081, OCR text). Order and titles chosen by the owner on 2026-12-28, in place of the order A then B kept on 2026-12-23.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the window at any scale, When it is shown, Then both columns are complete, without tab or scrolling.
  - Given any parameter, When its positions in both columns are compared, Then they differ only by the horizontal distance between the columns.
  - Given the window, When it is shown, Then the column of Tone B is on the left of that of Tone A.
- **Dependencies**: RQ-TON-001, RQ-DSN-006, RQ-DSN-008, ADR-DSN-001

### RQ-GUI-002: Sections of a Tone
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL show every Tone parameter once in each column, grouped in the sections DCO-1, DCO-2, DCO MOD, MIXER, VCF, VCA, LFO, ENV-1, ENV-2 and CHORUS.
- **Rationale**: Specification E1. Same order as on the PG-800, which the owners of a JX-10 know (FACT-PGM-004 and FACT-PGM-009, OCR text checked on the image of the panel).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the parameter descriptions, When the window is built, Then each column holds 44 parameter controls, each one in the section given by its description.
  - Given a section, When it is drawn, Then its title uses `section.title`, in the middle of a line in `section.line`, and it has no frame.
- **Dependencies**: RQ-PRM-001, RQ-PRM-002, RQ-GUI-001, RQ-DSN-003, ADR-DSN-001

### RQ-GUI-003: Control type from the parameter description
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the window is built, SuperJX SHALL give a slider to each parameter with a continuous range or with more than six steps, and a selector that shows all the steps to each other parameter, with the captions and step names of the parameter description.
- **Rationale**: Specification N3: the window must follow another description without a change in its code. All the steps are visible, as on the PG-800; the chromatic shift has 49 of them, too many for a selector (FACT-VEC-227).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given "LPF Cutoff", When the window is built, Then its control is a slider, and the main display shows `00` and `99` at its ends (RQ-PRM-006, RQ-GUI-009).
  - Given "DCO1 Waveform", When the window is built, Then its control shows Noise, Square, Pulse and Saw, and the current one uses the selected state.
  - Given a step renamed in the data file only, When SuperJX is rebuilt, Then the window shows the new name.
- **Dependencies**: RQ-PRM-001, RQ-PRM-004, RQ-DSN-005, RQ-DSN-012, ADR-PRM-001, ADR-DSN-001

### RQ-GUI-004: Drawing of the envelopes
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the attack, decay, sustain or release of an envelope changes, SuperJX SHALL redraw its shape in the section of this envelope, with the same scale for the four envelopes of the window.
- **Rationale**: Specification E1. The documents describe the four values (FACT-VEC-106) but not their durations nor the curves of the JX-10: the drawing is made of straight lines, shows proportions and gives no time unit.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a sustain at its maximum, When the envelope is drawn, Then the line does not go down between the attack and the release.
  - Given two envelopes with the same four values in Tones A and B, When they are drawn, Then both drawings are identical, in `envelope.line`.
  - Given an attack that increases, When the envelope is redrawn, Then its highest point moves to the right.
  - Given the column of a Tone, When it is drawn, Then its two envelopes are its only drawings, and the controls of the LFO stay at the height of those of the envelopes.
- **Dependencies**: RQ-PRM-002, RQ-DSN-003, RQ-DSN-007, ADR-DSN-001

### RQ-GUI-019: Drawing of the LFOs
- **Category**: Functional
- **Statement**: Withdrawn by the owner on 2026-12-25, one day after asking for it: the keys now show the waves (RQ-GUI-020). Its number is not used again.
- **Dependencies**: RQ-GUI-020

### RQ-GUI-020: Drawing of the waves on their keys
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw, on each key of the waveform of DCO-1, of DCO-2 and of the LFO, the shape of its wave above its name.
- **Rationale**: Asked by the owner on 2026-12-25, who chose this layout on mockups: a shape is found faster than a word, and the name stays for PULSE and SQUARE, which look alike. The keys of the LFO are drawn too, so that SQUARE has the same look everywhere; they replace the display of the LFO (RQ-GUI-019). The waves of the DCOs are Noise, Square, Pulse and Saw (FACT-VEC-251, FACT-VEC-256, in the order of RQ-PRM-002), those of the LFO Random, Square and Triangle (FACT-VEC-282). The shapes are the usual ones of these waves, drawn for SuperJX: no document gives their exact form.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the seven keys of the DCO-1 and of the LFO, When they are drawn, Then each has a shape above its name, and two keys have the same shape only when they have the same name.
  - Given the key SQUARE of DCO-1, of DCO-2 and of the LFO of the same Tone, in the same state, When they are drawn, Then the three drawings are identical.
  - Given a step whose name is not one of these six waves, When its key is drawn, Then it has its name alone, as the other keys.
  - Given a key of a parameter that is not a waveform, When it is drawn, Then it has no shape.
- **Dependencies**: RQ-GUI-003, RQ-DSN-003, RQ-DSN-005, RQ-DSN-009, ADR-DSN-001

### RQ-GUI-005: Link command
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user presses the key "A + B" titled LINK, placed between the columns, SuperJX SHALL turn the A+B link on or off and show its state with the light of this key.
- **Rationale**: Specification E4. A forgotten link would change the other Tone unnoticed.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the link off, When the key is pressed, Then its light uses `light.on`, and no value changes.
  - Given the key, When it is drawn, Then its caption uses `accent.transfer`, as those of the copy keys (owner, 2026-12-28).
  - Given the link on, When the Resonance of A is moved, Then the Resonance of B moves with it in the window.
- **Dependencies**: RQ-TON-003, RQ-DSN-005, ADR-DSN-001

### RQ-GUI-006: Copy commands
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user presses the button "B > A" or "B < A" and confirms the replacement of the other Tone, SuperJX SHALL copy the Tone in this direction.
- **Rationale**: Specification E3, and N1: no sound is lost without confirmation, and the replaced Tone cannot be recovered. Both keys read B then A, as the columns of the window (RQ-GUI-001), and the arrow gives the direction (owner, 2026-12-24).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the copy keys, When they are read, Then both show B on the left and A on the right, and the arrow of the copy of A to B points left.
  - Given "B > A" pressed, When the question is shown, Then it names the Tone that will be replaced.
  - Given the question shown, When the user refuses, Then no value changes and no message is sent.
  - Given the question shown, When the user accepts, Then the column B shows the values and the name of A.
- **Dependencies**: RQ-TON-002, RQ-DSN-005, ADR-DSN-001

### RQ-GUI-007: Patch area
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL show every Patch parameter below the columns, in the sections KEYS, LOWER [B], UPPER [A], PERFORMANCE and CHASE PLAY, from left to right, except the Tone numbers, with one control for the key mode and one for the bend range.
- **Rationale**: Specification P1. The key mode and the bend range are each spread over two parameters (FACT-VEC-246, FACT-VEC-218, FACT-VEC-219), a detail of the messages that the user must not see: with the Tone numbers beside the Tone names (RQ-SYC-003), the 33 parameters give 29 controls. Order and names of the sections chosen by the owner on 2026-12-28, with the captions SPLU and SPLL for the split points of the Upper and Lower parts.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the parameter descriptions, When the window is built, Then the area holds 29 controls that cover the Patch parameters other than the two Tone numbers.
  - Given the key mode control, When it is shown, Then it offers Dual, Split, Whole Upper, Whole Lower, X-Fade and T-Voice.
  - Given the split points, When they are shown, Then that of the Lower part has the caption SPLL and that of the Upper part, on its right, SPLU.
  - Given the area, When it is drawn, Then the key captions of PERFORMANCE use `accent.patch`, those of KEYS and CHASE PLAY `accent.function`, those of UPPER [A] `accent.toneA` and those of LOWER [B] `accent.toneB`.
- **Dependencies**: RQ-PRM-003, RQ-PAT-001, RQ-PAT-002, RQ-PAT-003, RQ-GUI-003, RQ-SYC-003, RQ-DSN-003, ADR-DSN-001

### RQ-GUI-008: Names on the fluorescent display
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL show the Patch name on the first line of a fluorescent display of two lines of 32 characters, and each Tone name on a fluorescent display of 14 characters in the header of its column, the last characters of these lines being those of the program numbers (RQ-SYC-001).
- **Rationale**: The JX-10 has one line of 32 characters (FACT-VEC-308), where the names and the edited parameter replace each other (FACT-VEC-139, FACT-VEC-107). A second line avoids it, and the Tone name stays next to what it names.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a Patch name of 18 characters and two Tone names of 10, When the window is shown, Then the three names are complete and visible together.
  - Given a Tone name received from the synthesizer, When it is stored, Then the display of its column shows it.
- **Dependencies**: RQ-TON-004, RQ-PAT-005, RQ-MID-007, RQ-DSN-007, ADR-DSN-001

### RQ-GUI-009: Last edited value on the display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a parameter changes, SuperJX SHALL show on the second line of the main display its target (A, B, A+B or P), its name and its new value, and keep them until the next change.
- **Rationale**: The JX-10 shows the name and the value of the parameter being edited, from the PG-800 too (FACT-VEC-095). Sliders have a short caption only: the display gives the full name and the exact value. Values use the scale of the JX-10 display (RQ-PRM-006).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the "DCO1 LFO mod depth" of Tone B moved to the displayed value 80, When the display is read, Then the second line holds `B DCO1 LFO MOD DEPTH` and `80`.
  - Given the same change received from the synthesizer, When the display is read, Then it shows the same text.
  - Given a whole Tone received or copied, When it is stored, Then the second line does not change.
  - Given any parameter with its longest value, When it is shown, Then the text holds in 32 characters.
- **Dependencies**: RQ-PRM-001, RQ-PRM-006, RQ-MID-007, RQ-GUI-008, RQ-DSN-007, ADR-DSN-001

### RQ-GUI-010: Character coverage of the display
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw on its fluorescent displays each character from `20H` to `7EH` except the lower case letters, all with different shapes except the full stop, which has that of the comma, and each lower case letter as its capital.
- **Rationale**: These characters are allowed in names (RQ-TON-004, RQ-PAT-005). The JX-10 writes letters in capitals only (FACT-VEC-119; owner, 2026-12-24); files written by software hold lower case letters (FACT-SXT-001, FACT-SXT-003), which are shown as capitals without changing the data. In Xplorer, the first display left 44 of them blank (FACT-XPR-247). The JX-10 probably draws a full stop as a comma (FACT-PHO-065), and keeps the point of a cell for the edit mark (RQ-DSN-007).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the 69 characters other than the lower case letters, When their shapes are compared, Then the space alone is empty, no two shapes are the same except those of `.` and `,`, and none lights the point.
  - Given a name received with lower case letters, When it is shown, Then it shows their capitals, and the data does not change.
- **Dependencies**: RQ-DSN-007, ADR-DSN-001

### RQ-GUI-011: Name entry on the display
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user double-clicks a name on a display, SuperJX SHALL let them type a new one at this place, apply it with the Enter key and give it up with the Escape key, a typed lower case letter being entered as its capital.
- **Rationale**: Specification E5. The allowed characters and lengths are those of RQ-TON-004 and RQ-PAT-005.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a Tone name being typed, When an eleventh character or a character outside `20H` to `7EH` is typed, Then it is not added.
  - Given a name being typed, When a lower case letter is typed, Then its capital is added (FACT-VEC-119).
  - Given a name being typed, When Escape is pressed, Then the earlier name is shown and nothing is sent.
  - Given a name being typed, When the whole Tone or Patch that has this name is replaced, by the JX-10 or in SuperJX, Then the entry is given up, the new name is shown and nothing typed is sent.
- **Dependencies**: RQ-TON-004, RQ-PAT-005, RQ-GUI-008, RQ-DSN-005, ADR-DSN-001

### RQ-GUI-012: Connection state
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the window is open, SuperJX SHALL show, printed on the panel beside a light, for the MIDI input, for the MIDI output and, in the standalone application, for the controller input, whether a port is open, not chosen or failed, with the name of the port cut to the room it has, and the control channel.
- **Rationale**: Specification M2 and N2. The owner chose this layout on mockups on 2026-12-26: a third line does not fit on a fluorescent display, which the ports do not need. SuperJX knows the state of its ports, not whether a JX-10 is at the other end: no document gives a message that it would answer, so the window does not say "synthesizer connected". The width of a letter varies, so that a name is measured, not counted; the menu of RQ-GUI-014 gives it whole. A letter that the typeface does not have, such as a Japanese one, is an empty box: accepted, since the system gives the name.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an open port, When the window is read, Then its line holds its name, and its light uses `light.open`.
  - Given a port name wider than its room, When it is shown, Then it ends with "…", and neither the control channel, the word FAILED nor the transport keys are covered, at every scale.
  - Given a port that disappears, When the failure is reported, Then its line holds the beginning of its name, then "FAILED" whole, and its light uses `light.failure`.
  - Given no output, When a slider is moved, Then it works as usual, the line reads "No output" and its light uses `light.off`.
  - Given SuperJX in a host, When its window is shown, Then the controller input has no line.
- **Dependencies**: RQ-MID-001, RQ-MID-002, RQ-MID-009, RQ-MID-010, RQ-STA-001, RQ-STA-018, RQ-DSN-005, RQ-DSN-009, RQ-DSN-011, ADR-DSN-001

### RQ-GUI-013: Unavailable functions greyed
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE a function is reported as unavailable with the chosen transport, SuperJX SHALL draw its controls in the unavailable state, ignore the pointer and the keyboard on them, and write the reason next to them, except next to the copy keys.
- **Rationale**: Specification M6. Grey alone does not say what to do to use the function again. Exception decided by the owner on 2026-12-24: between the columns, the message was too close to the control, so the copy keys and their title are only greyed; the titles of the Patch area and of the Tone names keep their reason.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given NRPN chosen, When the Patch area is shown, Then its captions use `text.disabled` and `text.disabledKey`, its lights `light.off`, its controls do not move, and the text "NOT AVAILABLE WITH NRPN" is shown.
  - Given NRPN chosen, When a Tone name is double-clicked, Then no entry opens.
  - Given NRPN chosen, When the strip of commands is shown, Then the copy keys and the title COPY are greyed and no reason is written there.
  - Given SysEx chosen again, When the window is shown, Then all the controls are available with their earlier values.
- **Dependencies**: RQ-MID-004, RQ-DSN-005, RQ-DSN-011, ADR-DSN-001

### RQ-GUI-014: Choice of MIDI settings
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user clicks the lines of the connection state, SuperJX SHALL open a menu to choose the MIDI input, the MIDI output, the control channel, the delay between messages among those of RQ-STA-016, the confirmation of RQ-SYC-006 and, in the standalone application, the controller input, and to open the About window (RQ-GUI-022).
- **Rationale**: Specification M1 and M2 make them configurable; the place that shows them is the natural one to change them. The delay was asked by the owner on 2026-12-29: the plugin has no menu bar, hence no other place to choose it. The labels are those of the menu bar, without capitals, at the request of the owner on 2026-12-29.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the menu open, When another output is chosen, Then RQ-MID-001 is applied and the connection state shows the new port.
  - Given the plugin, When its menu is opened, Then it offers the same delays as RQ-STA-016, with the one in use ticked.
  - Given the menu open, When a delay of 10 ms is chosen, Then the session uses it, and the menu ticks it alone when it is opened again.
  - Given the standalone application, When the menu is opened, Then its settings are named "Input", "Output", "Controller input", "Control channel" and "Delay between messages", as in the menu bar and in the window of RQ-STA-013.
- **Dependencies**: RQ-MID-001, RQ-MID-002, RQ-MID-005, RQ-STA-016, RQ-GUI-012, RQ-DSN-003, ADR-DSN-001

### RQ-GUI-015: Language of the interface
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL show all its texts in English, whatever the language of the system, and write those of its menus as in a sentence, not in capitals.
- **Rationale**: Specification N5. The menus had both forms; the owner asked for a single one, without capitals, on 2026-12-29. The words "Tone" and "Patch" keep their capital letter, as in the rest of the texts.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a French system, When the window, its menus and its questions are shown, Then all their texts are in English, except the port names given by the system.
  - Given the lists of the numbers and the questions of a copy or of a loss, When they are opened, Then their titles are "Patch", "Tone A", "Replace Tone B with Tone A?", "Lose the edits of the sound?" and "Lose the edits of Tone B?", with the letter of the Tone concerned.
- **Dependencies**: None

### RQ-GUI-017: Value change with the alpha dial
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user turns the alpha dial, SuperJX SHALL change the last parameter that the user changed in the window, step by step from its current value and within its limits.
- **Rationale**: The JX-10 has this dial (FACT-PHO-023), which edits the value of the parameter called before (FACT-VEC-107). It gives an exact step, hard to reach with a slider of 104 units. Kept by the owner on the mockup (2026-12-23), for the last parameter touched: a value received from the synthesizer or from the host must not change what the dial edits.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given "DCO1 LFO mod depth" of Tone B just moved to the displayed value 80, When the dial is turned one step to the right, Then the display, the slider and the message sent hold the next value.
  - Given another parameter then received from the synthesizer, When the dial is turned, Then "DCO1 LFO mod depth" of Tone B changes, and the main display shows it again (RQ-GUI-009).
  - Given Tone A then copied to Tone B, When the dial is turned one step, Then the step starts from the copied value.
  - Given a parameter at its maximum, When the dial is turned to the right, Then no value changes and no message is sent.
  - Given a window just opened, When the dial is turned before any change of a parameter, Then no value changes.
  - Given this parameter unavailable, When the dial is turned, Then no value changes.
- **Dependencies**: RQ-GUI-009, RQ-GUI-013, RQ-PRM-006, RQ-DSN-005, RQ-DSN-013, ADR-DSN-001

### RQ-GUI-018: Choice of the transport
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user presses the key SYSEX or NRPN beside the connection state, SuperJX SHALL choose this transport and light this key alone.
- **Rationale**: Specification M2. The transport has only two values and changes what is available (RQ-GUI-013): two keys show it at all times.
- **Priority**: Must
- **Acceptance Criteria**: Given SysEx chosen, When the key NRPN is pressed, Then its light uses `light.on`, that of SYSEX `light.off`, and RQ-MID-004 is applied.
- **Dependencies**: RQ-MID-004, RQ-GUI-012, RQ-GUI-013, RQ-DSN-005, ADR-DSN-001

### RQ-GUI-021: Warning of a blocked sending
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a change or a whole sound is not sent to an open output because NRPN is chosen, SuperJX SHALL show "NOT SENT: NEEDS SYSEX" on the second line of the main display, for at least 2 seconds, until SysEx is chosen or a change is sent.
- **Rationale**: Asked by the owner on 2026-12-26. The greyed controls of RQ-GUI-013 warn the user who touches them, not the one whose change comes from elsewhere: project reloaded, automation of the host, controller. The main display is always visible, and a window that must be closed can freeze a host (DEC-GUI-005). The menu of the connection state keeps the reason for a sound that was not sent (RQ-DAW-017). The text has 21 characters, for a line of 32 (RQ-GUI-008).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a project with NRPN and an output that opens, When it is loaded, Then the display shows the warning and the menu of the connection state gives the reason.
  - Given NRPN chosen, When the host or the controller changes a Patch parameter, Then its control shows the new value and the display shows the warning.
  - Given NRPN chosen, When an APR message of Tone A arrives on the controller input, Then its values are shown, nothing leaves and the display shows the warning.
  - Given a Patch and a Tone parameter automated together 50 times per second, When the display is read, Then the warning stays without flashing.
  - Given the warning shown, When SYSEX is pressed, or a Tone parameter is changed and sent after 2 seconds, Then the second line follows RQ-GUI-009 again.
  - Given a change received from the synthesizer, When it is applied, Then a warning is neither shown nor removed.
  - Given no open output, When a Patch parameter changes, Then no warning is shown.
  - Given a window opened after a project whose sound was not sent for this reason, When it is shown, Then the warning is on the display.
- **Dependencies**: RQ-MID-004, RQ-DAW-008, RQ-DAW-017, RQ-GUI-008, RQ-GUI-009, RQ-GUI-013, RQ-GUI-015, RQ-GUI-018, RQ-DSN-003, ADR-DSN-001

### RQ-GUI-022: About window
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user chooses "About SuperJX...", SuperJX SHALL open one window with the wordmark and the line below it, as drawn at the top left of the editor window, the line "for Vecoven 3.x firmware", its full version, its copyright, the address of the project, the notice of the licence AGPL v3 with its address, and a key "Dependencies...".
- **Rationale**: Asked by the owner on 2026-12-28, after the About window of Xplorer (FACT-XPR-225, FACT-XPR-227). Also offered in the plugin by choice of the owner: a user of the plugin must be able to give the version too. A host has no menu of SuperJX, hence the menu of the connection state. The owner chose the wordmark in place of an icon on 2026-12-28, and on 2026-12-29 the line about the firmware, smaller, in this window only.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the About window, When its wordmark is compared with that of the editor window, Then the letters and the line below are the same.
  - Given both windows, When they are read, Then "for Vecoven 3.x firmware" is below these lines in the About window, in `type.wordmarkNote`, and is not in the editor window.
  - Given the standalone application, When Help > "About SuperJX..." is chosen, Then the window is shown.
  - Given SuperJX in a host, When "About SuperJX..." is chosen at the end of the menu of the connection state, Then the same window is shown and the host goes on working.
  - Given a build of `dev`, When the window is read, Then the version is the full form of RQ-BLD-009.
  - Given an address, When it is clicked, Then the browser of the system opens it.
  - Given the window open, When Escape is pressed, its background is clicked or its close button is used, Then it closes.
  - Given the window open, When the entry is chosen again, Then the same window comes to the front.
  - Given the window open, When the window of SuperJX is closed, Then it closes too.
  - Given any text of the window, When it is drawn, Then it is neither cut nor squeezed.
- **Dependencies**: RQ-BLD-009, RQ-BLD-010, RQ-STA-016, RQ-GUI-014, RQ-GUI-015, RQ-DSN-003, RQ-DSN-005, RQ-DSN-009, RQ-DSN-013, ADR-DSN-001

### RQ-GUI-023: List of the third-party components
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user presses "Dependencies..." in the About window, SuperJX SHALL open a window that lists each component of the inventory of RQ-BLD-011 by alphabetical order, with its version, its licence and its website.
- **Rationale**: Several licences ask for their notice to be given with the program. Same window as Xplorer (FACT-XPR-299, FACT-XPR-301).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the inventory of the build, When the window is opened, Then JUCE, Arimo and LED-Segment-ASCII are listed with their versions and licences, and SuperJX itself is not.
  - Given a component without a website, When it is listed, Then its cell shows a dash.
  - Given more components than the window can show, When it is opened, Then the list scrolls.
  - Given an inventory that cannot be read, When the window is opened, Then it says so instead of showing an empty list.
- **Dependencies**: RQ-BLD-006, RQ-BLD-011, RQ-GUI-022, RQ-DSN-003, RQ-DSN-005, ADR-DSN-001

### RQ-GUI-024: Help texts on the captions
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the pointer has rested for 1 second on the caption of a control, on a key that holds its own caption, on the title or caption of a command, or on a name, a number or the lines of the ports, SuperJX SHALL show a short text that tells what the setting does or what a click does.
- **Rationale**: Asked by the owner on 2026-12-29: many captions are short, such as BAL or DYN. The sliders and the keys below a caption show nothing, so that no text hides a value being changed. The texts of the parameters are those of RQ-PRM-007.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given the pointer at rest on the caption CUT, When less than 1 second has passed, Then nothing is shown; and after 1 second, Then the text of the cutoff is shown.
  - Given a text shown, When the pointer leaves the caption or a button is pressed, Then the text goes.
  - Given the pointer on a slider or on a key below a caption, When 2 seconds pass, Then nothing is shown.
  - Given the keys HOLD, PORTA, BEND and PLAY, which have no caption above, When the pointer rests on them, Then their text is shown.
  - Given the names and the numbers of the Patch and of both Tones, When the pointer rests on them, Then the text gives the double click or the click that acts on them.
  - Given a control that is greyed, When the pointer rests on its caption, Then its text is shown too.
  - Given any text, at 75 %, 100 % and 200 %, When it is shown, Then it is whole, inside the window, with the colours and the size of the design system.
  - Given SuperJX in a host, When a text is shown, Then it belongs to the window of SuperJX.
- **Dependencies**: RQ-PRM-007, RQ-GUI-003, RQ-GUI-011, RQ-GUI-014, RQ-GUI-015, RQ-SYC-002, RQ-SYC-003, RQ-SYC-008, RQ-DSN-003, RQ-DSN-005, RQ-DSN-009, ADR-DSN-001

---

## Non-Functional Requirements

### RQ-GUI-016: Update time of the window
- **Category**: Non-Functional
- **NFR Type**: Performance
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL show a parameter change, made in the window or received, within 100 ms on its control, its envelope and the display.
- **Metric**: At most 100 ms at P95 between the notification of the change and the end of the drawing, during 50 changes per second
- **Measurement Method**: Measure in the standalone application with a simulated input that sends one change every 20 ms, the delay of RQ-MID-005, for 60 seconds
- **Priority**: Should
- **Acceptance Criteria**: Given 50 changes per second for 60 seconds, When the times are read, Then 95 % are at most 100 ms and the last value shown is the last value received.
- **Dependencies**: RQ-MID-005, RQ-MID-007, RQ-GUI-009, ADR-DSN-001
