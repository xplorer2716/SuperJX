# PLAN-DSN-001: Design system tokens with drawn components

## Overview
Chain from the token file to the C++ constants, its checks, then the components of the catalogue of FTR-DSN-001 drawn
with these constants. The result is seen on a sheet of components, exported as images. The editor window (FTR-GUI-001)
is not part of it: no component is connected to the editing session yet, and the plugin keeps its plain JUCE window.

Order: TASK-DSN-008 (values of the display) and TASK-DSN-009 (appearance of the JX-10), then TASK-DSN-001, since it fixes the names used by all the others; then
TASK-DSN-002, TASK-DSN-003 and TASK-DSN-005 in parallel; then TASK-DSN-010, which corrects TASK-DSN-005; then TASK-DSN-004 and TASK-DSN-006; TASK-DSN-007 last. TASK-DSN-011 and TASK-DSN-012 change
the look only: they come after the functional work (owner, 2026-12-23). The user
interface code goes into `src/plugin/ui`, the only layer that may use the JUCE user interface modules (RQ-BLD-004).

## References
- **Requirements**: RQ-DSN-001 to RQ-DSN-015, RQ-GUI-004, RQ-GUI-010, RQ-GUI-017, RQ-GUI-020, RQ-BLD-003, RQ-BLD-004, RQ-BLD-006
- **ADRs**: ADR-DSN-001, ADR-BLD-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-DSN-001: Generate the token header
- **Tier**: L
- **Status**: Done
- **Description**: File `data/design-tokens.json` with all the values of section 2 and the component tokens of section 4, CMake script that resolves the references, and library `design` that gives them to the code as constants without JUCE.
- **Requirement refs**: RQ-DSN-001, RQ-DSN-002, RQ-DSN-003, RQ-DSN-004, RQ-BLD-004
- **ADR refs**: ADR-DSN-001 (DEC-DSN-001 to DEC-DSN-004), ADR-BLD-001 (DEC-BLD-003)
- **Acceptance Criteria**:
  - Given the token file, When SuperJX is built, Then each semantic and component token has a constant with the value of its global token, and no global token has one.
  - Given a file with an unknown reference, a skipped tier, a raw value above the global tier or a malformed colour, When the script runs, Then it fails for each of the four and names the token.
  - Given a token changed in the file only, When SuperJX is built again, Then the constant has the new value.
  - Given each token table of FTR-DSN-001, When it is compared with the generated constants, Then names and values are the same.
  - Given a colour changed in the token file, When `docs/mockup/build_window_mockup.py` runs, Then the mockup has the new colour, and the script holds no colour value.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**: 130 tests of the `core` preset passed, 0 skipped, in the project and in a clean copy: 2 scenarios compare the 123 constants with the tables of FTR-DSN-001, 20 cases run the script on valid and wrong files, each refusal naming its token or tier. Colour changed in the file only: constant rebuilt, comparison test failing on `accent.toneA`, then passing once restored; mockup redrawn with it. Code using a global token: refused by the compiler. Mockup from the file: same drawing. Review by another agent: 5 remarks, all corrected. Not verified on macOS (ADR-BLD-001).
- **Assumptions**: Header included as `design/Tokens.hpp`, like the other layers. A second header, `design/TokenTable.hpp`, gives the names to the tests. Numbers are plain decimals, without exponent. The blur of the glow in the mockup is an approximation, not a token.

### TASK-DSN-002: Check the token values
- **Tier**: M
- **Status**: Done
- **Description**: Tests of the contrast ratios, of the sums of the grid and of the smallest pointer targets, and search for raw visual values in the sources of the user interface.
- **Requirement refs**: RQ-DSN-010, RQ-DSN-011, RQ-DSN-012, RQ-BLD-003
- **ADR refs**: ADR-DSN-001 (DEC-DSN-006)
- **Acceptance Criteria**:
  - Given each pair of section 6, When its ratio is computed, Then it reaches the minimum of its row; and a pair at 4:1 for a minimum of 4.5 is reported with its name and ratio.
  - Given the layout tokens, When the width and height sums of section 2.3 are computed, Then they equal `canvas.width` and `canvas.height`.
  - Given a source text with `juce::Colour (0xff15181b)` or `withHeight (11.0f)`, When it is searched, Then each is reported with its file and line; and the sources of `src/plugin` give no report.
- **Dependencies**: TASK-DSN-001
- **Assignee**: AI
- **Verification**: 140 tests of the `core` preset passed, 0 skipped, in a clean copy too. The 17 pairs of section 6 reach their minimum and equal their "Computed" value, also when computed again by a second agent in Python; a pair at 4:1 is reported with its name and ratio. Sums: 1440 and 848; displays 552, 176 and 216 wide. Both examples of raw values are reported with file and line; `src/plugin` gives no report, but holds no drawing code yet. Faults put in the tokens, the table and `Processor.cpp` are detected. Review by another agent: 2 defects in the search and 3 lesser remarks, all corrected, each with a test.
- **Assumptions**: Pointer targets: the controls of section 2.3 and the small displays that can be clicked, whole; not the space of a light, an envelope or one line of the connection state (23 units). A new row in section 6 asks for a new number of pairs in the test. The search follows the list of section 8: it does not see a font size given to `setFont` or `FontOptions`, `drawLine`, `expanded`, nor a number stored in a variable first.

### TASK-DSN-003: Embed the typeface
- **Tier**: M
- **Status**: Done
- **Description**: Arimo from the Google Fonts repository, at the revision of DEC-DSN-009, included in the plugin with its licence, and given explicitly to the text styles of section 2.2, with their weight.
- **Requirement refs**: RQ-DSN-009, RQ-BLD-006
- **ADR refs**: ADR-DSN-001 (DEC-DSN-009)
- **Acceptance Criteria**:
  - Given each text style of section 2.2, When its font is read, Then it has the typeface included in the program, with the size and weight of its tokens; and the same text is wider in the strong weight than in the regular one.
  - Given each caption and step name of the parameter descriptions, When its width is measured with the caption style, Then it fits in the cell of its control at a size from `type.captionMinimum` to `type.caption`.
  - Given the list of dependencies, When it is read, Then the typeface is in it with its revision and its licence OFL-1.1, and the licence text is in the repository.
- **Dependencies**: TASK-DSN-001
- **Assignee**: AI
- **Verification**: 160 tests of the `plugin` preset passed, and 142 of the `core` preset in a clean copy, 0 skipped. Each style: typeface, em size, weight, no fallback; strong wider than regular. All the captions and step names fit: above a control at 8, on a key from 6.5 to 8. Widths computed again by a second agent with another tool: equal. Both files identical to those of the revision (typeface SHA-256 `e43898b1...e0ca`). A wrong revision, licence or a missing row is detected. Review by another agent: no defect in the code; one missing test and one sentence of `DEPENDENCIES.md` corrected. Not verified on macOS nor in a Debug build.
- **Assumptions**: Sizes are em sizes, as in the mockup. Width of a cell read from the mockup: a key loses the light, `space.tight` and a gap of 2 units that has no token yet. The letter spacing of 0.2 of the mockup is not applied: `TRIANGLE` (40.89 for 41) and `RANGE` (28.89 for 29) would no longer fit at 8. The licence text is built in with the typeface, but not yet shown to the user. The revision is checked as a text, not against the content of the file.

### TASK-DSN-004: Draw the standard controls
- **Tier**: L
- **Status**: Done
- **Description**: Single `LookAndFeel` for the slider, the step selector with its variants, the command key and the alpha dial, in all the states of section 3, with the materials of section 2.8 and the accent colour of their area.
- **Requirement refs**: RQ-DSN-003, RQ-DSN-005, RQ-DSN-006, RQ-DSN-010, RQ-DSN-012, RQ-DSN-013, RQ-GUI-017
- **ADR refs**: ADR-DSN-001 (DEC-DSN-005)
- **Acceptance Criteria**:
  - Given a slider and a selector both unavailable, When they are drawn, Then their captions use `text.disabled` and `text.disabledKey`, and neither image holds `light.on` nor the accent colour of its Tone.
  - Given each control, When it is hovered, pressed or focused, Then its edge, its cap or its ring follows the rule of section 3.
  - Given selectors of 2, 4 and 6 steps, When they are built, Then they have one key or one column, one column and two columns, as section 4 says, and no pointer target is smaller than `size.targetMinimum`.
  - Given the same control in Tones A and B, When both are drawn, Then the images differ only by `accent.toneA` and `accent.toneB`.
- **Dependencies**: TASK-DSN-001, TASK-DSN-002, TASK-DSN-003
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 224 of 224 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. States, colours, number of keys and columns, targets, and difference between both Tones checked on images drawn at 400 % (`ControlsTests.cpp`). Appearance not yet compared with the mockup by the owner.
- **Assumptions**: New `size.*` tokens with the values of the mockup, listed in section 2.3 of FTR-DSN-001. Shadows and halos are drawn without blur. The dial and the command key are drawn here; their behaviour comes with TASK-GUI-011 and TASK-GUI-009. The ring shows for the Tab key only, not after a click. A press on the cap of a slider does not move it, a press elsewhere brings it there.

### TASK-DSN-005: Draw the fluorescent display
- **Tier**: M
- **Status**: Done
- **Description**: Component that draws lines of characters as slanted segments, lit and unlit, with their glow, from the table of masks and the separate shapes of DEC-DSN-008 (sixteen segments, fourteen since TASK-DSN-010); raised frame with its bevels and strips for the main display, flat glass for the small ones. Name entry is left to the editor window.
- **Requirement refs**: RQ-DSN-007, RQ-DSN-013, RQ-DSN-014, RQ-GUI-010, RQ-BLD-006
- **ADR refs**: ADR-DSN-001 (DEC-DSN-008)
- **Acceptance Criteria**:
  - Given an empty display, When it is drawn, Then the unlit segments of all its cells are visible.
  - Given the 95 characters from `20H` to `7EH`, When their shapes are compared, Then the space alone is empty and no two are the same.
  - Given the scale doubled, When the display is drawn, Then the segment thickness and the glow radius are doubled, to within one pixel.
  - Given a scale of 137 %, When a character appears twice on a line, Then both drawings, without the glow of their neighbours, are identical to the pixel (wording agreed by the owner on 2026-12-23).
  - Given the main display, a Tone name and the connection state, When they are drawn, Then each has the size of section 2.7, and the main display alone has a bevel, strips, a cast shadow and a reflection.
  - Given the pointer over a Tone name or the connection state, When it is drawn, Then its edge uses `text.primary`.
- **Dependencies**: TASK-DSN-001
- **Assignee**: AI
- **Verification**: 179 tests of the `plugin` preset passed, and 142 of the `core` preset in a clean copy, 0 skipped. All the segments of the 64 cells visible when unlit; 95 shapes different on the drawn images; thickness and glow doubled within one pixel; an isolated character identical at every scale from 75 to 200 %; sizes 552 x 84, 176 x 28 and 216 x 54, relief on the main display only; hover edge. Redraw of the main display at 200 %: about 2 ms for 100 ms allowed (RQ-GUI-016). Images compared with the mockup. Review by another agent: no defect in the drawing; 13 of its 32 faults were not detected, tests added for them. Not verified in a real window nor on macOS.
- **Assumptions**: Table of D. Madison in its original version, since the copy of Xplorer gives one shape to `0` and `O`. Token `material.reflection` added, agreed by the owner. Shadow around the frame drawn by the panel, on request. Unavailable display: characters in `text.disabled`, without glow. A character outside `20H` to `7EH` leaves its cell unlit.

### TASK-DSN-006: Draw the section components
- **Tier**: M
- **Status**: Done
- **Description**: Section title on its line, envelope drawing from four values, connection state with its lights and texts, letter of a Tone, wordmark, and the image of the panel.
- **Requirement refs**: RQ-DSN-003, RQ-DSN-005, RQ-DSN-006, RQ-DSN-013, RQ-DSN-014, RQ-GUI-004
- **ADR refs**: ADR-DSN-001 (DEC-DSN-005, DEC-DSN-010)
- **Acceptance Criteria**:
  - Given a sustain at its maximum, When the envelope is computed, Then the line does not go down between the attack and the release; and a longer attack moves the highest point to the right.
  - Given the same four values in Tones A and B, When both envelopes are drawn, Then both images are the same.
  - Given an unavailable section, When it is drawn, Then its title holds the reason in words and uses `text.disabled`.
  - Given a port open, not chosen and failed, When the three states are drawn, Then each has its own text: the port name, NO INPUT or NO OUTPUT, FAILED.
  - Given the letter of a Tone, When the pointer is over it, pressed or not, Then its image does not change, and it holds `surface.plate` and the accent of its Tone only.
  - Given a port name of 40 characters that failed, When its line is drawn, Then it holds its first 9 characters and FAILED.
  - Given a value that changes, When the window is drawn again, Then the image of the panel is not computed again.
- **Dependencies**: TASK-DSN-001, TASK-DSN-002, TASK-DSN-003
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 252 of 252 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. Shape and same images: `EnvelopeDisplayTests.cpp`; unavailable title: `PatchAreaTests.cpp`; states of a port and names of 40 characters: `ConnectionPanelTests.cpp`; letter: `ToneColumnTests.cpp`; panel image drawn once: `EditorWindowTests.cpp`. Image of the wordmark compared by eye with the mockup: same place, shape and colour. The envelopes are not in the window yet: TASK-GUI-010 compares them.
- **Assumptions**: New tokens with the values of the mockup, for the envelope and the wordmark (FTR-DSN-001). The outlines of the letters stay in `Wordmark.cpp`, as a drawing, not as tokens. Glass and blur are shared by both displays.

### TASK-DSN-007: Render the component sheet
- **Tier**: M
- **Status**: Done
- **Description**: Logical canvas with a single transform, and a development program, not distributed, that places every component in every state on it and writes images at 75 %, 100 % and 200 % for the review by the owner.
- **Requirement refs**: RQ-DSN-005, RQ-DSN-006, RQ-DSN-007, RQ-DSN-008, RQ-DSN-013
- **ADR refs**: ADR-DSN-001 (DEC-DSN-007, DEC-DSN-010)
- **Acceptance Criteria**:
  - Given the canvas at 100 %, When its width is doubled, Then its height is doubled and no component moves relative to the others.
  - Given a scale requested below `canvas.scaleMinimum` or above `canvas.scaleMaximum`, When it is applied, Then the limit is used.
  - Given the program, When it runs, Then it writes the three images, with each component of section 4 in each state that the section lists, and prints the time taken to draw the panel at each scale.
  - Given the image at 100 % beside the mockup, When the owner compares them, Then they accept the materials and the colours of each component.
  - Given the files included in the plugin, When they are listed, Then none is a photograph.
- **Dependencies**: TASK-DSN-004, TASK-DSN-005, TASK-DSN-006
- **Assignee**: AI
- **Verification**: `ctest`: `plugin` 258 of 258 passed, `core` 165 of 165, clean copy of `core` 165 of 165, none skipped. Proportions and limits of the scale: `EditorWindowTests.cpp`. `superjx_component_sheet` writes the three images (1080 x 636, 1440 x 848, 2880 x 1696) and prints the time of the panel: 12 ms at 75 %, 21 ms at 100 %, 82 ms at 200 %; `ctest` runs it each time. Each component of section 4 was looked for by eye in the image at 100 %, in each state listed. The only files included in the plugin are the font and its licence, and no picture is versioned in `src` or `data`. The owner compared the image with the mockup and accepted it on 2026-12-24.
- **Assumptions**: Hover, press and focus are given to the drawing functions, or told to the components, since the program has no pointer. The main display does not react to the pointer (section 4 lists the hover for the names and the connection state), although a double click on it starts the entry of the name of the Patch: to be confirmed by the owner.

### TASK-DSN-008: Adjust the display values
- **Tier**: M
- **Status**: Done
- **Description**: Slant and unlit light of the fluorescent display taken from the photographs of the JX-10, with the sources and the intended deviations written in FTR-DSN-001. No code.
- **Requirement refs**: RQ-DSN-007, RQ-GUI-010
- **ADR refs**: ADR-DSN-001 (DEC-DSN-008)
- **Acceptance Criteria**:
  - Given each value of section 2.7 measured on a photograph, When it is compared with FACT-PHO-010, Then it agrees with it or its deviation is written.
  - Given `display.unlit`, When its ratios are computed, Then section 6 gives the same.
- **Dependencies**: TASK-IDX-009
- **Assignee**: AI
- **Verification**: Slant measured by two methods, the second one checked on synthetic characters: 0.10 after perspective correction. Ratios computed for 0.06: 1.11:1 and 11.9:1, as in section 6 at that time; TASK-DSN-009 changed the colours, and these ratios. No test: no code.
- **Assumptions**: Unlit segments stay visible as RQ-DSN-007 asks, but darker, although the JX-10 does not show them from the front.

### TASK-DSN-009: Adopt the JX-10 appearance
- **Tier**: L
- **Status**: Done
- **Description**: Mockup of the whole window after the photographs of the JX-10, approved by the owner, and the requirements, decisions and tasks brought in line with it. No code of SuperJX.
- **Requirement refs**: RQ-DSN-005, RQ-DSN-006, RQ-DSN-009, RQ-DSN-013, RQ-DSN-014, RQ-DSN-007, RQ-DSN-011, RQ-GUI-002 to RQ-GUI-005, RQ-GUI-007, RQ-GUI-012 to RQ-GUI-014, RQ-GUI-017, RQ-GUI-018, RQ-STA-013, RQ-STA-014
- **ADR refs**: ADR-DSN-001 (DEC-DSN-009, DEC-DSN-010)
- **Acceptance Criteria**:
  - Given the mockup, When its controls are counted, Then it holds the 44 parameters of each Tone and the 31 controls of the Patch.
  - Given the colours of the mockup, When they are compared with section 2.1, Then names and values are the same.
  - Given each pair of section 6, When its ratio is computed, Then it is the one written and reaches its minimum.
  - Given the process documents, When a token name is searched, Then it is in the tables of FTR-DSN-001.
- **Dependencies**: TASK-IDX-009, TASK-DSN-008
- **Assignee**: AI
- **Verification**: Script on the mockup: 71 sliders, no external reference, the 28 global colours and the names equal to section 2.1; all the ratios of section 6 computed again and equal; no unknown token name in the requirements, decisions and plans. The mockup is built from the 44 Tone and 33 Patch descriptions, 2 of them merged: 31 controls. Render checked by eye. Review by another agent: 11 remarks, all corrected. No test: no code of SuperJX.
- **Assumptions**: The dial follows the last parameter changed in the window, not the values received. Sizes of a few texts of the mockup rounded to the type tokens. Values at the ends of a slider are read on the main display.

### TASK-DSN-010: Adopt the JX-10 character cell
- **Tier**: L
- **Status**: Done
- **Description**: Cell of fourteen segments and a point, as on the display of the JX-10, in place of sixteen segments, with the shapes seen on the photographs; decision, requirements, list of dependencies and mockup brought in line with it. Asked by the owner on 2026-12-23.
- **Requirement refs**: RQ-DSN-007, RQ-DSN-008, RQ-DSN-013, RQ-GUI-010, RQ-BLD-006
- **ADR refs**: ADR-DSN-001 (DEC-DSN-008, amended)
- **Acceptance Criteria**:
  - Given an empty display, When it is drawn, Then each cell shows fourteen segments, of which one for the top, one for the bottom and two for the middle, and its point at the bottom right, all unlit.
  - Given the characters of FACT-PHO-009, FACT-PHO-057 and FACT-PHO-065, When they are drawn, Then their lit segments are those that these facts describe, except `0`, which has a slash (RQ-GUI-010).
  - Given the 95 characters from `20H` to `7EH`, When their shapes are compared, Then the space alone is empty and no two are the same.
  - Given a name in capitals and digits, When it is drawn beside the photograph `jx-10-display.jpg`, Then the owner accepts its shapes, those that no photograph shows included.
  - Given the mockup, When it is built again, Then its displays use the same table as the code.
- **Dependencies**: TASK-DSN-005, TASK-IDX-010, TASK-IDX-011
- **Assignee**: AI
- **Verification**: `plugin` preset: 184 of 184 tests pass; `core` preset on a clean copy: 142 of 142; 0 skipped. All photographed characters compared with the shapes by the author, those of the first photographs by a second agent too: `E`, `F` and `7` corrected, no other difference in the lit segments. Second agent: no defect in the code; its 4 faults out of 14 that no test caught are now caught. Mockup rebuilt from the table of the code, byte-identical. The owner saw trials with these shapes beside the photographs and ended them on 2026-12-23, to be refined later.
- **Assumptions**: `J`, `M`, `Q`, `V`, `W`, `Z`, the small letters and most signs are on no photograph: they follow the table. `.`, `!` and `?` light the point until TASK-DSN-011. The diagonals are longer than those of the JX-10 (FACT-PHO-066), left to TASK-DSN-011.

### TASK-DSN-011: Apply the retained display look
- **Tier**: L
- **Status**: Done
- **Description**: Look of the display closer to the photographs of the owner's JX-10, retained by the owner on 2026-12-23 after comparison at 100 %, to be refined later. Values of the trial, as fractions of the cell: `display.phosphor` `#25C9CD`, `display.phosphorCore` `#BDF8F8`; thickness 0.105; narrow glow of width 0.20, blur 0.113 and level 0.80; wide haze of width 0.55, blur 0.28 and level 0.42; unlit segments `#7FB4B4` at 0.11 over the phosphor at 0.06; dust on the glass at 0.10 and smears at 0.13, as a fixed texture; diagonals whose ends are at 0.055 from the vertical and 0.02 from the bar on one side, at 0.115 from the centre on the other. The point is kept for the edit mark: `.` becomes the lower left diagonal, as `,`, and `!` and `?` no longer light it.
- **Requirement refs**: RQ-DSN-007, RQ-DSN-008, RQ-DSN-013, RQ-GUI-010
- **ADR refs**: ADR-DSN-001 (DEC-DSN-008, amended)
- **Acceptance Criteria**:
  - Given the token file, When the display is drawn, Then its colours, glow, haze, unlit segments and texture come from tokens with the values above.
  - Given two texts with a character in common at the same place, When both are drawn, Then the texture of the glass is the same, and RQ-DSN-008 still holds.
  - Given the 95 characters from `20H` to `7EH`, When they are drawn, Then none lights the point, and only `.` and `,` have the same shape.
  - Given a cell marked as edited, When it is drawn, Then its point is lit, whatever its character.
- **Dependencies**: TASK-DSN-010, TASK-IDX-011
- **Assignee**: AI
- **Verification**: GCC on Linux. `plugin` 285 of 285 and `core` 166 of 166 passed, `core` also in a clean copy, 0 skipped. (1) token tables compared with the file, glow, haze and unlit colour measured on the images; (2) common part of two texts identical at 75, 100 and 200 %; (3) and (4) point looked at for the 95 characters, marked and not. The code was written before these tests, against the test-first rule: they were then run on a version with the haze, the marks, the diagonals and the clipping removed, and 6 scenarios failed. Mockup built again; the look was compared by eye with the photographs. Not built with MSVC.
- **Assumptions**: The distances of the diagonals are measured from the axes of the strokes, before the slant; the one from the centre is along the diagonal: confirmed by the owner afterwards. Dust and smears are on the main display alone; their number, sizes and places, chosen by eye, are constants of `Glass.cpp` and not tokens: approved by the owner afterwards. The mockup has other places for them. The glow of the envelopes and of the LFO waves follows the narrow glow, without haze. The haze stops at the edge of the glass. No requirement says yet when a cell is edited: the window marks none, and the owner will decide later.

### TASK-DSN-012: Colour the parameter columns by Tone
- **Tier**: M
- **Status**: Done
- **Description**: PART A and PART B of the lower area take the colours of Tones A and B, as accepted by the owner on 2026-12-23: letter on a black plate, line of the title and keys in `accent.toneA` or `accent.toneB`. The keys of KEY MODE, CHASE PLAY, the A+B link and SYSEX/NRPN become white, like `accent.patch`; COPY stays coral. Mockup, token file and tables follow.
- **Requirement refs**: RQ-DSN-006, RQ-DSN-011, RQ-GUI-007
- **ADR refs**: ADR-DSN-001
- **Acceptance Criteria**:
  - Given the mockup, When it is built, Then PART A and PART B differ only by the colours of their Tone, and no key common to both Tones uses one of them.
  - Given the token tables of FTR-DSN-001, When the tests run, Then they equal the token file and each documented pair keeps its contrast.
- **Dependencies**: TASK-DSN-010
- **Assignee**: AI
- **Verification**: GCC on Linux. Layout test changed first, for the new accents, and one new scenario: both failed, then `plugin` 281 of 281 and `core` 166 of 166 passed, `core` also in a clean copy, 0 skipped. The token tables and contrasts are checked by these tests. Mockup built again and compared by eye with a capture of the standalone program: same colours, plates and lines. Not built with MSVC.
- **Assumptions**: The window follows the mockup in the same task, since it exists now. New token `size.partPlate` = 14, not taken from an earlier mockup: approved by the owner afterwards. The coloured line of a title is a decoration, so it has no row in the contrast table.

### TASK-DSN-013: Enlarge the menu texts
- **Tier**: M
- **Status**: Done
- **Description**: Token `type.menu` and its font, used by the menu bar and by every menu in place of `type.label`.
- **Requirement refs**: RQ-DSN-015, RQ-STA-016
- **ADR refs**: ADR-DSN-001 (DEC-DSN-009)
- **Acceptance Criteria**: those of RQ-DSN-015; and, Given the program at 100 %, When the owner opens its menus, Then they find the texts sharp enough.
- **Dependencies**: TASK-STA-002
- **Assignee**: AI
- **Verification**: 2026-12-24, `plugin` 279/279, `core` 166/166, clean copy 166/166, none skipped. Sizes: `FontsTests.cpp`, `MainMenuTests.cpp`; an entry of 24 shows its text as wide as one of 48, so it is not reduced. An image of the bar and of a menu was read at 100 %: whole and clearer than before. The owner looked at them on the screen and accepted them on 2026-12-24.
- **Assumptions**: The font change applies to all the menus, those of the connection state and of the copy included, since they share one look.

### TASK-DSN-014: Draw the grain of the panel
- **Tier**: M
- **Status**: Done
- **Description**: The metal of the panel gets a grain of strength `material.grain`, which no code used. The strength goes from 0.20 to 0.10, in the mockup too: the owner found the first one too busy. It shares the generator of the strips of the main display. Chosen by the owner on 2026-12-24.
- **Requirement refs**: RQ-DSN-013, RQ-DSN-008, RQ-GUI-016
- **ADR refs**: ADR-DSN-001 (DEC-DSN-010)
- **Acceptance Criteria**:
  - Given the panel at 75, 100 and 200 %, When its metal is measured, Then the spread of its light is that of the mockup, and the grain is as fine as a pixel.
  - Given two panels at the same scale, When both are drawn, Then their images are identical.
- **Dependencies**: TASK-GUI-002, TASK-DSN-011
- **Assignee**: AI
- **Verification**: GCC on Linux. New scenario: failed on a panel without grain, then `plugin` 286 of 286 and `core` 166 of 166 passed, `core` also in a clean copy, 0 skipped. Spread of the light 4.1 on the mockup, less than 15 % away in the program at the three scales. Capture of the program identical to the pixel to the one that the owner chose. Panel drawn in about 190 ms at 200 %, 35 ms at 100 % (56 and 16 without grain), once for each size. Not built with MSVC.
- **Assumptions**: The groove test compares means of 40 pixels in place of single ones, since the metal is no longer smooth. The strips of the main display keep their own strength, 0.16.

### TASK-DSN-015: Draw the waves on their keys
- **Tier**: M
- **Status**: Done
- **Description**: The keys of the waveforms of DCO-1, DCO-2 and the LFO show the shape of the wave above its name, in the program and in the mockup, which reads the shapes from the code. Layout chosen by the owner on 2026-12-25 among three, and asked for the LFO too.
- **Requirement refs**: RQ-GUI-020, RQ-GUI-003, RQ-DSN-003, RQ-DSN-005, RQ-DSN-009
- **ADR refs**: ADR-DSN-001 (DEC-DSN-005), ADR-GUI-001 (DEC-GUI-003)
- **Acceptance Criteria**: those of RQ-GUI-020; and, Given a key of a wave that is unavailable, When it is drawn, Then its shape and its name are in `text.disabledKey`.
- **Dependencies**: TASK-DSN-004, TASK-GUI-005
- **Assignee**: AI
- **Verification**: GCC on Linux. Requirement committed first, then one new scenario: 11 checks failed, then `plugin` 287 of 287 and `core` 166 of 166 passed, `core` in a clean copy, 0 skipped. The scenario found an error of the first version, which drew the names without their shapes. A capture of the program and the mockup were compared by eye: same keys. Not built with MSVC.
- **Assumptions**: A wave is known by the name of its step, for the parameters whose identifier ends with `.waveform`: a step renamed in the data keeps its name and loses its shape, until the table of `WaveShapes.cpp` has it. The mockup still has no display above the LFO.

### TASK-DSN-016: Align the mockup with the window
- **Tier**: M
- **Status**: Done
- **Description**: The mockup takes from the window the line below the wordmark, the copy key of B, the arrows of the copy keys and the size of the names of the keys.
- **Requirement refs**: RQ-GUI-006, RQ-DSN-009, RQ-DSN-013
- **ADR refs**: ADR-DSN-001
- **Acceptance Criteria**:
  - Given the mockup and a capture of the window at 100 %, When they are laid one above the other, Then they differ only by what section 7.4 of FTR-DSN-001 lists.
- **Dependencies**: TASK-GUI-014
- **Assignee**: AI
- **Verification**: `checks.sh align` on a capture of TASK-GUI-014: 249 edges of keys and slots, 0 missing in the mockup; the same command on the mockup of the commit before fails. Line below the wordmark, copy keys, titles, UNISON and light of LINK compared by eye. The glow of the second line of the state display, cut before, is whole.
- **Assumptions**: The widths of the characters of Arimo are written in the script, since it uses the standard library of Python only. The colours of the materials were not measured.
