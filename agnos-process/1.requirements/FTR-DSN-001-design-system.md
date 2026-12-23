# FTR-DSN-001: SuperJX design system

## Overview
Single definition of every visual decision of SuperJX: colours, typography, spacing, strokes, control states and
fluorescent display. It owns the appearance, never the behaviour (FTR-GUI-001, FTR-TON-001, FTR-PAT-001). The
requirements come first; sections 0 to 10 instantiate the AGNOS design system template. Source:
`spec_jx10_editor_vst3.md` E1 and section 9 (existing editors are an inspiration, their graphics are not copied).

## Stakeholders
- **Owner**: SuperJX maintainer
- **Consumers**: FTR-GUI-001 and every later requirement, decision, task or code that shows something on the screen

---

## Functional Requirements

### RQ-DSN-001: Single source of visual values
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL take every colour, size, spacing, stroke, radius, ratio and font metric of its user interface from one data file, separate from the source code.
- **Rationale**: Xplorer had the same colour written in four files before its design system (FACT-XPR-730); a change must be made in one place.
- **Priority**: Must
- **Acceptance Criteria**: Given `accent.toneA` changed in the data file only, When SuperJX is rebuilt, Then every element that identifies Tone A has the new colour.
- **Dependencies**: None

### RQ-DSN-002: Separation of token tiers
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The data file SHALL hold raw values in the global tier only, semantic tokens that refer to global tokens, and component tokens that refer to semantic tokens.
- **Rationale**: A role can change its colour without a change in the controls that use it.
- **Priority**: Must
- **Acceptance Criteria**: Given the data file, When it is read, Then each semantic and component token holds a reference to the tier just below and no value.
- **Dependencies**: RQ-DSN-001

### RQ-DSN-003: Token names in the source code
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The build SHALL give the source code one named constant for each semantic and component token, with its resolved value.
- **Rationale**: A misspelt or removed token is then found by the compiler. Global tokens are not given, so that code cannot skip a tier.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a source file that uses a token removed from the data file, When SuperJX is built, Then the build fails.
  - Given a source file that uses a global token, When SuperJX is built, Then the build fails.
- **Dependencies**: RQ-DSN-002

### RQ-DSN-004: Rejection of an invalid token
- **Category**: Functional
- **EARS Type**: Unwanted-behavior
- **Statement**: IF a token has an unknown reference, a reference to a wrong tier, a raw value above the global tier or a malformed value, THEN the build SHALL fail and name this token.
- **Rationale**: A wrong token would otherwise be seen only on the screen.
- **Priority**: Must
- **Acceptance Criteria**: Given a component token that refers to a global token, When SuperJX is built, Then the build fails and the message names both tokens.
- **Dependencies**: RQ-DSN-002

### RQ-DSN-005: Shared control states
- **Category**: Functional
- **EARS Type**: State-driven
- **Statement**: WHILE a control is hovered, pressed, focused, selected or unavailable, SuperJX SHALL draw it with the rule of section 3, the same for all controls.
- **Rationale**: An unavailable function must be recognized at once (specification M6). In Xplorer only the knobs had such rules at first (FACT-XPR-730).
- **Priority**: Must
- **Acceptance Criteria**: Given a slider and a selector both unavailable, When they are drawn, Then both use `accent.disabled` and `text.disabled`, and neither has the colour of its Tone.
- **Dependencies**: RQ-DSN-003

### RQ-DSN-006: Visual identity of each Tone
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL mark the elements of Tone A with `accent.toneA`, those of Tone B with `accent.toneB`, and repeat the letter A or B in the title of each column.
- **Rationale**: With the same sections on both sides, editing the wrong Tone is the main risk of the window. Amber and blue stay distinct for the most common colour vision deficiencies, and the letter does not depend on colour.
- **Priority**: Must
- **Acceptance Criteria**: Given the window shown in shades of grey, When a user looks at a column, Then its title tells which Tone it holds.
- **Dependencies**: RQ-DSN-003

### RQ-DSN-007: Appearance of the fluorescent display
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw the fluorescent display as slanted segments in `display.phosphor` on `display.glass`, with the unlit segments visible at `display.unlit`, and with lengths expressed as fractions of the character cell.
- **Rationale**: The JX-10 has a fluorescent display of 32 characters on one line (FACT-VEC-308), with slanted segments (drawings of FACT-VEC-027 and FACT-VEC-107, checked on pages 10 and 27; photographs, FACT-PHO-009). Fractions keep the proportions at every scale, the glow included (FACT-XPR-108, FACT-XPR-777).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an empty display, When it is drawn, Then the unlit segments of all its cells are visible.
  - Given the scale doubled, When the display is drawn, Then the segment thickness and the glow radius in pixels are doubled, to within one pixel.
- **Dependencies**: RQ-DSN-003, RQ-DSN-008

### RQ-DSN-008: Uniform scaling of the window
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user resizes the window, SuperJX SHALL scale its whole content by one factor from `canvas.scaleMinimum` to `canvas.scaleMaximum`, keep its proportions and draw it at the resolution of the screen.
- **Rationale**: A single factor keeps every distance of section 2 valid. The smallest one gives 1080 x 636, which fits a screen of 1366 x 768.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the window at 100 %, When its width is doubled, Then its height, texts and strokes are doubled and no control moves relative to the others.
  - Given a scale of 137 %, When a character appears twice on a display line, Then both drawings are identical to the pixel.
- **Dependencies**: RQ-DSN-003

### RQ-DSN-009: Typeface independent of the system
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw its texts with a typeface included in the program.
- **Rationale**: Character widths differ between the default typefaces of Windows and macOS: a caption that fits on one could be cut on the other (FACT-XPR-106).
- **Priority**: Must
- **Acceptance Criteria**: Given a machine without this typeface, When the window opens, Then every caption is complete and inside its control.
- **Dependencies**: RQ-BLD-006

---

## Non-Functional Requirements

### RQ-DSN-010: Raw visual value count
- **Category**: Non-Functional
- **NFR Type**: Maintainability
- **EARS Type**: Ubiquitous
- **Statement**: The source code of the user interface SHALL hold no raw visual value.
- **Metric**: 0 colour, font size, stroke, radius or spacing written as a number outside the generated constants
- **Measurement Method**: Automated test that searches the user interface sources for the patterns of section 8, completed by the review of each user interface task
- **Priority**: Must
- **Acceptance Criteria**: Given a source file with `juce::Colour (0xff15181b)`, When the tests run, Then one fails and names the file and the line.
- **Dependencies**: RQ-DSN-003

### RQ-DSN-011: Contrast ratio of the texts
- **Category**: Non-Functional
- **NFR Type**: Accessibility
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL give each text, and each boundary of a control, at least the contrast ratio of its row in section 6.
- **Metric**: 4.5:1 for texts, 3:1 for control boundaries and unavailable texts, by the WCAG 2 formula
- **Measurement Method**: Automated test that computes the ratio of each pair of section 6 from the generated constants
- **Priority**: Must
- **Acceptance Criteria**: Given `text.secondary` darkened to 4:1 on `surface.section`, When the tests run, Then one fails and names the pair and its ratio.
- **Dependencies**: RQ-DSN-003

### RQ-DSN-012: Pointer target size
- **Category**: Non-Functional
- **NFR Type**: Usability
- **EARS Type**: Ubiquitous
- **Statement**: Each control SHALL react to the pointer on an area of at least `size.targetMinimum` in width and height at 100 %.
- **Metric**: 24 x 24 units of the logical canvas
- **Measurement Method**: Automated test on the bounds of the controls after the layout, and on the token values that define them
- **Priority**: Must
- **Acceptance Criteria**: Given the window at 100 %, When the bounds of all the controls are read, Then none is narrower or lower than 24.
- **Dependencies**: RQ-DSN-003

---

## 0. Agent Operating Rules (read this first)

*This section exists because scattered, inconsistent visual literals are*
*usually not introduced by one bad decision — they accumulate one small,*
*locally-reasonable AI or human edit at a time, each too small to trigger a*
*review. §0 is the standing contract that prevents that. An agentic AI*
*making ANY change that touches colour, size, spacing, radius, duration, or*
*component state SHALL follow this procedure before writing code.*

**Before writing a visual literal, resolve it through the token chain — never
skip a tier:**

```
Need a colour/size/duration/radius for new or changed UI code
  │
  ├─ 1. Does an existing COMPONENT token already name this exact thing?
  │     → yes: use it. Done.
  │
  ├─ 2. Does an existing SEMANTIC token fit the role (surface, text, border,
  │     accent, status)?
  │     → yes: reference it directly, or add a component token that aliases
  │       it if this component will need to override it independently later.
  │
  ├─ 3. No existing token fits.
  │     → Is this value genuinely reusable (will another component need the
  │       same role)?
  │         → yes: propose a new SEMANTIC token in §2 of the instantiated
  │           design-system document (add the row to the token table), THEN
  │           use it. Do this in the same change — never add the raw literal
  │           "temporarily" with a TODO to tokenise later.
  │         → no, truly one-off: still declare it as a named local constant
  │           at the top of the file/class (never inline) AND record it as a
  │           COMPONENT-scoped token in §4. A one-off is rare — if you find
  │           yourself adding a second one-off with the same value anywhere
  │           in the codebase, that is proof it was not one-off; promote it
  │           to a semantic token instead.
  │
  └─ 4. NEVER invent a new GLOBAL/raw palette or scale entry ad hoc while
        implementing a component. Global tokens (§2.0) are a closed set
        curated by design intent, not grown organically by feature work. If
        a component seems to need a wholly new base colour or size step,
        stop and ask (this is exactly the "two valid designs, irreconcilable
        trade-off" case that warrants a human decision, not a default).
```

**Hard rules (grep-checkable — treat a violation as a defect, not a style nit):**

1. No raw colour literal (`#RRGGBB`, `rgb(...)`, framework-native colour
   constructors with numeric arguments) outside the token module.
2. No raw numeric size/duration literal for a tokenised category (font size,
   corner radius, stroke width, spacing, animation duration) outside the
   token module — including inside a `LookAndFeel`/`Theme`/`Painter` class.
   The one exception: the token module's own definitions.
3. Every component token resolves to a semantic token; every semantic token
   resolves to a global token. No component token may hold a raw value
   directly (see §2's three-tier model) — this is what makes re-theming a
   one-place edit instead of a search-and-replace.
4. When two components independently need "the same-looking thing", that is
   a signal they should share one token, not each define their own with the
   same value — duplicate *values* under different *names* are exactly as
   bad as duplicate raw literals, because the next person who changes one
   won't know to change the other.
5. If you are about to write a state (hover/pressed/disabled/focused/
   selected) visual rule that isn't already in §3's state table, you are
   either implementing an already-decided state (look it up, don't
   reinvent it) or introducing a new one (add it to §3, don't bury a
   one-off rule inside a single component).

**When genuinely blocked** (missing token AND not clearly one-off AND not
obviously a new semantic role either): stop and ask, per the same
"ask when blocking" discipline as functional work — do not guess a colour or
size and move on. A wrong guess here is cheap to make and expensive to find
later, because it looks intentional.

---

## 1. Purpose and Principles

- **A and B can be compared at a glance.** The same parameter has the same place, size and drawing in both columns; only
  the accent colour differs.
- **Everything is visible.** The 44 parameters of each Tone and the Patch parameters are in one window, without tab.
- **The value leads.** On a section, the accent colour shows values only (slider fill, selected step, envelope) and the
  section titles; frames and captions stay neutral.
- **The display is the only luminous element.** Glow is kept for the fluorescent display; the rest is flat.
- **An identity of its own.** The order of the sections follows the PG-800 (FACT-PGM-004, OCR text checked on the image),
  which owners know. No graphic, logo, panel texture or colour set of the PG-8X, Xplorer or Roland is reproduced.
- **The display follows the JX-10.** Its proportions, slant and hue come from photographs of the instrument (FACT-PHO-009 to
  FACT-PHO-012, owner, 2026-12-23), each deviation being listed in section 2.7. The display of the PG-8X stays a second
  model for a later refinement. These images are only looked at: they are not under the licence of SuperJX.
- **The panel is not followed.** The metallic grey and the red, orange, blue and white captions of the buttons
  (FACT-PHO-014, FACT-PHO-018) are not reproduced: on SuperJX a colour names a Tone or a state.

## 2. Foundations: Design Tokens

The three tiers and the naming grammar are those of the template: `<category>.<family>.<step>` for global tokens, then a
name of role, then a name of component part. The values below are the first content of `data/design-tokens.json`
(ADR-DSN-001). Once this file exists it prevails, and a change of value updates the table in the same commit.
Sizes are in units of the logical canvas: one unit is one pixel at 100 % on a screen without magnification.

### 2.0 Global tier

A closed set (section 0, rule 4). Only this tier holds values. Colours are listed in section 2.1; the other values are
shared between roles under the names `size.<value>`, such as `size.8`, or `ratio.<name>` for the scale limits and the
fractions of section 2.7.

### 2.1 Colour

| Global token | Value | Use |
|---|---|---|
| `colour.graphite.950` | `#0E1012` | Deepest neutral |
| `colour.graphite.900` | `#15181B` | |
| `colour.graphite.800` | `#1D2125` | |
| `colour.graphite.700` | `#272C31` | |
| `colour.graphite.600` | `#363C42` | |
| `colour.graphite.500` | `#6B747D` | Lowest neutral at 3:1 on `graphite.800` |
| `colour.graphite.400` | `#858F98` | Lowest neutral at 4.5:1 on `graphite.800` |
| `colour.graphite.300` | `#AEB6BD` | |
| `colour.graphite.100` | `#E6E9EC` | Lightest neutral |
| `colour.amber.400` | `#F0B04A` | |
| `colour.sky.400` | `#7DB4F5` | |
| `colour.green.400` | `#6FCF7C` | |
| `colour.red.400` | `#F2807A` | |
| `colour.phosphor.400` | `#3DF0C4` | Blue-green, hue of 165 degrees; 163 and 173 on two photographs of the JX-10 (FACT-PHO-011) |
| `colour.phosphor.950` | `#07110F` | Dark glass. Deviation: neutral black on the JX-10 (FACT-PHO-011); the green tint is a choice |

In the next table, `graphite.900` stands for `colour.graphite.900`, and so on.

| Semantic token | Refers to | Role |
|---|---|---|
| `surface.base` | `graphite.900` | Window |
| `surface.section` | `graphite.800` | Section, header of a column |
| `surface.recessed` | `graphite.950` | Slider track, step not selected, envelope drawing |
| `surface.elevated` | `graphite.700` | Menu, dialog |
| `border.section` | `graphite.600` | Decorative frame of a section |
| `border.control` | `graphite.500` | Boundary of a control |
| `border.hover` | `graphite.300` | Boundary of a control under the pointer |
| `border.active` | `graphite.100` | Boundary of a pressed control, focus ring |
| `text.primary` | `graphite.100` | Values, buttons, connection state |
| `text.secondary` | `graphite.300` | Captions, steps not selected |
| `text.disabled` | `graphite.500` | Texts of an unavailable control |
| `text.onAccent` | `graphite.900` | Text on an accent colour |
| `accent.toneA` | `amber.400` | Tone A (Upper) |
| `accent.toneB` | `sky.400` | Tone B (Lower) |
| `accent.patch` | `graphite.300` | Patch area |
| `accent.disabled` | `graphite.500` | Value of an unavailable control |
| `status.open` | `green.400` | Port open |
| `status.none` | `graphite.400` | No port chosen |
| `status.failure` | `red.400` | Port that failed |
| `display.phosphor` | `phosphor.400` | Lit segments, glow |
| `display.glass` | `phosphor.950` | Background of the display |

- **Theming**: one dark theme. Another one would give each semantic token a second global token.
- **User-overridable colours**: none.

### 2.2 Typography

- **Font family**: Roboto Condensed, included in the program (RQ-DSN-009, ADR-DSN-001).

| Semantic token | Global token | Value | Role |
|---|---|---|---|
| `type.caption` | `size.11` | 11 | Caption of a control, label of a step |
| `type.label` | `size.13` | 13, `type.weightStrong` | Section title, button, connection state |
| `type.title` | `size.20` | 20, `type.weightStrong` | Title of a column |
| `type.weightStrong` | `ratio.weightStrong` | 700 | Weight of titles; the other texts use the regular weight |

- **Dynamic-fit bounds**: none. Texts are not shrunk: a caption has at most five letters in a slider cell, and the full
  name of the parameter is on the display (FTR-GUI-001).

### 2.3 Spacing and Layout Grid

- **Base unit**: 4.

| Semantic token | Value | Role |
|---|---|---|
| `space.tight` | 4 | Inside a control |
| `space.default` | 8 | Padding of a section, gap between sections |
| `space.loose` | 16 | Margin of the window |
| `canvas.width` | 1440 | Logical canvas |
| `canvas.height` | 848 | Logical canvas |
| `canvas.scaleMinimum` | 0.75 | Smallest window |
| `canvas.scaleMaximum` | 2.0 | Largest window |
| `layout.columnWidth` | 656 | Column of a Tone |
| `layout.commandWidth` | 80 | Strip of commands between the columns |
| `layout.headerHeight` | 72 | Display and connection state |
| `layout.toneHeaderHeight` | 40 | Title and name of a Tone |
| `layout.sectionTitleHeight` | 20 | Section title |
| `layout.captionHeight` | 16 | Line of captions |
| `size.targetMinimum` | 24 | Smallest pointer target; height of one step |
| `size.controlHeight` | 96 | Slider or four steps |
| `size.sliderWidth` | 28 | Slider cell |
| `size.toggleWidth` | 36 | On/off cell |
| `size.stepWidth` | 48 | Cell of one column of steps |
| `size.stepWideWidth` | 68 | Column of steps with long labels (key mode) |
| `size.envelopeHeight` | 64 | Envelope drawing |

- **Check of the grid**, made on a drawing at 1440 x 848 with the real captions and the chosen typeface:
  width 16 + 656 + 8 + 80 + 8 + 656 + 16 = 1440; height 16 + 72 + 8 + (40 + 8 + 148 + 8 + 148 + 8 + 220) + 8 + 148 + 16 = 848,
  where 148 = 8 + 20 + 96 + 16 + 8 and 220 = 148 + 64 + 8. The fullest row of a column takes 652 of 656 units, the Patch
  row 1368 of 1408; no caption is cut.
- **Scaling model**: one uniform factor for the whole canvas (RQ-DSN-008). Nothing stays fixed in pixels, except the
  character cells of the display, rounded down to whole pixels (ADR-DSN-001).

### 2.4 Geometry

| Semantic token | Value | Role |
|---|---|---|
| `radius.control` | 2 | Steps, sliders, displays |
| `radius.section` | 4 | Sections, buttons |
| `stroke.border` | 1 | Every boundary |
| `stroke.focus` | 2 | Focus ring |
| `stroke.envelope` | 2 | Envelope line |

- **Elevation model**: flat, no shadow. The display alone is recessed, by a frame in `border.section`.

### 2.5 Iconography and Imagery

- **Style, format**: vector shapes drawn by code, no raster image, so that every scale stays sharp.
- **Shapes**: status marks of section 6 only. Buttons and waveforms are written, not drawn.
- **Sourcing policy**: drawn for SuperJX; nothing comes from an existing editor.

### 2.6 Motion and Timing

- **Duration scale**: none. No animation in this version.
- **When not to animate**: a value, a slider or an envelope never moves gradually to its new position, since the user
  could read a wrong value (FTR-MID-001).

### 2.7 Fluorescent display

Lengths are fractions of the width of the cell; the vertical axis goes from 0 to 4/3. The proportions agree with a
photograph of the JX-10 display (FACT-PHO-010): 0.64 between the left and right segments for about 0.6 measured, 1.02
between the top and bottom ones for about 1.0, a thickness of 0.09 for at most 0.14, blur included. The slant is the
measured one, corrected for the perspective. The photograph is small (13 pixels for a character), so a second decimal is
a choice.

| Semantic token | Value | Role |
|---|---|---|
| `display.cellWidth` | 15 | Cell width in canvas units |
| `display.cellHeight` | 20 | Cell height in canvas units |
| `display.padding` | 8 | Glass around the characters, in canvas units |
| `display.segmentLeft` | 0.18 | Left segments |
| `display.segmentRight` | 0.82 | Right segments |
| `display.segmentTop` | 0.14 | Top segments |
| `display.segmentBottom` | 1.16 | Bottom segments |
| `display.segmentStroke` | 0.09 | Thickness |
| `display.segmentGap` | 0.03 | Shortening at each end |
| `display.slant` | 0.10 | Horizontal shift per unit of height |
| `display.unlit` | 0.06 | Light of an unlit segment, relative to a lit one |
| `display.glowRadius` | 0.12 | Radius of the glow |
| `display.glowLevel` | 0.60 | Strength of the glow |

Deviations from the JX-10, all intended:
- **Unlit segments**: they cannot be seen from the front on a lit JX-10 display, only at a low angle when it is off
  (FACT-PHO-012). SuperJX keeps them, very dark, so that an empty display shows its cells (RQ-DSN-007).
- **Digit 0**: it has no slash on the JX-10 (FACT-PHO-009). SuperJX must draw it differently from the letter O
  (RQ-GUI-010).
- **Glow**: chosen by eye, since the photographs do not allow it to be measured.

## 3. Component Interaction States

| State | Trigger | Visual rule | Notes |
|---|---|---|---|
| Idle | no interaction | Tokens of the component | |
| Hover | pointer over | Boundary in `border.hover` | |
| Pressed | button down or dragging | Boundary in `border.active` | The display shows the value |
| Focused | keyboard focus | Ring of `stroke.focus` in `border.active`, outside the control | Visible without a pointer |
| Disabled | function unavailable | Texts in `text.disabled`, value in `accent.disabled`, boundary in `border.section` | The reason is written in the title of the section |
| Selected | chosen step, link on | Fill in the accent colour, text in `text.onAccent` | Differs by its fill, not only by its hue |
| Error | failed port | `status.failure`, with its mark and its text | |

## 4. Component Catalogue

A component token refers to the semantic token shown.

### Slider
| Field | Value |
|---|---|
| Anatomy | track, value, thumb, caption |
| States implemented | idle, hover, pressed, focused, disabled |
| Tokens used | `slider.track` = `surface.recessed`; `slider.frame` = `border.control`; `slider.thumb` = `text.primary`; `slider.caption` = `text.secondary`; value = accent of its area |
| Variants | none |
| Behaviour owner | RQ-GUI-003 |

### Step selector
| Field | Value |
|---|---|
| Anatomy | one cell per step, one above the other, caption |
| States implemented | idle, hover, pressed, focused, selected, disabled |
| Tokens used | `step.fill` = `surface.recessed`; `step.frame` = `border.control`; `step.text` = `text.secondary`; `step.selectedText` = `text.onAccent`; selected cell = accent of its area |
| Variants | one column up to four steps; two columns for five or six; on/off cell for two steps named Off and On; slider for more than six |
| Behaviour owner | RQ-GUI-003 |

### Section
| Field | Value |
|---|---|
| Anatomy | background, frame, title |
| States implemented | idle, disabled |
| Tokens used | `section.fill` = `surface.section`; `section.frame` = `border.section`; title = accent of its area |
| Variants | with or without an envelope |
| Behaviour owner | RQ-GUI-002, RQ-GUI-007, RQ-GUI-013 |

### Envelope drawing
| Field | Value |
|---|---|
| Anatomy | background, line |
| States implemented | idle |
| Tokens used | `envelope.fill` = `surface.recessed`; `envelope.stroke` = `stroke.envelope`; line = accent of its Tone |
| Variants | none |
| Behaviour owner | RQ-GUI-004 |

### Command button
| Field | Value |
|---|---|
| Anatomy | background, frame, text |
| States implemented | idle, hover, pressed, focused, selected (link only), disabled |
| Tokens used | `button.fill` = `surface.section`; `button.frame` = `border.control`; `button.text` = `text.primary`; `button.selectedFill` = `text.primary` |
| Variants | none |
| Behaviour owner | RQ-GUI-005, RQ-GUI-006 |

### Fluorescent display
| Field | Value |
|---|---|
| Anatomy | glass, frame, unlit segments, lit segments, glow |
| States implemented | idle, focused (name entry), disabled |
| Tokens used | tokens of section 2.7, `display.phosphor`, `display.glass`; frame = `border.section` |
| Variants | main display of two lines of 32 characters; Tone name of one line of 10 characters |
| Behaviour owner | RQ-GUI-008 to RQ-GUI-011 |

### Connection state
| Field | Value |
|---|---|
| Anatomy | status mark, text |
| States implemented | idle, hover, focused, error |
| Tokens used | `status.open`, `status.none`, `status.failure`; text = `text.primary` |
| Variants | one line for the input, one for the output |
| Behaviour owner | RQ-GUI-012 |

## 5. Layout Patterns

- **Twin columns**: Tone A on the left, Tone B on the right, built by the same code from the same description; the strip
  between them holds the commands that concern both.
- **Row of sections**: the sections of a row share the free width in proportion to their content, so that the row always
  fills its column.
- **Control cell**: control of `size.controlHeight` above a caption of `layout.captionHeight`; captions of a row are aligned.

| Row | Sections, from left to right |
|---|---|
| Header | main display; connection state |
| Tone 1 | DCO-1, DCO-2, DCO MOD |
| Tone 2 | MIXER, VCF, VCA |
| Tone 3 | LFO, ENV-1, ENV-2, CHORUS |
| Patch | KEYS, PERFORMANCE, PART A, PART B, CHASE PLAY |

## 6. Accessibility and Ergonomics

- **Contrast** (RQ-DSN-011), computed on the values of section 2.1:

| Foreground | Background | Minimum | Computed |
|---|---|---|---|
| `text.primary` | `surface.base` / `surface.section` / `surface.elevated` | 4.5 | 14.6 / 13.3 / 11.6 |
| `text.secondary` | `surface.section` / `surface.recessed` | 4.5 | 7.9 / 9.3 |
| `text.onAccent` | `accent.toneA` / `accent.toneB` / `accent.patch` / `button.selectedFill` | 4.5 | 9.4 / 8.3 / 8.7 / 14.6 |
| `accent.toneA` / `accent.toneB` / `accent.patch` | `surface.section` | 4.5 | 8.5 / 7.5 / 7.9 |
| `status.open` / `status.none` / `status.failure` | `surface.base` | 4.5 | 9.2 / 5.4 / 6.9 |
| `display.phosphor` | `display.glass` | 4.5 | 13.2 |
| `border.control` | `surface.section` / `surface.recessed` | 3 | 3.4 / 4.0 |
| `text.disabled` | `surface.section` / `surface.recessed` | 3 | 3.4 / 4.0 |
| `text.onAccent` | `accent.disabled` | 3 | 3.8 |

  An unlit segment has 1.1:1 on the glass and 12:1 with a lit one: just visible, and never read as a character.
- **Minimum hit target size**: `size.targetMinimum` (RQ-DSN-012).
- **Resizability**: RQ-DSN-008.
- **Never colour alone**: a Tone has its letter; a selected step has its fill; an unavailable section has its reason in
  words; a port has a mark of its own (disc: open; ring: none; cross: failure) and a text.

## 7. Framework Binding

### 7.1 Token module

`data/design-tokens.json` gives the generated header `superjx/design/tokens.hpp`, namespace `superjx::design`, without any
JUCE type (ADR-DSN-001). Transliteration: the words separated by dots are joined in camel case, so that
`surface.recessed` becomes `surfaceRecessed`.

### 7.2 Rendering integration

One `LookAndFeel` class draws the standard controls and their states; the display, the envelope and the sections are
components of their own that read the same constants. One function converts a colour constant to `juce::Colour`.

### 7.3 State-to-code mapping

Hover: `isMouseOver()`. Pressed: `isMouseButtonDown()`. Focused: `hasKeyboardFocus (true)`. Disabled: `isEnabled()`.
Selected: value of the parameter. Error: state of the port.

### 7.4 Prototyping and mockup sync

A mockup reads `data/design-tokens.json` or is not kept in the repository.

## 8. Testability

- **Headless verification**: token tiers, generated values, contrast ratios, grid sums and smallest targets, in the tests
  that need no screen (RQ-BLD-003). Appearance itself is checked by eye on the standalone application.
- **Regression check** (RQ-DSN-010): a test reads the user interface sources and refuses `Colour (` followed by a number,
  `Colour::from`, `Colours::`, and a number other than 0 given to `withHeight`, `setLineThickness`, `PathStrokeType`,
  `drawRect`, `drawRoundedRectangle`, `fillRoundedRectangle`, `reduced`, `removeFrom` or `withTrimmed`.

## 9. Governance

- **Adding a token**: add it to the data file and to the table here in the same commit, with a note if it is a choice or
  a deviation; a new global value needs the agreement of the owner.
- **Changing a value**: in the data file only. If code must change too, the token is badly defined.
- **Deprecating a token**: remove it; the compiler finds the remaining uses.
- **Drift prevention**: section 0 and the test of section 8.
- **Document ownership**: SuperJX maintainer.

## 10. Non-Goals

- The behaviour of the controls (FTR-GUI-001) and of the Tones and Patch (FTR-TON-001, FTR-PAT-001).
- A light theme, colours chosen by the user, animations.
- An imitation of the JX-10 panel, of the PG-800 or of an existing editor.
- The library window (specification 4.5): it will use these tokens, but its components are not in the catalogue yet.

---

## Appendix: Good and Bad Examples

| Bad | Good | Why |
|---|---|---|
| `g.setColour (juce::Colour (0xff1d2125));` | `g.setColour (toJuce (design::sectionFill));` | Raw value (section 0, rule 1) |
| `accent.toneA` used to signal a warning | `status.failure` with its mark | A colour of identity is not a status |
| `if (! enabled) g.setOpacity (0.4f);` in one control | Disabled rule of the `LookAndFeel` | Shared state decided again (section 3) |
| `"slider.track": { "ref": "colour.graphite.950" }` | `"slider.track": { "ref": "surface.recessed" }` | Tier skipped: the build refuses it (RQ-DSN-004) |
| Glow radius of 2 pixels | `display.glowRadius` multiplied by the cell width | The glow would shrink when the window grows (RQ-DSN-007) |
