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
- **Acceptance Criteria**: Given a slider and a selector both unavailable, When they are drawn, Then their captions use `text.disabled` and `text.disabledKey`, no light is on, and neither has the colour of its Tone.
- **Dependencies**: RQ-DSN-003

### RQ-DSN-006: Visual identity of each Tone
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL print the key captions of Tone A and of its part of the Patch in `accent.toneA`, those of Tone B and of its part in `accent.toneB`, and title each column and each part of the Patch LOWER [B] or UPPER [A], in one typeface and wholly in the accent of its Tone.
- **Rationale**: With the same sections on both sides, editing the wrong Tone is the main risk of the window. Both colours are those of key captions of the JX-10 (FACT-PHO-018). Amber and blue stay distinct for the most common colour vision deficiencies, and the word and the letter do not depend on colour. Brackets, colour and absence of a plate chosen by the owner on 2026-12-28: a coloured title tells both Tones apart at a glance, for a contrast on the metal of 3:1 instead of 4.5:1 (RQ-DSN-011).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given both columns, When they are drawn, Then the key captions of the left one use `accent.toneB`, those of the right one `accent.toneA`, and their heads read LOWER [B] and UPPER [A], in the same accents.
  - Given the Patch area, When it is drawn, Then the title, its line and the key captions of UPPER [A] use `accent.toneA`, those of LOWER [B] `accent.toneB`, and no other section of the area uses one of them.
  - Given the window shown in shades of grey, When a user looks at a column, Then its letter and its title tell which Tone it holds.
- **Dependencies**: RQ-DSN-003

### RQ-DSN-007: Appearance of the fluorescent display
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw the fluorescent display as slanted segments in `display.phosphorCore` on `display.glass`, with a narrow glow and a wide haze in `display.phosphor`, with the unlit segments visible at `display.unlit` and `display.unlitVeil`, with a fixed texture of dust and smears on the glass of the main display, and with lengths expressed as fractions of the character cell.
- **Rationale**: The JX-10 has a fluorescent display of 32 characters on one line (FACT-VEC-308), with slanted segments (drawings of FACT-VEC-027 and FACT-VEC-107, checked on pages 10 and 27; photographs, FACT-PHO-009, FACT-PHO-057). Its unlit segments can be seen while it is lit (FACT-PHO-058). Fractions keep the proportions at every scale, the glow included (FACT-XPR-108, FACT-XPR-777). Glow, haze, colours and texture are those that the owner retained beside the photographs of their JX-10 (2026-12-23; FACT-PHO-066, FACT-PHO-067). The point marks an edited cell, as on the JX-10 (FACT-PHO-059, FACT-PHO-064).
- **Priority**: Must
- **Acceptance Criteria**:
  - Given an empty display, When it is drawn, Then the unlit segments of all its cells are visible.
  - Given the scale doubled, When the display is drawn, Then the segment thickness and the glow radius in pixels are doubled, to within one pixel.
  - Given two texts with a character in common at the same place, When both are drawn, Then the texture of the glass is the same.
  - Given a cell marked as edited, When it is drawn, Then its point is lit, whatever its character; no character lights it.
- **Dependencies**: RQ-DSN-003, RQ-DSN-008

### RQ-DSN-008: Uniform scaling of the window
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the user resizes the window, SuperJX SHALL scale its whole content by one factor from `canvas.scaleMinimum` to `canvas.scaleMaximum`, keep its proportions and draw it at the resolution of the screen.
- **Rationale**: A single factor keeps every distance of section 2 valid. The smallest one gives 1080 x 636, which fits a screen of 1366 x 768.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the window at 100 %, When its width is doubled, Then its height, texts and strokes are doubled and no control moves relative to the others.
  - Given a scale of 137 %, When a character appears twice on a display line, Then both drawings, without the glow of their neighbours nor the texture of the glass, are identical to the pixel.
- **Dependencies**: RQ-DSN-003

### RQ-DSN-009: Typeface independent of the system
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw its texts with a typeface included in the program.
- **Rationale**: Character widths differ between the default typefaces of Windows and macOS: a caption that fits on one could be cut on the other (FACT-XPR-106).
- **Priority**: Must
- **Acceptance Criteria**: Given a machine without this typeface, When the window opens, Then every caption is complete and inside its control.
- **Dependencies**: RQ-BLD-006

### RQ-DSN-013: Appearance of the JX-10 panel
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw its panel, keys, lights, sliders, dial and main display with the materials of section 2.8, after those of the JX-10, without any copied photograph and without the Roland logo.
- **Rationale**: The owner chose this appearance on the mockup `docs/mockup/superjx-window-v2.svg` (2026-12-23), drawn from the photographs (FACT-PHO-009 to FACT-PHO-024). The owners of a JX-10 find its panel again. The photographs belong to their author, and the logo to Roland.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the window at 100 % beside the mockup, When the owner compares them, Then they accept the materials and the colours of each component of section 4, except the R and the J of the wordmark, redrawn since; and each place is that of the tokens of section 2.3, to within one unit.
  - Given the files distributed with SuperJX, When they are listed, Then none is a photograph.
  - Given the window, When its texts and shapes are read, Then it holds the wordmark of SuperJX, and neither the name nor the logo of Roland.
  - Given a small display, When it is drawn, Then it has neither bevel, nor cast shadow, nor reflection; the main display alone is raised.
- **Dependencies**: RQ-DSN-003, RQ-DSN-007

### RQ-DSN-014: Distinction between controls and marks
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw the relief of a key, a cap or a dial on the elements that the pointer operates only, and SHALL draw every mark flat.
- **Rationale**: Asked by the owner on the mockup (2026-12-23): the letters A and B, drawn as keys at first, looked like buttons without having any function.
- **Priority**: Must
- **Acceptance Criteria**:
  - Given the letter of a Tone, a light, a title or an envelope, When it is drawn, Then it has neither the edge, nor the gradient, nor the shadow of a key, and a click on it does nothing.
  - Given each element drawn with the relief of a key, a cap or a dial, When it is available and operated, Then it does the function that a requirement gives it.
  - Given a display that reacts to the pointer (a name), or the lines of the connection state, When the pointer is over it, Then its edge uses `text.primary`; and that of an envelope does not change.
- **Dependencies**: RQ-DSN-005, RQ-DSN-013, RQ-GUI-011, RQ-GUI-014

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
- **Metric**: 4.5:1 for texts, 3:1 for control boundaries, unavailable texts and the titles in the accent of a Tone, by the WCAG 2 formula
- **Measurement Method**: Automated test that computes the ratio of each pair of section 6 from the generated constants
- **Priority**: Must
- **Acceptance Criteria**: Given `text.primary` darkened to 4:1 on `surface.panel`, When the tests run, Then one fails and names the pair and its ratio.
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

### RQ-DSN-015: Menu text size
- **Category**: Non-Functional
- **NFR Type**: Usability
- **EARS Type**: Ubiquitous
- **Statement**: SuperJX SHALL draw the texts of its menu bar and of its menus at the size `type.menu`.
- **Rationale**: The owner found these texts blurred at 100 % on 2026-12-24, and asked for a larger font. At `type.label`, a stroke of a small letter is thinner than a pixel and spreads over two. The other texts of the window are in capitals, which stay legible at this size. Compared from 10 to 14 on a screen at 96 dpi: 14 is the clearest, and an entry of `size.targetMinimum` holds it without any reduction.
- **Metric**: `type.menu`, 14 units, at a window size of 100 %
- **Measurement Method**: Automated test on the fonts that the menus use and on the height of their entries; look on the screen by the owner
- **Priority**: Must
- **Acceptance Criteria**:
  - Given a menu open at 100 %, When its fonts are read, Then those of the bar and of the entries have the size `type.menu`.
  - Given an entry of the lowest height, When its text is drawn, Then its font is not reduced.
  - Given the longest title of the bar, When the bar is drawn, Then the title is whole.
- **Dependencies**: RQ-DSN-003, RQ-DSN-009, RQ-DSN-012, RQ-GUI-006, RQ-GUI-014, RQ-STA-013, RQ-STA-016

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
- **The look is that of the JX-10** (owner, 2026-12-23, RQ-DSN-013): warm metallic grey, black keys in a common frame,
  red lights, sliders with a red dot, titles in the middle of a thin line, blue-green display. The mockup
  `docs/mockup/superjx-window-v2.svg` is the reference. It replaces the first choice of a flat graphite style.
- **Lights and positions give the values.** A red light shows the chosen step, the cap of a slider its value. A colour of
  caption tells what a key belongs to, never a value: amber for Tone A, blue for Tone B, white
  for what concerns both, red for copies.
- **One raised display.** The main display has the bevelled frame of the JX-10. The small ones are flat glasses, so that the
  window is not overloaded (owner, 2026-12-23).
- **What looks like a key is a key.** Relief means that an element can be operated; a mark is flat (RQ-DSN-014).
- **The order of the sections follows the PG-800** (FACT-PGM-004, OCR text checked on the image), which owners know; its
  look does not, nor that of the PG-8X.
- **Nothing is copied.** Everything is redrawn: the photographs are only looked at. The wordmark has wide letters drawn for
  SuperJX in the spirit of those of the TR-909 (owner, 2026-12-23); the TR-909 font is neither embedded nor traced, since its
  licence is not known (FACT-FNT-007). To be reviewed before a publication, since it recalls the name of the instrument.

## 2. Foundations: Design Tokens

The three tiers and the naming grammar are those of the template: `<category>.<family>.<step>` for global tokens, then a
name of role, then a name of component part. The values below are those of `data/design-tokens.json`
(ADR-DSN-001). This file prevails, and a change of value updates the table in the same commit: a test compares them.
Sizes are in units of the logical canvas: one unit is one pixel at 100 % on a screen without magnification.

### 2.0 Global tier

A closed set (section 0, rule 4). Only this tier holds values. Colours are listed in section 2.1; the other values are
shared between roles under the names `size.<value>`, such as `size.8`, or `ratio.<name>` for the scale limits and the
fractions of section 2.7.

### 2.1 Colour

| Global token | Value |
|---|---|
| `colour.metal.100` | `#ECE9E0` |
| `colour.metal.150` | `#C4C1B8` |
| `colour.metal.200` | `#A19E96` |
| `colour.metal.300` | `#8B8A84` |
| `colour.metal.400` | `#78766F` |
| `colour.metal.500` | `#6A6861` |
| `colour.metal.600` | `#5E5C56` |
| `colour.metal.700` | `#4E4D49` |
| `colour.metal.800` | `#33322F` |
| `colour.black.500` | `#5B5B5B` |
| `colour.black.600` | `#454546` |
| `colour.black.700` | `#333334` |
| `colour.black.800` | `#282829` |
| `colour.black.850` | `#1D1D1E` |
| `colour.black.900` | `#111112` |
| `colour.black.950` | `#0B0B0C` |
| `colour.glass.900` | `#151716` |
| `colour.glass.950` | `#0B0D0C` |
| `colour.amber.400` | `#F3B062` |
| `colour.sky.400` | `#8CC4F6` |
| `colour.coral.400` | `#FF867A` |
| `colour.vermilion.500` | `#FF5A45` |
| `colour.red.500` | `#FF3C4C` |
| `colour.red.200` | `#FFC2BD` |
| `colour.green.500` | `#4FE07B` |
| `colour.green.200` | `#D6FFE0` |
| `colour.phosphor.400` | `#25C9CD` |
| `colour.phosphor.300` | `#7FB4B4` |
| `colour.phosphor.200` | `#BDF8F8` |

`metal` holds the warm greys of the panel, `black` the neutral ones of the keys. The hues come from the photographs
(FACT-PHO-011, FACT-PHO-018, FACT-PHO-019); the lightnesses are chosen by eye, since the photographs do not give them.

In the next table, `metal.500` stands for `colour.metal.500`, and so on.

| Semantic token | Refers to | Role |
|---|---|---|
| `surface.panelLight` | `metal.500` | Panel, upper left |
| `surface.panel` | `metal.600` | Panel, middle |
| `surface.panelDark` | `metal.700` | Panel, lower right |
| `surface.stripLight` | `metal.200` | Strips beside the main display, first stop |
| `surface.strip` | `metal.400` | Second stop |
| `surface.stripDark` | `metal.500` | Third stop |
| `surface.keyLight` | `black.600` | Cap of a key or slider, upper left |
| `surface.key` | `black.700` | Cap, middle; background of the captions |
| `surface.keyDark` | `black.800` | Cap, lower right |
| `surface.keyEdge` | `black.850` | Edge of a cap |
| `surface.groove` | `black.950` | Grooves, frame of the keys, slot of a slider, shadows |
| `surface.bezelTop` | `black.800` | Bevel of the main display, top |
| `surface.bezelSide` | `black.850` | Bevel, left |
| `surface.bezelBottom` | `black.900` | Bevel, right and bottom |
| `surface.rail` | `metal.400` | Bottom of a slot, middle |
| `surface.railDark` | `metal.800` | Bottom of a slot, sides |
| `surface.disc` | `black.500` | Dial, upper left |
| `surface.dimple` | `metal.400` | Hollow of the dial |
| `border.control` | `metal.150` | Lit edge below and on the right of a frame |
| `border.highlight` | `metal.300` | Lit upper edge of a cap |
| `border.ring` | `black.700` | Ring of the dial |
| `text.primary` | `metal.100` | Titles, captions, scales |
| `text.disabled` | `metal.150` | Captions of an unavailable control on the panel |
| `text.disabledKey` | `metal.200` | Captions of an unavailable key |
| `accent.toneA` | `amber.400` | Keys of Tone A and of the part UPPER [A] |
| `accent.toneB` | `sky.400` | Keys of Tone B and of the part LOWER [B] |
| `accent.patch` | `metal.100` | Keys of the Patch |
| `accent.function` | `metal.100` | Keys of KEY MODE, CHASE PLAY and transport |
| `accent.transfer` | `coral.400` | Keys that copy a Tone, link, and step to another Patch |
| `light.off` | `metal.700` | Light off |
| `light.on` | `red.500` | Light of a chosen step |
| `light.onCore` | `red.200` | Its bright centre |
| `light.open` | `green.500` | Port open |
| `light.openCore` | `green.200` | Its bright centre |
| `light.active` | `green.200` | Port through which a message passes; its halo is wider, in `light.open` |
| `light.activeCore` | `metal.100` | Its bright centre |
| `light.failure` | `red.500` | Port that failed |
| `slider.dot` | `vermilion.500` | Dot on the cap of a slider |
| `display.phosphor` | `phosphor.400` | Glow, haze, unlit segments |
| `display.phosphorCore` | `phosphor.200` | Lit segments, envelope line |
| `display.unlitSegment` | `phosphor.300` | Veil over the unlit segments |
| `display.glassTop` | `glass.950` | Glass, top |
| `display.glass` | `glass.900` | Glass, bottom |

- **Theming**: one theme, that of the JX-10. Another one would give each semantic token a second global token.
- **User-overridable colours**: none.

### 2.2 Typography

- **Font family**: Arimo, included in the program (RQ-DSN-009, ADR-DSN-001). It has the widths of Arial and the look of the
  captions of the JX-10 (FACT-PHO-015).

| Semantic token | Global token | Value | Role |
|---|---|---|---|
| `type.caption` | `size.8` | 8, `type.weightStrong` | Caption of a control or of a key |
| `type.captionMinimum` | `size.6-5` | 6.5 | Smallest caption, for a long step name such as TRIANGLE |
| `type.label` | `size.10` | 10 | Section title and name of the dial; in the strong weight, caption of a command key and line below the wordmark |
| `type.menu` | `size.14` | 14 | Menu bar of the application and all the menus (RQ-DSN-015); asked for by the owner, not on the mockup |
| `type.title` | `size.18` | 18, `type.weightStrong` | Letter and title of a column |
| `type.wordmarkSpacing` | `size.2-4` | 2.4 | Added between two letters of the line below the wordmark; value of the mockup |
| `type.wordmarkNote` | `size.9` | 9 | Line about the firmware in the About window; chosen by the owner on 2026-12-29, not on the mockup |
| `type.wordmarkNoteSpacing` | `size.1` | 1 | Added between two of its letters; the same |
| `type.weightStrong` | `ratio.weightStrong` | 700 | Weight of captions and of titles; section titles and the name of the dial use the regular weight |

- **Dynamic-fit bounds**: a key caption shrinks from `type.caption` to `type.captionMinimum` to fit its cap; no other text does.
  The name of a wave always has the smallest size, since its shape is above it (RQ-GUI-020).
- **Legibility**: 8 units are small, as on the JX-10, and make 6 pixels at 75 %. To be judged on the first real window; the
  full name of the parameter is on the main display (RQ-GUI-009).

### 2.3 Spacing and Layout Grid

- **Base unit**: 4.

| Semantic token | Value | Role |
|---|---|---|
| `space.tight` | 4 | Inside a control |
| `space.default` | 8 | Gap between a column and the strip of commands |
| `space.loose` | 16 | Margin of the window |
| `canvas.width` | 1440 | Logical canvas |
| `canvas.height` | 848 | Logical canvas |
| `canvas.scaleMinimum` | 0.75 | Smallest window |
| `canvas.scaleMaximum` | 2.0 | Largest window |
| `layout.columnWidth` | 656 | Column of a Tone |
| `layout.commandWidth` | 80 | Strip of commands between the columns |
| `layout.headerHeight` | 118 | Wordmark, main display, dial, connection state |
| `layout.toneHeaderHeight` | 52 | Letter, title and name of a Tone, with the space around |
| `layout.rowHeight` | 146 | Row of sections |
| `layout.envelopeRowHeight` | 208 | Row with the envelopes |
| `layout.patchHeight` | 178 | Patch area |
| `layout.patchOffset` | 12 | Space between the groove above the Patch area and its row; value of the mockup |
| `layout.connectionWidth` | 312 | Connection state with its lights and the transport keys; value of the mockup |
| `layout.helpWidth` | 312 | Widest help text, with its frame; chosen for two to five lines, not on the mockup |
| `layout.headerTitleOffset` | 18 | From the top of the window to the line of the title MIDI; value of the mockup |
| `layout.stateOffset` | 38 | From the top of the window to the first line of the connection state; value of the mockup |
| `layout.portLabelInset` | 20 | From the left of the connection state to the captions of its lines; mockup of 2026-12-26 |
| `layout.portNameInset` | 58 | From the left of the connection state to the names of the ports; mockup of 2026-12-26 |
| `layout.wordmarkInset` | 34 | From the left of the window to the wordmark; value of the mockup |
| `layout.wordmarkOffset` | 32 | From the top of the window to the wordmark; value of the mockup |
| `layout.wordmarkLineOffset` | 76 | From the top of the window to the base of the line below the wordmark; value of the mockup |
| `layout.displayInset` | 372 | From the left of the window to the main display; value of the mockup |
| `layout.displayOffset` | 17 | From the top of the window to the main display; value of the mockup |
| `layout.dialInset` | 970 | From the left of the window to the alpha dial; value of the mockup |
| `layout.dialOffset` | 14 | From the top of the window to the alpha dial; value of the mockup |
| `layout.dialNameInset` | 1056 | From the left of the window to the name of the dial; value of the mockup |
| `layout.dialNameOffset` | 21 | From the top of the window to the base of this name; value of the mockup |
| `layout.titleOffset` | 9 | From the top of a row to the line of its titles; value of the mockup |
| `layout.controlOffset` | 33 | From the top of a row to its sliders and keys; value of the mockup |
| `layout.envelopeSpace` | 48 | Added above the controls of the row with the envelopes; value of the mockup |
| `layout.toneTitleInset` | 9 | From the left of a column to its title; value of the mockup |
| `layout.toneTitleOffset` | 13 | From the top of a column to its title; value of the mockup |
| `layout.titleGap` | 15 | Between the title of a column and the start of its line; value of the mockup |
| `layout.nameInset` | 12 | From the name of a Tone to the right of its column; value of the mockup |
| `layout.stepOffset` | 61 | From the top of the strip of commands to the line of the title PATCH, that of the titles of the first row; not on the mockup, accepted by the owner on 2026-12-29 |
| `layout.copyOffset` | 207 | The same to the title COPY, that of the second row; 141 on the mockup, moved to make room for PATCH |
| `layout.copyKeyOffset` | 15 | From this line to the first copy key; value of the mockup |
| `layout.linkOffset` | 353 | The same to the title LINK, that of the third row; 291 on the mockup |
| `layout.envelopeOffset` | 22 | From the top of a row to its envelopes; value of the mockup |
| `layout.envelopeInset` | 2 | From each end of the controls of a section to its envelope; value of the mockup |
| `size.targetMinimum` | 24 | Smallest pointer target |
| `size.controlHeight` | 104 | Slider, or four keys |
| `size.keyPitch` | 26 | Height of one key with its frame |
| `size.lightSpace` | 11 | Light and space on the left of a key |
| `size.sliderWidth` | 29 | Slider cell |
| `size.stepNarrowWidth` | 42 | Column of keys with at most three characters |
| `size.stepWidth` | 58 | Column of keys |
| `size.stepWideWidth` | 78 | Column of keys with long labels (key mode) |
| `size.toggleWidth` | 36 | On/off key, and Patch step key |
| `size.transportWidth` | 66 | Key of the transport, with its light; value of the mockup |
| `size.toggleHeight` | 28 | On/off key with its frame; value of the mockup |
| `size.dialDiameter` | 92 | Alpha dial |
| `size.keyMargin` | 2 | Frame around the cap of a key, and free space on the right of a column of keys; value of the mockup |
| `size.waveWidth` | 24 | Shape of a wave on its key, two periods; this row and the next three were chosen by the owner on mockups |
| `size.waveHeight` | 6 | Height of this shape |
| `size.waveTop` | 3.6 | From the top of the cap to this shape |
| `size.waveName` | 17.4 | From the top of the cap to the baseline of the name, in `type.captionMinimum` |
| `size.portPitch` | 22 | Line of the connection state; mockup of 2026-12-26 |
| `size.lightWidth` | 8 | Light; value of the mockup |
| `size.lightHeight` | 5 | Light; value of the mockup |
| `size.sliderCap` | 17 | Side of the cap of a slider; value of the mockup |
| `size.sliderDot` | 3.5 | Diameter of its dot; value of the mockup |
| `size.sliderEnd` | 11 | From each end of a slider to the middle of its cap at its limit; value of the mockup |
| `size.slotWidth` | 14 | Slot of a slider; value of the mockup |
| `size.railWidth` | 5.6 | Metal bottom of a slot; value of the mockup |
| `size.scaleInset` | 2.5 | What a short line of a scale lacks at its end; value of the mockup |
| `size.dialGroove` | 75 | Diameter of the groove around the disc of the dial; value of the mockup |
| `size.dialDisc` | 71 | Diameter of its disc; value of the mockup |
| `size.dialDimple` | 19 | Diameter of its hollow; value of the mockup |
| `size.dialDimpleAcross` | 14 | From the middle of the dial to its hollow, across; value of the mockup |
| `size.dialDimpleDown` | 17 | The same, down; value of the mockup |
| `size.envelopeHeight` | 42 | Envelope display |
| `size.envelopeMargin` | 7 | Glass above and below the line of an envelope; value of the mockup |
| `size.wordmarkHeight` | 22.8 | Letters of the wordmark; value of the mockup |
| `size.commandKeyWidth` | 54 | Copy key and link key with their frame; value of the mockup |
| `size.copyKeyHeight` | 46 | Patch step key or copy key with its frame; value of the mockup |
| `size.linkKeyHeight` | 40 | Link key with its frame, without its light; value of the mockup |
| `size.toneTitleHeight` | 28 | Height of the title of a column; value of the mockup |

- **Check of the grid**, made on the mockup with the real captions: width 16 + 656 + 8 + 80 + 8 + 656 + 16 = 1440; height
  118 + 52 + 146 + 146 + 208 + 178 = 848. The fullest row of a column takes 603 of 656 units, the Patch row 1275 of 1408;
  the rest is shared between the sections. No caption is cut.
- **Scaling model**: one uniform factor for the whole canvas (RQ-DSN-008). Nothing stays fixed in pixels, except the
  character cells of the display, rounded down to whole pixels (ADR-DSN-001).

### 2.4 Geometry

| Semantic token | Value | Role |
|---|---|---|
| `radius.control` | 1 | Keys, caps, small displays |
| `stroke.border` | 1 | Lines of titles and scales, edges |
| `stroke.scaleCentre` | 2 | Middle line of a scale with a sign |
| `stroke.focus` | 2 | Focus ring |
| `stroke.envelope` | 1.5 | Envelope line |
| `stroke.wave` | 1.1 | Shape of a wave on its key, in the colour of the name |
| `stroke.envelopeGlow` | 3 | Line that gives its glow, once blurred like that of a character; value of the mockup |
| `stroke.envelopeGrid` | 0.7 | Grid of an envelope; value of the mockup |
| `stroke.envelopeDash` | 1.5 | Dash of this grid; value of the mockup |
| `stroke.envelopeDashGap` | 2.5 | Space between two dashes; value of the mockup |
| `stroke.groove` | 1.8 | Dark line of a groove; value of the mockup |
| `stroke.grooveEdge` | 6 | Rounded edge above a groove |

- **Elevation model**: light from the upper left. Keys, caps, dial and main display are raised and cast a short shadow to the
  lower right; slots, grooves and small displays are recessed, without shadow around them.

### 2.5 Iconography and Imagery

- **Style, format**: vector shapes drawn by code, no raster image, so that every scale stays sharp.
- **Shapes**: the wordmark, the arrow of the copy keys, the envelopes and
  the waves of the keys of the waveforms, above their names (RQ-GUI-020).
- **Sourcing policy**: drawn for SuperJX; nothing comes from an existing editor.

### 2.6 Motion and Timing

- **Duration scale**: none. No animation in this version.
- **When not to animate**: a value, a slider or an envelope never moves gradually to its new position, since the user
  could read a wrong value (FTR-MID-001).

### 2.7 Fluorescent display

A cell has fourteen segments and a point, as on the JX-10 (FACT-PHO-057, FACT-PHO-058): the top and bottom bars in one
piece, the middle bar in two halves, four side verticals, two central ones and four diagonals.

Lengths are fractions of the width of the cell; the vertical axis goes from 0 to 4/3. The proportions agree with two
photographs of the JX-10 display (FACT-PHO-010, FACT-PHO-059): 0.64 between the left and right segments for 0.58 to 0.63
measured, 1.02 between the top and bottom ones for about 1.0, a thickness of 0.105 for about 0.11, enlarged by the
overexposure. The slant is the measured one, 0.10 in the middle of the display. A character is about 45 pixels wide on the
larger photograph, so a second decimal is partly a choice.

The point needs no token of its own. Its centre is one `display.segmentStroke` to the right of the lower right corner of
the segments and one below it; its diameter is `display.segmentStroke` plus `display.segmentGap`. This
place and this size are close to those measured on the larger photograph (FACT-PHO-059).

| Semantic token | Value | Role |
|---|---|---|
| `display.cellWidth` | 15 | Cell width in canvas units |
| `display.cellHeight` | 20 | Cell height in canvas units |
| `display.linePitch` | 26 | From one line to the next, main display |
| `display.padding` | 13 | Glass on the left and on the right of the characters, main display and Tone name |
| `display.bevel` | 7 | Width of the bevel of the main display |
| `display.strip` | 16 | Width of each of its two strips |
| `display.glassHeight` | 70 | Glass of the main display |
| `display.nameHeight` | 28 | Display of a Tone name |
| `display.segmentLeft` | 0.18 | Left segments |
| `display.segmentRight` | 0.82 | Right segments |
| `display.segmentTop` | 0.14 | Top segments |
| `display.segmentBottom` | 1.16 | Bottom segments |
| `display.segmentStroke` | 0.105 | Thickness |
| `display.segmentGap` | 0.03 | Shortening at each end, diagonals excepted |
| `display.diagonalSide` | 0.055 | From the axis of the outer vertical to the outer end of a diagonal |
| `display.diagonalBar` | 0.02 | From the axis of the top or bottom bar to this end |
| `display.diagonalCentre` | 0.115 | From the centre of the cell to the inner end of a diagonal |
| `display.slant` | 0.10 | Horizontal shift per unit of height |
| `display.unlit` | 0.06 | Light of the phosphor in an unlit segment |
| `display.unlitVeil` | 0.11 | Strength of `display.unlitSegment` over it |
| `display.glowWidth` | 0.20 | Thickness of the segments that give the glow |
| `display.glowRadius` | 0.113 | Blur of the glow |
| `display.glowLevel` | 0.80 | Strength of the glow |
| `display.hazeWidth` | 0.55 | Thickness of the segments that give the haze |
| `display.hazeRadius` | 0.28 | Blur of the haze |
| `display.hazeLevel` | 0.42 | Strength of the haze |

Lines are centred in the height of their glass. Widths follow: main display 2 x (7 + 16 + 13) + 32 x 15 = 552, Tone name
2 x 13 + 14 x 15 = 236.

Deviations from the JX-10, all intended:
- **Unlit segments**: on a lit JX-10 display they reflect the light of the room, grey or reddish (FACT-PHO-012,
  FACT-PHO-058). SuperJX draws them in a dark blue-grey, always visible (RQ-DSN-007).
- **Digit 0**: it has no slash on the JX-10 (FACT-PHO-009). SuperJX gives it one, to draw it differently from the letter O
  (RQ-GUI-010).
- **Mark below each cell**: its use is not known (FACT-PHO-058). SuperJX does not draw it.
- **Two lines**: the JX-10 has one (RQ-GUI-008).
- **Glow and haze**: chosen by eye by the owner, since the photographs do not allow them to be measured.
- **Diagonals**: the four are the same, while those of the JX-10 differ (FACT-PHO-066).

### 2.8 Materials

| Semantic token | Value | Role |
|---|---|---|
| `material.grain` | 0.10 | Strength of the fine grain of the panel; chosen by the owner on captures of the program |
| `material.stripGrain` | 0.16 | Strength on the strips of the main display |
| `material.sheen` | 0.09 | Light on the top of the panel |
| `material.edgeLight` | 0.13 | Light on the rounded edge above a groove; value of the mockup |
| `material.envelopeGrid` | 0.13 | Strength of the grid of an envelope; value of the mockup |
| `material.edgeShadow` | 0.50 | Shadow of this edge, against the groove; value of the mockup |
| `material.shadow` | 0.32 | Strength of the cast shadows of keys, caps, dial and main display |
| `material.highlight` | 0.50 | Strength of the lit upper edges of the caps |
| `material.lip` | 0.55 | Strength of the lit edge below and on the right of a frame |
| `material.lightGlow` | 0.38 | Strength of the halo of a light |
| `material.dust` | 0.10 | Greatest strength of a speck of dust on the glass of the main display |
| `material.smear` | 0.13 | Greatest strength of a smear on this glass |
| `material.reflection` | 0.028 | Strength of the reflection on the glass of the main display; value of the mockup |

The shadows and edges are lighter than on the photographs, as the owner asked (2026-12-23), and so is the
grain of the panel (2026-12-25); the gradients keep their strength.

- **Panel**: diagonal gradient of the three `surface.panel` tokens, grain, light on the top (FACT-PHO-014).
- **Grooves**: dark line, lit edge below, rounded edge above; they separate the header, the columns and the Patch area.
- **Keys and caps**: diagonal gradient of the three `surface.key` tokens, lit upper edge, dark lower edge (FACT-PHO-017).
- **Main display**: four bevels in different blacks, two strips in the grey of the panel, a recessed glass with a faint
  reflection (FACT-PHO-013).
- **Reflection of the main glass**: slanted band from 0.60 to 0.86 of the width of the glass at its top, 0.48 to 0.74 at its bottom.
- **Texture of the main glass**: specks of dust and a few smears, always the same ones at every scale, below the characters and
  the reflection. The small displays have none.
- **Small displays**: flat glass with a thin dark edge and a thin lit line below. No bevel, no shadow around, no reflection.

## 3. Component Interaction States

| State | Trigger | Visual rule | Notes |
|---|---|---|---|
| Idle | no interaction | Tokens of the component | |
| Hover | pointer over | Upper edge of the cap in `text.primary`; for a display that can be clicked, its whole edge | Marks and envelopes do not react |
| Pressed | button down or dragging | Cap darker (`surface.keyDark`), without its shadow | The display shows the value |
| Focused | keyboard focus | Ring of `stroke.focus` in `text.primary`, outside the control | Visible without a pointer |
| Disabled | function unavailable | Captions in `text.disabled` or `text.disabledKey`, lights off, dot of the slider in `light.off` | The reason is written in the title of the section; the copy keys have none (RQ-GUI-013) |
| Selected | chosen step, link on | Light in `light.on` beside or above the key | Differs by its lightness, not only by its hue |
| Error | failed port | Light in `light.failure`, and the word FAILED | |

## 4. Component Catalogue

A component token refers to the semantic token shown.

### Slider
| Field | Value |
|---|---|
| Anatomy | caption above, slot, scale of eleven lines that go on from one slider to the next, cap with its dot (FACT-PHO-024) |
| States implemented | idle, hover, pressed, focused, disabled |
| Tokens used | `slider.slot` = `surface.groove`; `slider.rail` = `surface.rail`; `slider.cap` = `surface.key`; `slider.scale` = `text.primary`; `slider.caption` = `text.primary`; dot = `slider.dot` |
| Variants | thicker middle line when the values have a sign |
| Behaviour owner | RQ-GUI-003 |

### Step selector
| Field | Value |
|---|---|
| Anatomy | caption above, one key per step, one above the other in a common frame, a light on the left of each |
| States implemented | idle, hover, pressed, focused, selected, disabled |
| Tokens used | `step.cap` = `surface.key`; `step.frame` = `surface.groove`; `step.edge` = `border.control`; `step.light` = `light.on`; caption of a key = accent of its area; for a wave, `size.waveWidth`, `size.waveHeight`, `size.waveTop`, `size.waveName`, `stroke.wave` |
| Variants | one column up to four steps; two columns for five or six; one key with its light above for two steps named Off and On; slider for more than six; keys of a waveform: shape above the name |
| Behaviour owner | RQ-GUI-003, RQ-GUI-020 |

### Section
| Field | Value |
|---|---|
| Anatomy | title in the middle of a thin line, as the groups of keys of the JX-10 (FACT-PHO-016); no frame |
| States implemented | idle, disabled |
| Tokens used | `section.title` = `text.primary`; `section.line` = `text.primary`; for a part of the Patch, `accent.toneA`, `accent.toneB` |
| Variants | with or without an envelope; UPPER [A] and LOWER [B]: title and line in the accent of the Tone |
| Behaviour owner | RQ-GUI-002, RQ-GUI-007, RQ-GUI-013 |

### Envelope display
| Field | Value |
|---|---|
| Anatomy | small flat display, faint grid, line with its glow |
| States implemented | idle, disabled |
| Tokens used | `envelope.fill` = `display.glass`; `envelope.line` = `display.phosphorCore`; `envelope.glow` = `display.phosphor` |
| Variants | none: the same in both Tones |
| Behaviour owner | RQ-GUI-004 |

### Command key
| Field | Value |
|---|---|
| Anatomy | key alone in its frame; light above for the link; a copy reads A, an arrow, B, the arrow pointing left for the copy of B; a step of the Patch has this arrow alone, pointing left for DOWN and right for UP, with its caption above |
| States implemented | idle, hover, pressed, focused, selected (link only), disabled |
| Tokens used | those of the step selector; caption = `accent.transfer` |
| Variants | none |
| Behaviour owner | RQ-GUI-005, RQ-GUI-006, RQ-SYC-008 |

### Alpha dial
| Field | Value |
|---|---|
| Anatomy | black ring, flat disc, round hollow for the finger (FACT-PHO-023) |
| States implemented | idle, hover, pressed, focused, disabled |
| Tokens used | `dial.disc` = `surface.disc`; `dial.ring` = `border.ring`; `dial.dimple` = `surface.dimple` |
| Variants | none |
| Behaviour owner | RQ-GUI-017 |

### Tone title
| Field | Value |
|---|---|
| Anatomy | LOWER [B] or UPPER [A], then a thin line up to the name; no edge, gradient, shadow nor light |
| States implemented | idle |
| Tokens used | `size.toneTitleHeight`, `layout.toneTitleInset`, `layout.toneTitleOffset`, `type.title`, `accent.toneA`, `accent.toneB` |
| Variants | none |
| Behaviour owner | none: it is a mark (RQ-DSN-006, RQ-DSN-014) |

### Fluorescent display
| Field | Value |
|---|---|
| Anatomy | glass, its texture (main display), unlit segments and points, haze, glow, lit segments, lit point of an edited cell; bevelled frame and strips for the main display only; while a name is typed, bar of the cursor at the bottom of a cell, in `display.phosphorCore`, as thick as a segment |
| States implemented | idle, hover (names), focused (name entry), disabled |
| Tokens used | tokens of section 2.7, `display.phosphor`, `display.phosphorCore`, `display.unlitSegment`, `display.glass`, `material.dust`, `material.smear` |
| Variants | main display, raised, of two lines of 32 characters; small flat display: Tone name of one line of 14 characters. The program number is at the right of the first line, on 2 characters for the Patch and 3 for a Tone; under the pointer, a bar at the bottom of its cells, as that of the cursor, says that a click opens its list |
| Behaviour owner | RQ-GUI-008 to RQ-GUI-012, RQ-SYC-001 |

### Connection state
| Field | Value |
|---|---|
| Anatomy | one line for each port, printed on the panel: light, caption, name of the port; control channel at the end of the first line; two keys for the transport |
| States implemented | idle, hover (edge around the lines), error, active (light) |
| Tokens used | `light.open`, `light.off`, `light.failure`, `light.active`, `light.activeCore`, `text.primary`, `type.caption` for IN, OUT and CTRL, `type.label` for the rest, `layout.portLabelInset`, `layout.portNameInset`, `size.portPitch` |
| Variants | two lines in a host, three in the standalone application; FAILED at the end of the line, in place of the channel. The port name alone is cut, by its width, with "…"; it is complete in the menu |
| Behaviour owner | RQ-GUI-012, RQ-GUI-014, RQ-GUI-018, RQ-STA-014 |

### Help text
| Field | Value |
|---|---|
| Anatomy | text on one or more lines in a frame, below the pointer, or above it near the bottom of the window |
| States implemented | shown after one second, hidden |
| Tokens used | `surface.key`, `border.control`, `stroke.border`, `text.primary`, `type.menu`, `space.default` around the text, `size.targetMinimum` from the pointer, `layout.helpWidth` |
| Variants | none; scaled with the canvas |
| Behaviour owner | RQ-GUI-024 |

### Settings window
| Field | Value |
|---|---|
| Anatomy | rows of a label and a list; table of one row per parameter, with its name and its controller; line of the refusal; keys that clear the table, cancel and accept |
| States implemented | idle, hover, pressed, focused, selected (row of the table), disabled, error (refusal) |
| Tokens used | `surface.panel`, `surface.key`, `surface.keyLight`, `surface.groove`, `border.control`, `text.primary`, `text.disabled`, `type.menu`, `size.targetMinimum`, `surface.keyEdge`, `space.tight`, `space.default`, `space.loose`, `size.controlHeight` for the width of a key, `layout.columnWidth` for the width and the height; a refusal has `text.primary` and the light `light.failure` |
| Variants | none; standalone application only. Not scaled with the canvas, like the menu bar |
| Behaviour owner | RQ-STA-009, RQ-STA-013 |

### About window
| Field | Value |
|---|---|
| Anatomy | About: wordmark with the line below it, then the line about the firmware; version, copyright, address, key "Dependencies...", line, licence notice, address. Dependencies: headings, line, scrolled rows of four columns; or one message |
| States implemented | idle, hover, pressed, focused (addresses and key) |
| Tokens used | `surface.panelDark` for the background, where the addresses have the contrast of a text, `surface.key`, `border.control`, `text.primary`, `text.disabled` for the headings, `accent.toneB` for the addresses, `stroke.focus` for the line below an address pointed at or focused, the tokens of the component "Wordmark", `type.wordmarkNote`, `type.wordmarkNoteSpacing`, `type.menu`, `size.targetMinimum`, `size.controlHeight` for the width of the key, `space.tight`, `space.default`, `space.loose`, `stroke.border`, `layout.columnWidth` for the width |
| Variants | none; the same in a host and in the standalone application. Not scaled with the canvas, like the settings window |
| Behaviour owner | RQ-GUI-022, RQ-GUI-023 |

### Wordmark
| Field | Value |
|---|---|
| Anatomy | SUPER JX in wide letters, R and J clearly apart; below, ROLAND SUPER JX-10 EDITOR. Every stroke ends at a right angle and turns with the same rounded corner: the leg of the R goes straight down, and the lower bar of the J ends with a straight cut. Deviation from the mockup, whose R and J ended with a slanted cut; the owner chose this J as the closest to the JX-10 (2026-12-28) |
| States implemented | idle |
| Tokens used | `text.primary`, `type.label`, `type.weightStrong`, `type.wordmarkSpacing`, `size.wordmarkHeight` |
| Variants | none |
| Behaviour owner | none: RQ-DSN-013 |

## 5. Layout Patterns

- **Twin columns**: Tone B on the left, Tone A on the right, built by the same code from the same description; the strip
  between them holds the commands that concern both.
- **Row of sections**: the sections of a row share the free width in proportion to their content, so that the row always
  fills its column.
- **Control cell**: caption above a control of `size.controlHeight`, as on the JX-10; captions of a row are aligned.

| Row | Sections, from left to right |
|---|---|
| Header | wordmark; main display; alpha dial; connection state |
| Tone 1 | DCO-1, DCO-2, DCO MOD |
| Tone 2 | MIXER, VCF, VCA |
| Tone 3 | LFO, ENV-1, ENV-2, CHORUS |
| Patch | KEYS, LOWER [B], UPPER [A], PERFORMANCE, CHASE PLAY |

## 6. Accessibility and Ergonomics

- **Contrast** (RQ-DSN-011), computed on the values of section 2.1:

| Foreground | Background | Minimum | Computed |
|---|---|---|---|
| `text.primary` | `surface.panelLight` / `surface.panel` / `surface.panelDark` | 4.5 | 4.6 / 5.5 / 7.0 |
| `accent.toneA` / `accent.toneB` / `accent.patch` / `accent.transfer` | `surface.key` | 4.5 | 6.7 / 6.8 / 10.4 / 5.4 |
| `accent.toneA` | `surface.panel` | 3 | 3.6 |
| `accent.toneB` | `surface.panelLight` / `surface.panel` | 3 | 3.0 / 3.6 |
| `accent.toneB` | `surface.panelDark` | 4.5 | 4.6 |
| `display.phosphorCore` | `display.glass` | 4.5 | 15.4 |
| `border.control` | `surface.panelLight` / `surface.panel` / `surface.groove` | 3 | 3.1 / 3.7 / 10.9 |
| `text.disabled` | `surface.panelLight` / `surface.panel` | 3 | 3.1 / 3.7 |
| `text.disabledKey` | `surface.key` | 3 | 4.7 |
| `slider.dot` | `surface.key` | 3 | 4.1 |

  Captions of keys are measured on the middle of the gradient, where they are printed. The title UPPER [A] is on the right, where the
  metal is close to `surface.panel`. Accents that share a value with
  another one are not repeated.
  An unlit segment has 1.3:1 on the glass and 11:1 with a lit one: just visible, and never read as a character.
- **Minimum hit target size**: `size.targetMinimum` (RQ-DSN-012).
- **Resizability**: RQ-DSN-008.
- **Never colour alone**: a Tone has its letter; a chosen step has its light, much lighter than the others; an unavailable
  section has its reason in words; a port has a text (its name, No input, No output or No controller, FAILED) besides its light; its activity is only told by the light, much lighter then.

## 7. Framework Binding

### 7.1 Token module

`data/design-tokens.json` gives the generated header `design/Tokens.hpp`, included like those of the other layers, namespace `superjx::design`, without any
JUCE type (ADR-DSN-001). Transliteration: the words separated by dots are joined in camel case, so that
`surface.keyLight` becomes `surfaceKeyLight`.

### 7.2 Rendering integration

One `LookAndFeel` class draws the standard controls and their states, the dial included; the panel is drawn once for each size
and kept as an image; the display, the envelope and the sections are
components of their own that read the same constants. One function converts a colour constant to `juce::Colour`.

### 7.3 State-to-code mapping

Hover: `isMouseOver()`. Pressed: `isMouseButtonDown()`. Focused: `hasKeyboardFocus (true)`. Disabled: `isEnabled()`.
Selected: value of the parameter. Error: state of the port.

### 7.4 Prototyping and mockup sync

`docs/mockup/build_window_mockup.py` writes the reference mockup. It reads its colours, and the sizes and strengths it shares with
the window, from `data/design-tokens.json`. Any other mockup is not kept in the repository.

The mockup follows the window (owner, 2026-12-25): a change of the look of one is made in the other by the same task. Its sound,
its names and its ports are examples. Only these differences stay:

- the menu bar is not drawn: it belongs to the standalone program;
- the displays of the window have whole pixels (RQ-DSN-008), so that their text is a little narrower at some sizes.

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
- An imitation of the PG-800 or of an existing editor; the Roland logo; the keyboard and the performance controls of the JX-10.
- The library window (specification 4.5): it will use these tokens, but its components are not in the catalogue yet.

---

## Appendix: Good and Bad Examples

| Bad | Good | Why |
|---|---|---|
| `g.setColour (juce::Colour (0xffece9e0));` | `g.setColour (toJuce (design::sectionTitle));` | Raw value (section 0, rule 1) |
| `accent.toneA` used to signal a warning | `light.failure` with the word FAILED | A colour of identity is not a status |
| `if (! enabled) g.setOpacity (0.4f);` in one control | Disabled rule of the `LookAndFeel` | Shared state decided again (section 3) |
| `"slider.slot": { "ref": "colour.black.950" }` | `"slider.slot": { "ref": "surface.groove" }` | Tier skipped: the build refuses it (RQ-DSN-004) |
| Glow radius of 2 pixels | `display.glowRadius` multiplied by the cell width | The glow would shrink when the window grows (RQ-DSN-007) |
