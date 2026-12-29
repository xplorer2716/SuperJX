# FTR-SYC-001: Program number synchronisation

## Overview
The number of the Patch and those of both Tones are the same in the window and on the JX-10: a choice made on one side is followed by the
other. No edit is lost without a question. Asked by the owner on 2026-12-28.

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: JX-10 owners; FTR-GUI-001, FTR-STA-001, FTR-DAW-001

---

## Functional Requirements

### RQ-SYC-001: Display of the program numbers
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE the window is open, SuperJX SHALL show at the right of the name of the Patch its bank and number, from `A1` to `H8`, and at the right of the name of each Tone its number, from `1` to `100`, or `--` for a number that is not known.
- **Rationale**: The JX-10 always shows these three numbers (FACT-VEC-027); a message counts them from 0, 0 being A1 (FACT-HWT-203) and the Tone 1 (FACT-MKE-079). Place chosen by the owner on 2026-12-28, as is `--` at the start: SuperJX cannot ask for the number without loading the Patch again (FACT-HWT-200). A number is that of the place loaded last, also after an edit. The sound of a project comes from no place of the memory, so it has no number. A number out of these ranges, such as that of a cartridge, is not known: no message about a cartridge was recorded.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a window just opened without a message received, When its displays are read, Then the three numbers are `--`.
  - Given the PGR messages of the Patch 2, of Tone A 10 and of Tone B 9, When they are received, Then the displays hold `A3`, `11` and `10`.
  - Given the Patch 63 and the Tone 99, When they are shown, Then the displays hold `H8` and `100`.
  - Given a Patch name of 18 characters and Tone names of 10, When the window is shown, Then the names and the numbers are complete.
  - Given known numbers, When a project is loaded, Then the three numbers are `--`.
  - Given a name being typed, When its display is read, Then the number stays at its place.
- **Dependencies**: RQ-SYX-005, RQ-MID-013, RQ-GUI-008, RQ-GUI-011, RQ-DSN-007, ADR-DSN-001

### RQ-SYC-002: Patch selection from the window
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user clicks the number of the Patch and chooses one from A1 to H8, SuperJX SHALL send its program change on the control channel, drop the changes that wait, show this number, and report the values of the Patch and of both Tones as unconfirmed until their APR messages arrive.
- **Rationale**: A program change loads the Patch, in edit mode too, and the JX-10 then sends the whole sound within 160 ms (FACT-HWT-200). A PGR message has no such effect (FACT-HWT-135, FACT-HWT-202). What waits belongs to the earlier Patch, as in RQ-STA-006. The program change of the present Patch loads it again, which is a way to come back to the stored sound. It is not a SysEx message, so NRPN allows it. The 64 numbers of the cartridge are not offered: the one tried had no answer. A JX-10 whose function 15 is on OFF ignores the message (FACT-VEC-147): the values then stay unconfirmed.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given control channel 5, When the Patch A3 is chosen, Then `C4 02` leaves, the display holds `A3`, both Tone numbers are `--` and the three parts are unconfirmed.
  - Given this choice, When the answer of the JX-10 arrives, Then the window has its values, names and numbers, they are confirmed, and nothing is sent back.
  - Given a parameter change and a whole Tone that wait, When a Patch is chosen, Then the program change leaves and they never do.
  - Given the present Patch, When it is chosen again, Then its program change leaves.
  - Given NRPN chosen, When a Patch is chosen, Then its program change leaves.
  - Given no open output, When the list is opened, Then no number can be chosen and a line gives the reason.
- **Dependencies**: RQ-SYC-001, RQ-SYC-005, RQ-STA-006, RQ-STA-012, RQ-MID-001, RQ-MID-007, RQ-MID-008, RQ-GUI-015, RQ-DSN-005, RQ-DSN-012, ADR-SYC-001, ADR-DSN-001

### RQ-SYC-003: Tone selection from the window
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user clicks the number of a Tone and chooses another one from 1 to 100, SuperJX SHALL send it as the Tone number of the Patch, drop the changes of this Tone that wait, show this number, and report the values of this Tone as unconfirmed until its APR message arrives.
- **Rationale**: The IPR message of the parameter `1DH` or `26H` of the Patch loads the Tone, and the JX-10 then sends its values within 65 ms (FACT-HWT-201, FACT-VEC-226, FACT-VEC-234). It changes the Patch, which holds the number. It needs SysEx (RQ-MID-004). By decision of the owner on 2026-12-28, the sliders of these two parameters leave the Patch area: moving one loaded each Tone on its way and lost its edits without a question.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given control channel 1, When the Tone 18 is chosen for Tone A, Then `F0 41 36 00 24 30 01 1D 11 F7` alone leaves, the display of Tone A holds `18`, and Tone A alone is unconfirmed.
  - Given changes that wait for Tone A, for Tone B and for the Patch, When a Tone is chosen for A, Then those of A never leave, and the others do.
  - Given the link of both Tones on, When a Tone is chosen for A, Then the number of Tone B does not change.
  - Given NRPN chosen, When the number of a Tone is clicked, Then no list opens.
  - Given no open output, When the list is opened, Then no number can be chosen and a line gives the reason.
  - Given the Patch area, When its controls are listed, Then none is for a Tone number.
- **Dependencies**: RQ-SYC-001, RQ-SYC-005, RQ-MID-004, RQ-MID-006, RQ-MID-007, RQ-GUI-007, RQ-GUI-013, RQ-GUI-015, RQ-DSN-005, RQ-DSN-012, ADR-SYC-001, ADR-DSN-001

### RQ-SYC-004: Following of a selection made elsewhere
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN a Patch or a Tone is chosen on the panel of the JX-10, or a Patch from A1 to H8 by the controller input, SuperJX SHALL show the new number.
- **Rationale**: On the panel, the JX-10 sends the PGR message before the values (FACT-HWT-005). The number of the controller is the one that is sent (RQ-STA-006). A Patch loads other Tones, whose numbers are not known until their own messages.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given known numbers, When the PGR message of a Patch arrives alone, Then the number of the Patch is shown and those of the Tones are `--`.
  - Given the program change 12 on the controller input, When it is sent, Then the display holds `B5`.
  - Given the program change 64 on the controller input, When it is sent, Then the number of the Patch is `--`.
- **Dependencies**: RQ-SYC-001, RQ-MID-013, RQ-STA-006

### RQ-SYC-005: Confirmation before a loss of edits
- **Category**: Functional
- **EARS Type**: Complex
- **Statement**: WHILE the confirmation is on, WHEN the user chooses in the window a Patch after an edit of the Patch or of a Tone, or a Tone after an edit of this Tone, SuperJX SHALL ask before sending anything.
- **Rationale**: Asked by the owner on 2026-12-28. The JX-10 forgets the edits that were not written into its memory (FACT-VEC-114). An edit is any change since the loading, made in the window, by the host, by the controller, or on the panel of the JX-10. The sound of a project counts as an edit, since the memory of the JX-10 may not hold it. A sound written into the memory still counts as edited, because no document says what the JX-10 sends then: a question too many is better than a loss. Edits made before SuperJX was started are unknown to it. A choice made on the JX-10 or by the controller asks nothing. A Tone chosen on the panel edits the Patch, which holds its number, as in the window. The answer to a program change comes 80 to 280 ms after it (FACT-HWT-200): an edit sent meanwhile reaches the JX-10 after the loading.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a sound just received whole, When a Patch is chosen, Then it is sent without a question.
  - Given a parameter of Tone B changed in the window, by the host, by the controller or by an IPR message received, When a Patch or a Tone for B is chosen, Then the question is shown and nothing is sent; and when a Tone for A is chosen, Then no question is shown.
  - Given the question shown, When the user refuses, Then nothing is sent, and the numbers and the values do not change.
  - Given the question shown, When the user accepts, Then the choice is applied.
  - Given an edited sound, When another Patch is received whole, Then the next choice asks nothing.
  - Given a project loaded, When a Patch is chosen, Then the question is shown.
  - Given a Patch just chosen, When a parameter is edited before the answer of the JX-10 arrives, Then the next choice shows the question.
  - Given a known sound, When a Tone alone is chosen on the panel, Then the next choice of a Patch shows the question.
  - Given a change made by the host and not read yet, When a Patch is chosen, Then the question is shown; and once accepted, this change is not sent.
- **Dependencies**: RQ-SYC-002, RQ-SYC-003, RQ-SYC-006, RQ-GUI-015, RQ-DSN-003, ADR-SYC-001, ADR-DSN-001

### RQ-SYC-006: Choice of the confirmation
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user chooses "Confirm the loss of edits" in a list of numbers, in the menu of the connection state or in the menu Options of the standalone application, SuperJX SHALL turn the confirmation on or off and keep this choice with the MIDI settings.
- **Rationale**: Asked by the owner on 2026-12-28; it is on at first. The plugin has no menu bar (RQ-STA-018), so that the entry is in the lists of numbers too, and, asked by the owner on 2026-12-30, in the menu of the connection state, where the other settings are. The MIDI settings are kept in the settings file of the application (RQ-STA-003) or in the project (RQ-DAW-007). A file or a project of an earlier version does not hold this choice.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a first start, When a list of numbers or the menu of the connection state is opened, Then this entry is ticked.
  - Given the plugin, When the entry of the menu of the connection state is chosen, Then the confirmation is off, and the entry is ticked neither there nor in the lists of numbers.
  - Given the confirmation turned off, When a number is chosen after an edit, Then it is sent without a question.
  - Given the confirmation turned off, When the application is closed then started, or the project saved then loaded, Then it is off.
  - Given a file or a project without this choice, When it is read, Then it is accepted and the confirmation is on.
  - Given a file where this choice is not true or false, When it is read, Then it is refused as a whole, as in RQ-STA-004.
- **Dependencies**: RQ-SYC-005, RQ-STA-003, RQ-STA-004, RQ-STA-016, RQ-STA-018, RQ-DAW-007, RQ-DAW-012, ADR-SYC-001

### RQ-SYC-007: Second request after a cut answer
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF the PGR message of a Patch chosen in the window has come back but the answer is not whole 500 ms after the sending, THEN SuperJX SHALL send the program change of this Patch a second time, once only, unless the sound was edited or sent whole, or another choice was made meanwhile.
- **Rationale**: Asked by the owner on 2026-12-28. Answers were cut between the JX-10 and SuperJX, and the same choice again gave the whole answer (FACT-HWT-204). A whole answer takes 160 ms, and up to 360 ms after choices in quick succession (FACT-HWT-200). The second request loads the sound again, which can be heard: it is therefore made once, and never for a choice made on the panel or by the controller. Without any PGR message of this Patch, the JX-10 may be connected in one direction only, or its menus 21 and 22 off: a second request would be useless. If received messages are not applied yet at the limit, it is put off by 500 ms, since they may complete the answer.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given a Patch chosen in the window, When its PGR message arrives but not the APR message of Tone B, Then the program change is sent again 500 ms after the first sending, and never a third time.
  - Given a Patch chosen in the window, When the answer is whole, or when nothing arrives, Then nothing is sent again.
  - Given a cut answer, When a parameter is edited, a Tone chosen, the whole sound sent, or another Patch chosen in the window, on the panel or by the controller within the 500 ms, before or after the beginning of the answer, Then the first Patch is not sent again.
  - Given a Patch chosen on the panel or by the controller, When the answer is cut, Then nothing is sent again.
- **Dependencies**: RQ-SYC-002, RQ-SYC-005, RQ-MID-013, ADR-SYC-001

### RQ-SYC-008: Patch change by step
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user presses the key "UP" or "DOWN" of the group PATCH, SuperJX SHALL choose the next or the previous Patch between A1 and H8, or A1 if the number is not known, in the same way as a choice in the list of RQ-SYC-002.
- **Rationale**: Asked by the owner on 2026-12-29. The program change counts the 64 Patches of the internal memory from 0, A1, to 63, H8 (FACT-VEC-193, FACT-HWT-203). The group is at the top of the strip of commands, above COPY, and its keys have the arrow and the colour of the copy keys. They are side by side, DOWN on the left and UP on the right, with their captions above as those of the sliders: the owner chose this order on 2026-12-29, after a first version one above the other. The main display already shows the number, so the group does not. A1 for an unknown number is the choice of the owner: the keys work from the start, but the first press replaces the sound of the JX-10. An edited sound is confirmed first (RQ-SYC-005).
- **Priority**: Should
- **Acceptance Criteria**:
  - Given control channel 1 and the Patch A8, When "UP" is pressed, Then `C0 08` leaves and the display holds `B1`; and when "DOWN" is then pressed, Then `C0 07` leaves and the display holds `A8`.
  - Given the Patch H8, When the keys are read, Then "UP" is greyed and sends nothing; and the same for "DOWN" with the Patch A1.
  - Given an unknown number, When "UP" or "DOWN" is pressed, Then `C0 00` leaves and the display holds `A1`.
  - Given the Patch A1, When "UP" is pressed three times before any answer of the JX-10, Then the display holds `A4`.
  - Given an edited sound and the confirmation on, When a key is pressed, Then the question of RQ-SYC-005 is shown and nothing is sent; when the user accepts, Then the Patch is chosen; and when the user refuses, Then nothing changes.
  - Given no open output, When the keys are read, Then both are greyed; and given NRPN chosen with an open output, Then they can be pressed.
  - Given a Patch chosen in the list, on the JX-10 or by the controller, When a key is pressed, Then the step starts from this Patch.
  - Given the window, When it is drawn, Then the titles PATCH, COPY and LINK are on the lines of the titles of the first three rows of the Tones, and the captions DOWN, on the left, and UP, on the right, are above two keys of the height and colour of the copy keys, whose arrows point left and right.
- **Dependencies**: RQ-SYC-001, RQ-SYC-002, RQ-SYC-004, RQ-SYC-005, RQ-SYC-006, RQ-GUI-006, RQ-DSN-005, RQ-DSN-012, ADR-SYC-001, ADR-DSN-001

### RQ-SYC-009: First Patch once both ports are open
- **Category**: Functional
- **EARS Type**: Complex
- **Statement**: WHILE the number of the Patch is not known and the sound is not edited, WHEN a choice of ports by the user makes both the input and the output of the synthesizer open, SuperJX SHALL choose the Patch A1, as in RQ-SYC-002.
- **Rationale**: Asked by the owner on 2026-12-29, so that the window shows a real sound at once: the JX-10 answers with the whole Patch (FACT-HWT-200). It is an exception to RQ-DAW-010, limited by the owner to a choice made in the menus or in the window of the settings: ports restored at a start, given by a project or found again after a failure send nothing. The JX-10 loses an edit of its panel made before, which SuperJX cannot know. The sound of a project counts as an edit (RQ-SYC-005), so it is never replaced. The program change leaves on the control channel in use, which the user may set only afterwards: the window of the settings applies the channel first, the menus do not, and a JX-10 on another channel ignores it or changes the Tone of a part.
- **Priority**: Should
- **Acceptance Criteria**:
  - Given no port, When an input then an output are chosen, or an output then an input, Then `C0 00` leaves once, after the second one, and the display holds `A1`.
  - Given no port, When both ports and the channel 5 are accepted in the window of the settings, Then `C4 00` alone leaves.
  - Given one port open, When the other one cannot be opened, Then nothing leaves; and when another one that opens is then chosen, Then `A1` is chosen.
  - Given both ports open, When another output is chosen, Then nothing leaves.
  - Given a known number, an edited sound or a loaded project, When both ports become open, Then nothing leaves.
  - Given saved ports, When the application starts or a project is loaded, Then no program change leaves.
- **Dependencies**: RQ-SYC-001, RQ-SYC-002, RQ-SYC-005, RQ-GUI-014, RQ-STA-003, RQ-STA-013, RQ-STA-016, RQ-MID-001, RQ-DAW-010, ADR-SYC-001
