# PLAN-DSN-001: Design system tokens with drawn components

## Overview
Chain from the token file to the C++ constants, its checks, then the components of the catalogue of FTR-DSN-001 drawn
with these constants. The result is seen on a sheet of components, exported as images. The editor window (FTR-GUI-001)
is not part of it: no component is connected to the editing session yet, and the plugin keeps its plain JUCE window.

Order: TASK-DSN-008 (values of the display), then TASK-DSN-001, since it fixes the names used by all the others; then
TASK-DSN-002, TASK-DSN-003 and TASK-DSN-005 in parallel; then TASK-DSN-004 and TASK-DSN-006; TASK-DSN-007 last. The user
interface code goes into `src/plugin/ui`, the only layer that may use the JUCE user interface modules (RQ-BLD-004).

## References
- **Requirements**: RQ-DSN-001 to RQ-DSN-012, RQ-GUI-004, RQ-GUI-010, RQ-BLD-003, RQ-BLD-004, RQ-BLD-006
- **ADRs**: ADR-DSN-001, ADR-BLD-001

This plan implements the tasks in the format specified below.
---

## Tasks

### TASK-DSN-001: Generate the token header
- **Tier**: L
- **Status**: Not Started
- **Description**: File `data/design-tokens.json` with all the values of section 2 and the component tokens of section 4, CMake script that resolves the references, and library `design` that gives them to the code as constants without JUCE.
- **Requirement refs**: RQ-DSN-001, RQ-DSN-002, RQ-DSN-003, RQ-DSN-004, RQ-BLD-004
- **ADR refs**: ADR-DSN-001 (DEC-DSN-001 to DEC-DSN-004), ADR-BLD-001 (DEC-BLD-003)
- **Acceptance Criteria**:
  - Given the token file, When SuperJX is built, Then each semantic and component token has a constant with the value of its global token, and no global token has one.
  - Given a file with an unknown reference, a skipped tier, a raw value above the global tier or a malformed colour, When the script runs, Then it fails for each of the four and names the token.
  - Given a token changed in the file only, When SuperJX is built again, Then the constant has the new value.
  - Given each token table of FTR-DSN-001, When it is compared with the generated constants, Then names and values are the same.
- **Dependencies**: None
- **Assignee**: AI
- **Verification**:
- **Assumptions**:

### TASK-DSN-002: Check the token values
- **Tier**: M
- **Status**: Not Started
- **Description**: Tests of the contrast ratios, of the sums of the grid and of the smallest pointer targets, and search for raw visual values in the sources of the user interface.
- **Requirement refs**: RQ-DSN-010, RQ-DSN-011, RQ-DSN-012, RQ-BLD-003
- **ADR refs**: ADR-DSN-001 (DEC-DSN-006)
- **Acceptance Criteria**:
  - Given each pair of section 6, When its ratio is computed, Then it reaches the minimum of its row; and a pair at 4:1 for a minimum of 4.5 is reported with its name and ratio.
  - Given the layout tokens, When the width and height sums of section 2.3 are computed, Then they equal `canvas.width` and `canvas.height`.
  - Given a source text with `juce::Colour (0xff15181b)` or `withHeight (11.0f)`, When it is searched, Then each is reported with its file and line; and the sources of `src/plugin` give no report.
- **Dependencies**: TASK-DSN-001
- **Assignee**: AI
- **Verification**:
- **Assumptions**:

### TASK-DSN-003: Embed the typeface
- **Tier**: M
- **Status**: Not Started
- **Description**: Roboto Condensed from the Google Fonts repository, at a fixed revision, included in the plugin with its licence, and given explicitly to the three text styles of section 2.2.
- **Requirement refs**: RQ-DSN-009, RQ-BLD-006
- **ADR refs**: ADR-DSN-001 (DEC-DSN-009)
- **Acceptance Criteria**:
  - Given the three text styles, When their fonts are read, Then each has the typeface included in the program, with the size and weight of its tokens.
  - Given each caption and step name of the parameter descriptions, When its width is measured with the caption style, Then it fits in the cell of its control.
  - Given the list of dependencies, When it is read, Then the typeface is in it with its revision and its licence OFL-1.1, and the licence text is in the repository.
- **Dependencies**: TASK-DSN-001
- **Assignee**: AI
- **Verification**:
- **Assumptions**:

### TASK-DSN-004: Draw the standard controls
- **Tier**: L
- **Status**: Not Started
- **Description**: Single `LookAndFeel` for the slider, the step selector with its variants and the command button, in all the states of section 3 and with the accent colour of their area.
- **Requirement refs**: RQ-DSN-003, RQ-DSN-005, RQ-DSN-006, RQ-DSN-010, RQ-DSN-012
- **ADR refs**: ADR-DSN-001 (DEC-DSN-005)
- **Acceptance Criteria**:
  - Given a slider and a selector both unavailable, When they are drawn, Then both images hold `accent.disabled`, and neither holds the accent colour of its Tone.
  - Given each control, When it is hovered, pressed or focused, Then its boundary or its ring has the token of section 3.
  - Given selectors of 2, 4 and 6 steps, When they are built, Then they have one on/off cell, one column and two columns, and no pointer target is smaller than `size.targetMinimum`.
  - Given the same control in Tones A and B, When both are drawn, Then the images differ only by `accent.toneA` and `accent.toneB`.
- **Dependencies**: TASK-DSN-001, TASK-DSN-002, TASK-DSN-003
- **Assignee**: AI
- **Verification**:
- **Assumptions**:

### TASK-DSN-005: Draw the fluorescent display
- **Tier**: M
- **Status**: Not Started
- **Description**: Component that draws lines of characters as slanted segments, lit and unlit, with their glow, from the table of 16-segment masks and the three separate shapes of DEC-DSN-008. Name entry is left to the editor window.
- **Requirement refs**: RQ-DSN-007, RQ-GUI-010, RQ-BLD-006
- **ADR refs**: ADR-DSN-001 (DEC-DSN-008)
- **Acceptance Criteria**:
  - Given an empty display, When it is drawn, Then the unlit segments of all its cells are visible.
  - Given the 95 characters from `20H` to `7EH`, When their shapes are compared, Then the space alone is empty and no two are the same.
  - Given the scale doubled, When the display is drawn, Then the segment thickness and the glow radius are doubled, to within one pixel.
  - Given a scale of 137 %, When a character appears twice on a line, Then both drawings are identical to the pixel.
- **Dependencies**: TASK-DSN-001
- **Assignee**: AI
- **Verification**:
- **Assumptions**:

### TASK-DSN-006: Draw the section components
- **Tier**: M
- **Status**: Not Started
- **Description**: Section with its frame and title, envelope drawing from four values, and connection state with its three marks.
- **Requirement refs**: RQ-DSN-003, RQ-DSN-005, RQ-DSN-006, RQ-GUI-004
- **ADR refs**: ADR-DSN-001 (DEC-DSN-005)
- **Acceptance Criteria**:
  - Given a sustain at its maximum, When the envelope is computed, Then the line does not go down between the attack and the release; and a longer attack moves the highest point to the right.
  - Given the same four values in Tones A and B, When both envelopes are drawn, Then they differ only by their accent colour.
  - Given an unavailable section, When it is drawn, Then its title holds the reason in words and uses `text.disabled`.
  - Given a port open, not chosen and failed, When the three states are drawn in shades of grey, Then their marks have different shapes.
- **Dependencies**: TASK-DSN-001, TASK-DSN-002, TASK-DSN-003
- **Assignee**: AI
- **Verification**:
- **Assumptions**:

### TASK-DSN-007: Render the component sheet
- **Tier**: M
- **Status**: Not Started
- **Description**: Logical canvas with a single transform, and a development program, not distributed, that places every component in every state on it and writes images at 75 %, 100 % and 200 % for the review by the owner.
- **Requirement refs**: RQ-DSN-005, RQ-DSN-006, RQ-DSN-007, RQ-DSN-008
- **ADR refs**: ADR-DSN-001 (DEC-DSN-007)
- **Acceptance Criteria**:
  - Given the canvas at 100 %, When its width is doubled, Then its height is doubled and no component moves relative to the others.
  - Given a scale requested below `canvas.scaleMinimum` or above `canvas.scaleMaximum`, When it is applied, Then the limit is used.
  - Given the program, When it runs, Then it writes the three images, with each component of section 4 in each state that the section lists.
- **Dependencies**: TASK-DSN-004, TASK-DSN-005, TASK-DSN-006
- **Assignee**: AI
- **Verification**:
- **Assumptions**:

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
- **Verification**: Slant measured by two methods, the second one checked on synthetic characters: 0.10 after perspective correction. Ratios computed for 0.06: 1.11:1 and 11.9:1, as in section 6. No test: no code.
- **Assumptions**: Unlit segments stay visible as RQ-DSN-007 asks, but darker, although the JX-10 does not show them from the front.
