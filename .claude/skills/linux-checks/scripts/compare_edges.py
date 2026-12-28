"""Tells which edges of the controls of the window the mockup does not have at the same pixel (TASK-DSN-016, RQ-DSN-009).

usage: compare_edges.py <mockup.png at 100 %> <window.png at 100 %>. Needs Pillow. Fails if an edge is missing.
"""
import sys

from PIL import Image

MENU = 24  # height of the menu bar, that the mockup does not have
DARK = 32  # below the level of the frames and of the slots, above that of the panel
# One line of pixels across the keys and the slots of each row of the Tones, then of the Patch
LINES = [(y, left, right) for y in (205, 351, 545) for left, right in ((20, 676), (780, 1430))] + [(717, 20, 1430)]


def edges(image, y, left, right):
    """Places where a line goes from the panel to a frame, or back."""
    return [x for x in range(left, right) if (image.getpixel((x, y)) < DARK) != (image.getpixel((x - 1, y)) < DARK)]


mockup, window = (Image.open(name).convert("L") for name in sys.argv[1:3])
if window.size != (mockup.width, mockup.height + MENU):
    sys.exit(f"sizes: mockup {mockup.size}, window {window.size}")
found = [(x, y) for y, left, right in LINES for x in edges(window, y + MENU, left, right)]
missing = [(x, y) for x, y in found if x not in edges(mockup, y, 1, mockup.width)]
print(f"{len(found)} edges, {len(missing)} missing in the mockup {missing[:20]}")
sys.exit(1 if missing or not found else 0)
