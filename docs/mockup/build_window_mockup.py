"""Realistic mockup of the editor window, as one SVG file (RQ-GUI-001 to RQ-GUI-013, RQ-GUI-017, RQ-DSN-006, RQ-DSN-007, RQ-DSN-013, RQ-DSN-014).

Controls, captions and steps come from data/jx10-vecoven3.json (RQ-PRM-001). Materials are redrawn from the photographs of
the JX-10 (FACT-PHO-009 to FACT-PHO-024); no image is copied. Run from the root: python docs/mockup/build_window_mockup.py
"""
import json
import re
from html import escape
from math import copysign, floor, hypot
from pathlib import Path
from random import Random

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).with_name("superjx-window-v2.svg")
# Segments of each character, by D. Madison, MIT licence, with the differences of the JX-10 (DEC-DSN-008)
SHAPES = (ROOT / "src/plugin/ui/SegmentShapes.cpp").read_text(encoding="utf-8")

WAVE_SOURCE = (ROOT / "src/plugin/ui/WaveShapes.cpp").read_text(encoding="utf-8")

# Values of the design tokens, by name of the semantic tier (RQ-DSN-001, RQ-DSN-002)
FILE = json.loads((ROOT / "data/design-tokens.json").read_text(encoding="utf-8"))
TOKENS = {name: FILE["global"][token["ref"]]["value"] for name, token in FILE["semantic"].items()}
SHADOW, HIGHLIGHT, LIP, HALO, GRAIN, STRIP_GRAIN, SHEEN = (
    TOKENS["material." + n] for n in ("shadow", "highlight", "lip", "lightGlow", "grain", "stripGrain", "sheen"))
W, H = TOKENS["canvas.width"], TOKENS["canvas.height"]
INK, ORANGE, BLUE, RED = "$text.primary$", "$accent.toneA$", "$accent.toneB$", "$accent.transfer$"
TITLE = TOKENS["type.label"]
PATCH_INK, FUNCTION = "$accent.patch$", "$accent.function$"
PARTS = {"PART A": ORANGE, "PART B": BLUE}  # Parts of the Patch, in the colour of their Tone (RQ-DSN-006)
PART_PLATE = TOKENS["size.partPlate"]
SLIDER, WIDE, NARROW, KEYMODE, SWITCH = (
    TOKENS["size." + n] for n in ("sliderWidth", "stepWidth", "stepNarrowWidth", "stepWideWidth", "toggleWidth"))
LED_SPACE, PITCH, CONTROL = (TOKENS["size." + n] for n in ("lightSpace", "keyPitch", "controlHeight"))
BEVEL, STRIP, PADDING, GLASS_HEIGHT = (TOKENS["display." + n] for n in ("bevel", "strip", "padding", "glassHeight"))
CELL, LINE_PITCH, NAME_HEIGHT = (TOKENS["display." + n] for n in ("cellWidth", "linePitch", "nameHeight"))
PORT_LABEL, PORT_NAME, PORT_TOP = (TOKENS["layout." + n] for n in ("portLabelInset", "portNameInset", "stateOffset"))
GROOVE, EDGE_LIGHT, EDGE_SHADOW = TOKENS["stroke.groove"], TOKENS["material.edgeLight"], TOKENS["material.edgeShadow"]
GROOVE_EDGE, COLUMN = TOKENS["stroke.grooveEdge"], TOKENS["layout.columnWidth"]
ROW, ENVELOPE_LINE = TOKENS["layout.rowHeight"], TOKENS["stroke.envelope"]
FIRST_ROW = TOKENS["layout.headerHeight"] + TOKENS["layout.toneHeaderHeight"]
out = []


def add(text):
    """Append one piece of the drawing (RQ-DSN-013)."""
    out.append(text)


# Advances of these characters in the typeface of the window, Arimo, by weight, in thousandths of the size (RQ-DSN-009)
CHARACTERS = " +-0123456789:'ABCDEFGHIJKLMNOPQRSTUVWXYZ"
ADVANCES = {weight: dict(zip(CHARACTERS, map(int, line.split()), strict=True)) for weight, line in {400: """
    278 584 332 556 556 556 556 556 556 556 556 556 556 277 191 667 667 723 722 667 611 778 722 277
    500 667 556 833 722 778 667 778 723 667 610 721 667 944 667 667 611""", 700: """
    278 584 333 556 556 556 556 556 556 556 556 556 556 333 238 722 722 722 722 667 611 778 722 277
    556 722 611 833 722 778 667 778 723 667 611 722 667 944 667 667 611"""}.items()}


def width_of(value, size, weight=700):
    """Width of a text without added spacing, as the window measures it (RQ-DSN-009)."""
    return sum(ADVANCES[weight][c] for c in value) * size / 1000


def text(x, y, value, size=8.5, fill=INK, anchor="middle", weight=700, spacing=.2, extra=""):
    """One text, in off-white capitals unless told otherwise (RQ-DSN-009)."""
    add(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" fill="{fill}" text-anchor="{anchor}" '
        f'font-weight="{weight}" letter-spacing="{spacing}"{extra}>{escape(value)}</text>')


# ---------------------------------------------------------------- fluorescent display (FACT-PHO-010, RQ-DSN-007)
HEX = r"0x([0-9A-Fa-f]{1,4})"
CHARACTER = r"'(\\['\"\\]|[^'\\])'"


def entries(name, pattern, source=SHAPES):
    """Entries of an array of the C++ code, comments left out; refuses an array with anything else (DEC-DSN-008)."""
    code = re.sub(r"//[^\n]*|/\*.*?\*/", "", source, flags=re.S)
    block = re.search(rf"\b{name}\s*\{{(.*?)\}};", code, re.S)
    if not block or not re.fullmatch(rf"\s*{pattern}(?:\s*,\s*{pattern})*\s*,?\s*", block[1]):
        raise ValueError(f"the array {name} of the C++ code cannot be read")
    return re.findall(pattern, block[1])


NUMBER = r"([0-9.]+)F"
WAVES = {name.upper(): [(float(x), float(y)) for x, y in entries(name, rf"PlotPoint\{{{NUMBER}, {NUMBER}\}}", WAVE_SOURCE)]
         for name in ("noise", "saw", "pulse", "square", "triangle", "random")}  # corners, y going up (RQ-GUI-020)
WAVE_WIDTH, WAVE_HEIGHT, WAVE_TOP, WAVE_NAME = (TOKENS["size.wave" + n] for n in ("Width", "Height", "Top", "Name"))

MASKS = {chr(32 + i): int(m, 16) for i, m in enumerate(entries("segmentMasks", HEX))}
if len(MASKS) != 95:
    raise ValueError(f"SegmentShapes.cpp: {len(MASKS)} masks instead of 95")
MASKS.update((c[-1], int(m, 16)) for c, m in entries(
    "differences", rf"Difference\s*\{{\s*{CHARACTER}\s*,\s*{HEX}\s*\}}"))
for drawn_apart in ":x":  # the code does not take their shapes from the table; the mockup has no text with them
    del MASKS[drawn_apart]
L, R, T, B, GAP, SLANT, STROKE, UNLIT, VEIL = (TOKENS["display." + n] for n in (
    "segmentLeft", "segmentRight", "segmentTop", "segmentBottom", "segmentGap", "slant", "segmentStroke", "unlit", "unlitVeil"))
SIDE, BAR, CENTRE = (TOKENS["display.diagonal" + n] for n in ("Side", "Bar", "Centre"))
LIGHTS = [tuple(TOKENS[f"display.{layer}{n}"] for n in ("Width", "Radius", "Level")) for layer in ("haze", "glow")]
DUST, SMEAR = TOKENS["material.dust"], TOKENS["material.smear"]
C, M = (L + R) / 2, (T + B) / 2
SEGMENTS = [(L, T, R, T), (R, T, R, M), (R, M, R, B), (L, B, R, B), (L, M, L, B), (L, T, L, M), (L, M, C, M), (C, M, R, M),
            (L, T, C, M), (C, T, C, M), (R, T, C, M), (L, B, C, M), (C, M, C, B), (R, B, C, M)]
POINT = 1 << len(SEGMENTS)
WHOLE_CELL = 2 * POINT - 1


def segment_path(mask, x, y, cell):
    """Path of the segments and of the point of a mask in one cell (RQ-DSN-007)."""
    parts = []
    for bit, (x0, y0, x1, y1) in enumerate(SEGMENTS):
        if mask >> bit & 1:
            diagonal = x0 != x1 and y0 != y1
            if diagonal:  # it leaves the corner and stops before the centre (FACT-PHO-066)
                x0, y0 = x0 + copysign(SIDE, x1 - x0), y0 + copysign(BAR, y1 - y0)
            length = hypot(x1 - x0, y1 - y0)
            start, end = (0, CENTRE) if diagonal else (GAP, GAP)
            ends = [(x0 + (x1 - x0) * start / length, y0 + (y1 - y0) * start / length),
                    (x1 - (x1 - x0) * end / length, y1 - (y1 - y0) * end / length)]
            (a, b), (c, d) = [(x + (px + SLANT * (M - py)) * cell, y + py * cell) for px, py in ends]
            parts.append(f"M{a:.2f} {b:.2f}L{c:.2f} {d:.2f}")
    if mask & POINT:  # circle as wide as the gap: with the thickness of the stroke, a disc
        a, b, r = x + (R + STROKE + SLANT * (M - B - STROKE)) * cell, y + (B + STROKE) * cell, GAP * cell / 2
        parts.append(f"M{a - r:.2f} {b:.2f}a{r:.3f} {r:.3f} 0 1 0 {2 * r:.3f} 0a{r:.3f} {r:.3f} 0 1 0 {-2 * r:.3f} 0")
    return "".join(parts)


def vfd(x, y, value, count, cell):
    """One line of characters: unlit cells, haze, glow, lit segments (RQ-DSN-007)."""
    unlit = "".join(segment_path(WHOLE_CELL, x + i * cell, y, cell) for i in range(count))
    lit = "".join(segment_path(MASKS[c], x + i * cell, y, cell) for i, c in enumerate(value[:count]))
    width = f'stroke-width="{STROKE * cell:.2f}"'
    add(f'<g fill="none" aria-label="{escape(value.strip())}">'
        f'<path d="{unlit}" stroke="$display.phosphor$" stroke-opacity="{UNLIT}" {width}/>'
        f'<path d="{unlit}" stroke="$display.unlitSegment$" stroke-opacity="{VEIL}" {width}/>')
    for index, (thickness, radius, level) in enumerate(LIGHTS):
        name = f"light-{index}-{x}-{y}".replace(".", "-")  # one for each line: its zone is that of the line
        add(f'<filter id="{name}" filterUnits="userSpaceOnUse" x="{x - cell}" y="{y - cell}" width="{(count + 2) * cell}" height="{4 * cell}">'
            f'<feGaussianBlur stdDeviation="{radius * cell:.3f}"/></filter>'
            f'<path d="{lit}" stroke="$display.phosphor$" opacity="{level}" stroke-width="{thickness * cell:.2f}" filter="url(#{name})"/>')
    add(f'<path d="{lit}" stroke="$display.phosphorCore$" {width}/></g>')


def texture(x, y, w, h):
    """Dust and smears of the main glass, always the same; not at the places of the code (RQ-DSN-013)."""
    random = Random(10)
    add(f'<svg x="{x}" y="{y}" width="{w}" height="{h}" fill="$text.primary$"><g opacity="{SMEAR}" filter="url(#soft)">')
    for _ in range(7):
        a, b, half = random.uniform(0, w), random.uniform(0, h), random.uniform(15, 45)
        add(f'<ellipse cx="{a:.1f}" cy="{b:.1f}" rx="{half:.1f}" ry="2.5" opacity="{random.random():.2f}" '
            f'transform="rotate({random.uniform(-20, 20):.1f} {a:.1f} {b:.1f})"/>')
    add("</g>")
    for _ in range(260):
        add(f'<circle cx="{random.uniform(0, w):.1f}" cy="{random.uniform(0, h):.1f}" r="{random.uniform(.25, .6):.2f}" '
            f'opacity="{random.random() * random.random() * DUST:.3f}"/>')
    add("</svg>")


def glass(x, y, w, h):
    """Recessed glass of the main display, with its reflection (RQ-DSN-013)."""
    add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="url(#glass)"/>'
        f'<rect x="{x}" y="{y}" width="{w}" height="5" fill="url(#glassShade)"/>')
    texture(x, y, w, h)
    add(        f'<path d="M{x + w * .60} {y}H{x + w * .86}L{x + w * .74} {y + h}H{x + w * .48}Z" fill="$text.primary$" opacity=".028"/>')


def bezel(x, y, w, h, bevel, strip=0):
    """Raised frame with bevelled edges and, on the main display, two strips of panel grey (RQ-DSN-013, FACT-PHO-013)."""
    x2, y2, b = x + w, y + h, bevel
    add(f'<rect x="{x - 1}" y="{y + 1}" width="{w + 4}" height="{h + 5}" rx="2" fill="$surface.groove$" opacity="{SHADOW}" filter="url(#soft)"/>'
        f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="1.5" fill="$surface.bezelBottom$"/>'
        f'<path d="M{x} {y}H{x2}L{x2 - b} {y + b}H{x + b}Z" fill="$surface.bezelTop$"/>'
        f'<path d="M{x} {y}L{x + b} {y + b}V{y2 - b}L{x} {y2}Z" fill="$surface.bezelSide$"/>'
        f'<path d="M{x2} {y}L{x2 - b} {y + b}V{y2 - b}L{x2} {y2}Z" fill="$surface.bezelBottom$"/>'
        f'<path d="M{x} {y2}H{x2}L{x2 - b} {y2 - b}H{x + b}Z" fill="$surface.bezelBottom$"/>'
        f'<path d="M{x + 1} {y + .5}H{x2 - 1}" stroke="$border.highlight$" stroke-width=".8" opacity="{HIGHLIGHT}"/>')
    if strip:
        for left in (x + b, x2 - b - strip):
            add(f'<rect x="{left}" y="{y + b}" width="{strip}" height="{h - 2 * b}" fill="url(#strip)"/>'
                f'<rect x="{left}" y="{y + b}" width="{strip}" height="{h - 2 * b}" filter="url(#grain)" opacity="{STRIP_GRAIN}"/>')
    glass(x + b + strip, y + b, w - 2 * (b + strip), h - 2 * b)
    add(f'<path d="M{x + b} {y2 - b + .4}H{x2 - b}" stroke="$border.control$" stroke-width=".9" opacity=".75"/>')


def window(x, y, w, h):
    """Small display: a flat glass in the panel, without relief, so that the main display stays the only one raised (RQ-DSN-013)."""
    add(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="1.5" fill="$surface.groove$"/>'
        f'<rect x="{x + 1:.1f}" y="{y + 1:.1f}" width="{w - 2:.1f}" height="{h - 2:.1f}" rx="1" fill="url(#glass)"/>'
        f'<path d="M{x + 1:.1f} {y + h + .5:.1f}H{x + w - 1:.1f}" stroke="$border.control$" stroke-width=".7" opacity=".5"/>')


# ---------------------------------------------------------------- panel parts
def plate(x, y, size, letter, colour):
    """Flat plate with the letter of a Tone: a mark, not a key, so without edge, gradient nor shadow (RQ-DSN-006, RQ-DSN-014)."""
    add(f'<rect x="{x}" y="{y}" width="{size}" height="{size}" rx="1" fill="$surface.plate$"/>')
    text(x + size / 2, y + size / 2 + 6.4, letter, 18, colour, spacing=0)


def groove(y):
    """Horizontal groove with a rounded edge (RQ-DSN-013, FACT-PHO-014)."""
    add(f'<rect x="0" y="{y - GROOVE_EDGE}" width="{W}" height="{GROOVE_EDGE}" fill="url(#edge)"/>'
        f'<rect x="0" y="{y}" width="{W}" height="{GROOVE}" fill="$surface.groove$"/>'
        f'<rect x="0" y="{y + GROOVE}" width="{W}" height="1.3" fill="$border.control$" opacity=".5"/>')


def seam(x, y0, y1):
    """Vertical groove between two parts of the panel (RQ-DSN-013)."""
    add(f'<path d="M{x} {y0}V{y1}" stroke="$surface.groove$" stroke-width="1.6"/>'
        f'<path d="M{x + 1.4} {y0}V{y1}" stroke="$border.control$" stroke-width=".9" opacity=".35"/>')


def title(x, w, y, value):
    """Name in the middle of a thin line (RQ-GUI-002, FACT-PHO-016)."""
    half = width_of(value, TITLE, 400) / 2 + TOKENS["space.default"] / 2
    middle = x + w / 2
    if w / 2 > half + 3:
        add(f'<path d="M{x:.1f} {y}H{middle - half:.1f}M{middle + half:.1f} {y}H{x + w:.1f}" stroke="{INK}" stroke-width="1"/>')
    text(middle, y + 3.6, value, TITLE, spacing=0, weight=400)


def part_title(x, w, y, word, letter, colour):
    """Title of a part of the Patch: line and letter in the colour of its Tone, the letter on a flat plate (RQ-DSN-006, RQ-DSN-014)."""
    width = width_of(word, TITLE, 400) + 1
    left = x + (w - width - 4 - PART_PLATE) / 2
    right = left + width + 4 + PART_PLATE
    add(f'<path d="M{x:.1f} {y}H{left - 4:.1f}M{right + 4:.1f} {y}H{x + w:.1f}" stroke="{colour}" stroke-width="1"/>')
    text(left, y + 3.6, word, TITLE, anchor="start", spacing=0, weight=400)
    add(f'<rect x="{right - PART_PLATE:.1f}" y="{y - PART_PLATE / 2}" width="{PART_PLATE}" height="{PART_PLATE}" rx="1" fill="$surface.plate$"/>')
    text(right - PART_PLATE / 2, y + 3.6, letter, 10, colour, spacing=0, weight=400)


def led(x, y, lit, colour="red"):
    """Light of a key or of a port, off or lit (RQ-DSN-005, FACT-PHO-019)."""
    add(f'<use href="#led" x="{x:.1f}" y="{y:.1f}"/>')
    if lit:
        add(f'<use href="#led-{colour}" x="{x:.1f}" y="{y:.1f}"/>')


def frame(x, y, w, h):
    """Common black frame of neighbouring keys (RQ-DSN-013, FACT-PHO-017)."""
    add(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="1.2" fill="$surface.groove$"/>'
        f'<path d="M{x + .5:.1f} {y + h + .6:.1f}H{x + w:.1f}M{x + w + .5:.1f} {y + 1:.1f}V{y + h + .6:.1f}" stroke="$border.control$" stroke-width=".8" opacity="{LIP}"/>')


def wave(middle, y, value, colour):
    """Shape of a wave above its name, on a cap whose top is at y (RQ-GUI-020)."""
    left, bottom = middle - WAVE_WIDTH / 2, y + WAVE_TOP + WAVE_HEIGHT
    line = "L".join(f"{left + a * WAVE_WIDTH:.2f} {bottom - b * WAVE_HEIGHT:.2f}" for a, b in WAVES[value])
    add(f'<path d="M{line}" fill="none" stroke="{colour}" stroke-width="{TOKENS["stroke.wave"]}"/>')
    text(middle, y + WAVE_NAME, value, TOKENS["type.captionMinimum"], colour, spacing=0)


def cap(x, y, w, h, value, colour, size=8, is_wave=False):
    """Key cap with bevelled edges and a printed caption (RQ-DSN-013, FACT-PHO-017)."""
    add(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" rx="1" fill="$surface.keyEdge$"/>'
        f'<rect x="{x + 1:.1f}" y="{y + .8:.1f}" width="{w - 2.4:.1f}" height="{h - 3:.1f}" rx=".8" fill="url(#cap)"/>'
        f'<path d="M{x + 1.4:.1f} {y + 1:.1f}H{x + w - 1.8:.1f}" stroke="$border.highlight$" stroke-width=".7" opacity="{HIGHLIGHT}"/>'
        f'<path d="M{x + 1.2:.1f} {y + 1.4:.1f}V{y + h - 2.6:.1f}" stroke="$border.highlight$" stroke-width=".5" opacity=".4"/>')
    if is_wave:
        wave(x + w / 2, y, value, colour)
        return
    size = min(size, size * (w - 2) / width_of(value, size))
    text(x + w / 2, y + h / 2 + size * .33, value, round(size, 2), colour, spacing=0)


def buttons(x, y, w, labels, chosen, colour, columns=1, is_waveform=False):
    """Column of keys in one frame, with a light on the left of each (RQ-GUI-003, FACT-PHO-019)."""
    rows = -(-len(labels) // columns)
    width = w / columns
    for column in range(columns):
        part = labels[column * rows:(column + 1) * rows]
        left = x + column * width + LED_SPACE
        inner = width - LED_SPACE - 2
        frame(left, y, inner, len(part) * PITCH)
        for row, label in enumerate(part):
            index = column * rows + row
            led(left - 9, y + row * PITCH + PITCH / 2 - 2.6, index == chosen)
            cap(left + 2, y + row * PITCH + 2, inner - 4, PITCH - 4, label.upper(), colour,
                is_wave=is_waveform and label.upper() in WAVES)


def scale(x, count, y, centred):
    """Lines that go on from one slider to the next (RQ-GUI-003, FACT-PHO-024)."""
    x0, x1 = x + 1, x + count * SLIDER - 1
    top, step = y + 11, (CONTROL - 22) / 10
    lines = "".join(f"M{x0 + (0 if i % 5 == 0 else 2.5):.1f} {top + i * step:.1f}H{x1 - (0 if i % 5 == 0 else 2.5):.1f}" for i in range(11))
    add(f'<path d="{lines}" stroke="{INK}" stroke-width=".85" opacity=".85"/>')
    for index in centred:
        add(f'<path d="M{x + index * SLIDER + 1:.1f} {top + 5 * step:.1f}h{SLIDER - 2}" stroke="{INK}" stroke-width="2"/>')


def slider(x, y, value):
    """Slot and cap of one slider (RQ-GUI-003, FACT-PHO-024)."""
    middle = x + SLIDER / 2
    add(f'<use href="#slot" x="{middle:.1f}" y="{y}"/>'
        f'<use href="#knob" x="{middle:.1f}" y="{y + 11 + (1 - value) * (CONTROL - 22):.1f}"/>')


def envelope(x, y, w, h, values):
    """Envelope in a small display (RQ-GUI-004)."""
    attack, decay, sustain, release = values
    window(x + 2, y + 2, w - 4, h - 4)
    left, right, top, bottom = x + 10, x + w - 10, y + 9, y + h - 9
    unit = (right - left) / 4
    level = bottom - sustain * (bottom - top)
    a, d = left + attack * unit, left + attack * unit + decay * unit
    s, r = right - unit, right - unit + release * unit
    grid = "".join(f"M{left + i * unit:.1f} {top}V{bottom}" for i in range(5)) + f"M{left} {bottom}H{right}"
    line = f"M{left} {bottom}L{a:.1f} {top}L{d:.1f} {level:.1f}H{s:.1f}L{r:.1f} {bottom}"
    add(f'<path d="{grid}" stroke="$display.phosphor$" stroke-width=".7" opacity=".13" stroke-dasharray="1.5 2.5"/>'
        f'<g fill="none" stroke-linejoin="round" stroke-linecap="round"><path d="{line}" stroke="$display.phosphor$" stroke-width="3" opacity="{LIGHTS[1][2]}" filter="url(#glow)"/>'
        f'<path d="{line}" stroke="$display.phosphorCore$" stroke-width="{ENVELOPE_LINE}"/></g>')


# ---------------------------------------------------------------- controls from the descriptions (RQ-GUI-003)
DATA = json.loads((ROOT / "data/jx10-vecoven3.json").read_text(encoding="utf-8"))["parameters"]
MAX_STEPS = 6


def is_slider(p):
    """True for a range or for more steps than a selector shows (RQ-GUI-003)."""
    return p["kind"] == "range" or len(p["steps"]) > MAX_STEPS


def is_signed(p):
    """True when the displayed values go below zero: the middle line of the scale is then thicker (RQ-GUI-003)."""
    if p["kind"] == "range":
        return isinstance(p.get("display"), dict) and p["display"]["from"] < 0
    return any(s["label"].startswith("-") for s in p["steps"])


def controls_of(section, level):
    """Controls of a section; key mode and bend range join their two parameters (RQ-GUI-007)."""
    found, extra = [], {}
    for p in (p for p in DATA if p["section"] == section and p["level"] == level):
        if p["id"].endswith("Extension"):
            extra[p["id"].removesuffix("Extension")] = [s["label"] for s in p["steps"][1:]]
        else:
            found.append({"id": p["id"], "caption": p["caption"], "slider": is_slider(p),
                          "centred": is_signed(p),
                          "steps": [] if is_slider(p) else [s["label"] for s in p["steps"]]})
    for control in found:
        control["steps"] += extra.get(control["id"], [])
        control["switch"] = control["steps"] == ["Off", "On"]
        longest = max(map(len, control["steps"]), default=0)
        columns = 2 if len(control["steps"]) > 4 else 1
        width = NARROW if longest <= 3 else KEYMODE if longest > 9 else WIDE
        control |= {"columns": columns, "width": SLIDER if control["slider"] else SWITCH if control["switch"] else width * columns}
    return found


def order(section, controls):
    """Sliders of a section side by side, as on the panel, without changing the order inside each kind (RQ-GUI-002)."""
    if section in ("PERFORMANCE", "CHASE PLAY", "KEYS"):
        return sorted(controls, key=lambda c: (c["switch"], c["slider"]))
    return sorted(controls, key=lambda c: c["switch"])


def draw_controls(x, y, controls, values, colour):
    """Controls of a section, from left to right (RQ-GUI-003)."""
    run = []

    def flush():  # one scale for sliders side by side (RQ-GUI-003)
        if run:
            scale(run[0][0], len(run), y, [i for i, (_, c) in enumerate(run) if c["centred"]])
            for left, control in run:
                slider(left, y, values.get(control["id"], .5))
            run.clear()
    for control in controls:
        width = control["width"]
        if control["slider"]:
            text(x + width / 2, y - 5, control["caption"], 8, weight=700, spacing=0)
            run.append((x, control))
        else:
            flush()
            chosen = values.get(control["id"], 0)
            if control["switch"]:
                led(x + width / 2 - 4, y - 9, chosen)
                frame(x + 1, y, width - 2, 28)
                cap(x + 3, y + 2, width - 6, 24, control["caption"], colour)
            else:
                caption_x = x + (width + LED_SPACE - 2) / 2
                text(caption_x, y - 5, control["caption"], 8, weight=700, spacing=0)
                buttons(x, y, width, control["steps"], chosen, colour, control["columns"], control["id"].endswith(".waveform"))
        x += width
    flush()


def row(x, w, y, sections, level, values, colours, taller=0, envelopes=None):
    """Sections of a row, the free width shared between them (RQ-GUI-002)."""
    content = [(name, order(name, controls_of(name, level))) for name in sections]
    widths = [sum(c["width"] for c in controls) for _, controls in content]
    gap = (w - sum(widths)) / len(widths)
    free = x + gap / 2
    over = floor(gap * .22 + .5)
    for (name, controls), width in zip(content, widths):
        left = floor(free + .5)  # whole units, a half one going up, as in the window (RQ-DSN-008)
        if name in PARTS:
            part_title(left - over, width + 2 * over, y + 9, *name.split(), PARTS[name])
        else:
            title(left - over, width + 2 * over, y + 9, name)
        if envelopes and name in envelopes:
            envelope(left, y + 20, width, 46, envelopes[name])
        draw_controls(left, y + 33 + taller, controls, values, colours.get(name, colours[""]))
        free += width + gap


def t(**kw):
    """Tone values by short name (RQ-GUI-001)."""
    return {"tone." + k.replace("__", "."): v for k, v in kw.items()}


TONE_A = t(dco1__range=1, dco1__waveform=3, dco1__tune=.5, dco1__lfoDepth=.08, dco1__envDepth=0, dco2__range=1, dco2__waveform=3,
           dco2__crossMod=0, dco2__tune=.5, dco2__fineTune=.56, dco2__lfoDepth=.08, dco2__envDepth=0, dco__dynamics=0, dco__envMode=1,
           mixer__dco1Level=1, mixer__dco2Level=.86, mixer__envDepth=0, mixer__dynamics=0, mixer__envMode=1, vcf__hpfCutoff=1,
           vcf__cutoff=.46, vcf__resonance=.18, vcf__lfoDepth=0, vcf__envDepth=.62, vcf__keyFollow=.5, vcf__dynamics=2, vcf__envMode=3,
           vca__level=.88, vca__dynamics=1, vca__envMode=1, chorus__mode=2, lfo__waveform=2, lfo__delay=.3, lfo__rate=.6,
           env1__attack=.22, env1__decay=.55, env1__sustain=.42, env1__release=.4, env1__keyFollow=1,
           env2__attack=.12, env2__decay=.5, env2__sustain=.8, env2__release=.45, env2__keyFollow=0)
TONE_B = TONE_A | t(dco1__range=0, dco1__waveform=2, dco1__lfoDepth=80 / 99, dco2__waveform=2, dco2__fineTune=.42, dco2__lfoDepth=.2,
                    dco__envMode=3, mixer__dco2Level=.7, vcf__hpfCutoff=0, vcf__cutoff=.34, vcf__resonance=.3, vcf__envDepth=.4,
                    vcf__dynamics=0, vca__level=.8, vca__dynamics=0, chorus__mode=1, lfo__waveform=2, lfo__delay=.55, lfo__rate=.45,
                    env1__attack=.7, env1__decay=.8, env1__sustain=.6, env1__release=.8, env2__attack=.6, env2__decay=.6,
                    env2__sustain=.9, env2__release=.85)
PATCH = {"patch." + k: v for k, v in {
    "common.keyMode": 0, "common.balance": .5, "common.dualDetune": .56, "common.upperSplitPoint": .47, "common.lowerSplitPoint": .46,
    "common.totalVolume": 1, "common.portamentoTime": .1, "common.bendRange": 0, "aftertouch.vibrato": .3, "aftertouch.brilliance": .45,
    "aftertouch.volume": .1, "upper.toneNumber": .12, "upper.chromaticShift": .5, "upper.keyAssign": 0, "upper.unisonDetune": .5,
    "upper.hold": 1, "upper.lfoModDepth": .4, "upper.portamento": 0, "upper.bender": 1, "lower.toneNumber": .33,
    "lower.chromaticShift": .5, "lower.keyAssign": 0, "lower.unisonDetune": .5, "lower.hold": 1, "lower.lfoModDepth": .4,
    "lower.portamento": 0, "lower.bender": 1, "chase.level": .7, "chase.mode": 0, "chase.time": .35, "chase.play": 0}.items()}


def tone(x, letter, side, name, colour, values):
    """Column of a Tone: letter, title, name, sections (RQ-GUI-001, RQ-GUI-002, RQ-DSN-006)."""
    y = 128
    add(f'<g id="tone-{letter.lower()}">')
    plate(x + 9, y + 3, 28, letter, colour)
    text(x + 52, y + 23.5, side, 18, INK, "start", 700, 1.5)
    left = x + COLUMN - 12 - 2 * PADDING - 10 * CELL
    window(left, y + 3, 2 * PADDING + 10 * CELL, NAME_HEIGHT)
    vfd(left + PADDING, y + 7, name, 10, CELL)
    add(f'<path d="M{x + 140} {y + 17}H{x + 452}" stroke="{INK}" stroke-width="1"/>')
    colours = {"": colour}
    shapes = {f"ENV-{i}": [values[f"tone.env{i}.{k}"] for k in ("attack", "decay", "sustain", "release")] for i in (1, 2)}
    row(x, COLUMN, FIRST_ROW, ["DCO-1", "DCO-2", "DCO MOD"], "tone", values, colours)
    row(x, COLUMN, FIRST_ROW + ROW, ["MIXER", "VCF", "VCA"], "tone", values, colours)
    row(x, COLUMN, FIRST_ROW + 2 * ROW, ["LFO", "ENV-1", "ENV-2", "CHORUS"], "tone", values, colours, 48, shapes)
    add("</g>")


def header():
    """Wordmark, main display, dial and connection state (RQ-GUI-008, RQ-GUI-009, RQ-GUI-012, RQ-GUI-017)."""
    add('<g id="header">')
    # Wide letters in the spirit of the TR-909 lettering, drawn for SuperJX: no outline comes from a font
    stroke = {"S": "M26 2.3H5Q2.3 2.3 2.3 4.6V5.6Q2.3 7.8 4.6 8.2L21.4 10.8Q23.7 11.2 23.7 13.4V14.4Q23.7 16.7 21 16.7H0",
              "U": "M2.3 0V14Q2.3 16.7 5 16.7H21Q23.7 16.7 23.7 14V0",
              "P": "M2.3 19V2.3H21Q23.7 2.3 23.7 5V8.6Q23.7 11.3 21 11.3H6.6",
              "E": "M26 2.3H5Q2.3 2.3 2.3 5V14Q2.3 16.7 5 16.7H26M6.6 9.5H25",
              "R": "M2.3 19V2.3H21Q23.7 2.3 23.7 5V7.6Q23.7 10.3 21 10.3H6.6M21.6 12.6L23.8 19",
              "J": "M23.7 0V14Q23.7 16.7 21 16.7H3.5"}
    solid = {"J": "M-1.5 14.4H4.6V19H2.6Z", "X": "M-1 0H6.6L13 6.3L19.4 0H27L16.9 9.5L27 19H19.4L13 12.7L6.6 19H-1L9.1 9.5Z"}
    add('<g transform="translate(34 32) scale(1.2)" aria-label="SuperJX">')
    for i, letter in enumerate("SUPERJX"):
        add(f'<g transform="translate({i * 30.5 + (4.5 if i > 4 else 0)} 0)"><path d="{stroke.get(letter, "")}" fill="none" stroke="{INK}" stroke-width="4.6"/>'
            f'<path d="{solid.get(letter, "")}" fill="{INK}"/></g>')
    add("</g>")
    text(33, 76, "ROLAND SUPER JX-10 EDITOR", 10, INK, "start", 700, 2.4)
    side, width = BEVEL + STRIP + PADDING, 2 * (BEVEL + STRIP + PADDING) + 32 * CELL
    x, y = 648 - width // 2, 24 - BEVEL
    bezel(x, y, width, GLASS_HEIGHT + 2 * BEVEL, BEVEL, STRIP)
    vfd(x + side, 36, "STEREO POLYSYNTH 2", 32, CELL)
    vfd(x + side, 36 + LINE_PITCH, f"{'B DCO1 LFO MOD DEPTH':<30}80", 32, CELL)
    cx, cy = 1016, 60
    add(f'<ellipse cx="{cx + 2}" cy="{cy + 4}" rx="48" ry="47" fill="$surface.groove$" opacity="{SHADOW}" filter="url(#soft)"/>'
        f'<circle cx="{cx}" cy="{cy}" r="46" fill="url(#ring)"/><circle cx="{cx}" cy="{cy}" r="39.5" fill="none" stroke="url(#ringLight)" stroke-width="3"/>'
        f'<circle cx="{cx}" cy="{cy}" r="37.5" fill="$surface.groove$"/><circle cx="{cx}" cy="{cy}" r="35.5" fill="url(#disc)"/>'
        f'<circle cx="{cx}" cy="{cy}" r="35.3" fill="none" stroke="$border.highlight$" stroke-width=".6" opacity=".6"/>'
        f'<circle cx="{cx + 14}" cy="{cy + 17}" r="9.5" fill="url(#dimple)"/><circle cx="{cx + 14}" cy="{cy + 17}" r="9.5" fill="none" stroke="$border.highlight$" stroke-width=".5" opacity=".7"/>')
    text(1056, 21, "α-DIAL", 10, INK, "start", 400, .4)
    title(1112, 312, 18, "MIDI")
    for row, (caption, name, end) in enumerate((("IN", "JX-10 IN", "CH 1"), ("OUT", "JX-10 OUT", ""))):
        middle = PORT_TOP + (row + .5) * TOKENS["size.portPitch"]
        led(1116, middle - TOKENS["size.lightHeight"] / 2, True, "green")
        text(1112 + PORT_LABEL, middle + 3, caption, 8, INK, "start", 700, 0)
        text(1112 + PORT_NAME, middle + 3.5, name, 10, INK, "start", 400, 0)
        if end:
            text(1346, middle + 3.5, end, 10, INK, "end", 400, 0)
    text(1396.5, 36, "TRANSPORT", 8, weight=700, spacing=0)
    buttons(1358, 42, 66, ["SysEx", "NRPN"], 0, FUNCTION)
    add("</g>")


def commands():
    """Copy and link, red as the memory transfers of the JX-10 (FACT-PHO-018, RQ-GUI-005, RQ-GUI-006)."""
    add('<g id="commands">')
    title(688, 64, 259, "COPY")
    half, gap = TOKENS["space.default"] / 2, TOKENS["space.tight"]
    for y, way in ((274, 1), (328, -1)):  # from A to B, then from B to A
        frame(693, y, 54, 46)
        cap(695, y + 2, 50, 42, " ", RED)
        text(720 - half - gap, y + 26.5, "A", 10, RED, "end", spacing=0)
        text(720 + half + gap, y + 26.5, "B", 10, RED, "start", spacing=0)
        add(f'<path d="M{720 - way * half} {y + 23 - half}L{720 + way * half} {y + 23}L{720 - way * half} {y + 23 + half}z" fill="{RED}"/>')
    title(688, 64, 409, "LINK")
    led(716, 424, False)
    frame(693, 433, 54, 40)
    cap(695, 435, 50, 36, "A + B", FUNCTION, 10)
    add("</g>")


DEFS = f"""<defs>
<linearGradient id="panel" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="$surface.panelLight$"/><stop offset=".45" stop-color="$surface.panel$"/><stop offset="1" stop-color="$surface.panelDark$"/></linearGradient>
<radialGradient id="light" cx=".3" cy="-.05" r="1"><stop offset="0" stop-color="$text.primary$" stop-opacity="{SHEEN}"/><stop offset="1" stop-color="$text.primary$" stop-opacity="0"/></radialGradient>
<linearGradient id="edge" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="$surface.groove$" stop-opacity="0"/><stop offset=".45" stop-color="$text.primary$" stop-opacity="{EDGE_LIGHT}"/><stop offset="1" stop-color="$surface.groove$" stop-opacity="{EDGE_SHADOW}"/></linearGradient>
<linearGradient id="strip" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="$surface.stripLight$"/><stop offset=".5" stop-color="$surface.strip$"/><stop offset="1" stop-color="$surface.stripDark$"/></linearGradient>
<linearGradient id="glass" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="$display.glassTop$"/><stop offset="1" stop-color="$display.glass$"/></linearGradient>
<linearGradient id="glassShade" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="$surface.groove$" stop-opacity=".9"/><stop offset="1" stop-color="$surface.groove$" stop-opacity="0"/></linearGradient>
<linearGradient id="cap" x1="0" y1="0" x2=".7" y2="1"><stop offset="0" stop-color="$surface.keyLight$"/><stop offset=".5" stop-color="$surface.key$"/><stop offset="1" stop-color="$surface.keyDark$"/></linearGradient>
<linearGradient id="knobTop" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="$surface.keyLight$"/><stop offset="1" stop-color="$surface.keyDark$"/></linearGradient>
<linearGradient id="rail" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="$surface.railDark$"/><stop offset=".5" stop-color="$surface.rail$"/><stop offset="1" stop-color="$surface.railDark$"/></linearGradient>
<linearGradient id="ring" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="$surface.keyDark$"/><stop offset=".5" stop-color="$surface.keyEdge$"/><stop offset="1" stop-color="$surface.keyEdge$"/></linearGradient>
<linearGradient id="ringLight" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="$border.highlight$"/><stop offset=".5" stop-color="$border.ring$"/><stop offset="1" stop-color="$border.highlight$"/></linearGradient>
<linearGradient id="disc" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="$surface.disc$"/><stop offset=".4" stop-color="$surface.key$"/><stop offset="1" stop-color="$surface.keyEdge$"/></linearGradient>
<radialGradient id="dimple" cx=".55" cy=".68" r=".62"><stop offset="0" stop-color="$surface.dimple$"/><stop offset=".45" stop-color="$surface.keyDark$"/><stop offset="1" stop-color="$surface.groove$"/></radialGradient>
<filter id="grain" x="0" y="0" width="1" height="1" color-interpolation-filters="sRGB"><feTurbulence type="fractalNoise" baseFrequency="1.15" numOctaves="2" seed="10" result="n"/><feColorMatrix in="n" type="matrix" values="0 0 0 0 1  0 0 0 0 .98  0 0 0 0 .93  3.2 0 0 0 -1.62" result="w"/><feColorMatrix in="n" type="matrix" values="0 0 0 0 0  0 0 0 0 0  0 0 0 0 0  0 3.2 0 0 -1.62" result="b"/><feMerge><feMergeNode in="w"/><feMergeNode in="b"/></feMerge></filter>
<filter id="glow" x="-5%" y="-40%" width="110%" height="180%"><feGaussianBlur stdDeviation="{LIGHTS[1][1] * CELL:.3f}"/></filter>
<filter id="soft" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation="3"/></filter>
<filter id="tiny" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="1.3"/></filter>
<g id="led"><rect width="8" height="5" rx="1.3" fill="$surface.groove$"/><rect x=".8" y=".8" width="6.4" height="3.4" rx=".8" fill="$light.off$"/><path d="M1.4 1.5H6.6" stroke="$border.highlight$" stroke-width=".6" opacity=".7"/><path d="M.8 5.5H7.6" stroke="$border.control$" stroke-width=".6" opacity=".45"/></g>
<g id="led-red"><rect x="-1.5" y="-1.5" width="11" height="8" rx="3" fill="$light.on$" opacity="{HALO}" filter="url(#tiny)"/><rect x=".7" y=".7" width="6.6" height="3.6" rx=".8" fill="$light.on$"/><rect x="1.8" y="1.3" width="4" height="1.3" rx=".6" fill="$light.onCore$"/></g>
<g id="led-green"><rect x="-1.5" y="-1.5" width="11" height="8" rx="3" fill="$light.open$" opacity="{HALO}" filter="url(#tiny)"/><rect x=".7" y=".7" width="6.6" height="3.6" rx=".8" fill="$light.open$"/><rect x="1.8" y="1.3" width="4" height="1.3" rx=".6" fill="$light.openCore$"/></g>
<g id="slot"><rect x="-7" y="0" width="14" height="{CONTROL}" rx=".8" fill="$surface.groove$"/><rect x="-3.6" y="4" width="5.6" height="{CONTROL - 6}" fill="url(#rail)"/><rect x="-7" y="0" width="14" height="7" fill="$surface.groove$" opacity=".6"/><rect x="2.4" y="3" width="4" height="{CONTROL - 6}" fill="$surface.keyEdge$"/><path d="M-6.6 {CONTROL + .5}H7.4V1" fill="none" stroke="$border.control$" stroke-width=".8" opacity=".45"/></g>
<g id="knob"><rect x="-6" y="-5" width="17" height="19" rx="2" fill="$surface.groove$" opacity="{SHADOW}" filter="url(#tiny)"/><rect x="-8.5" y="-8.5" width="17" height="17.5" rx="1.2" fill="$surface.keyEdge$"/><rect x="-8" y="-8" width="14.6" height="14" rx="1" fill="url(#knobTop)"/><path d="M-7.4 -7.7H6.2" stroke="$border.highlight$" stroke-width=".7" opacity="{HIGHLIGHT}"/><path d="M-7.7 -7.2V5.4" stroke="$border.highlight$" stroke-width=".6" opacity=".6"/><circle cx="-.7" cy="-1" r="1.75" fill="$slider.dot$"/><circle cx="-1.1" cy="-1.4" r=".6" fill="$light.onCore$"/></g>
</defs>"""


def build():
    """Whole window, with the colour names replaced by their values (RQ-GUI-001, RQ-DSN-001)."""
    add(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" '
        'font-family="Arimo, \'Helvetica Neue\', Helvetica, Arial, sans-serif">')
    add("<title>SuperJX editor window, mockup version 2</title>"
        "<!-- Segment table: Copyright (c) 2017 David Madison, MIT licence -->")
    add(DEFS)
    add(f'<rect width="{W}" height="{H}" fill="url(#panel)"/><rect width="{W}" height="{H}" fill="url(#light)"/>'
        f'<rect width="{W}" height="{H}" filter="url(#grain)" opacity="{GRAIN}"/>')
    seam(676, 121, 670)
    seam(764, 121, 670)
    groove(118)
    groove(670)
    header()
    tone(16, "A", "UPPER", "SOFT BRASS", ORANGE, TONE_A)
    tone(768, "B", "LOWER", "WARM PAD", BLUE, TONE_B)
    commands()
    add('<g id="patch">')
    row(16, 1408, 682, ["KEYS", "PERFORMANCE", "PART A", "PART B", "CHASE PLAY"], "patch", PATCH,
        {"": PATCH_INK, "KEYS": FUNCTION, "CHASE PLAY": FUNCTION} | PARTS)
    add("</g>")
    add(f'<rect x="0" y="{H - 14}" width="{W}" height="14" fill="url(#edge)"/>'
        f'<rect width="{W}" height="1.5" fill="$border.control$" opacity=".4"/></svg>')
    svg = re.sub(r"\$([A-Za-z.]+)\$", lambda m: TOKENS[m[1]], "\n".join(out) + "\n")
    OUT.write_text(svg, encoding="utf-8", newline="\n")
    print(OUT.name, OUT.stat().st_size, "bytes")


if __name__ == "__main__":
    build()
