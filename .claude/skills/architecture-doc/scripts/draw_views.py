"""Draws the dense static views of the architecture document from the source code (RQ-DOC-007, DEC-DOC-003)."""
import json
import subprocess
import sys
from collections import Counter
from pathlib import PurePosixPath

import matplotlib

matplotlib.use("svg")
from matplotlib import pyplot  # noqa: E402
from matplotlib.font_manager import FontProperties  # noqa: E402
from matplotlib.patches import FancyBboxPatch, Polygon  # noqa: E402
from matplotlib.textpath import TextPath  # noqa: E402

from code_model import INHERITS, OWNS, REFERS, ROOT, all_types, relations, source_files  # noqa: E402

SKILL = ROOT / ".claude/skills/architecture-doc"
VIEWS = SKILL / "views.json"
PICTURES = ROOT / "docs/images/architecture"
WINDOW_LAYER = "plugin/ui"
LAYERS_VIEW = "layers"

# Same bytes at each run (RQ-DOC-007)
matplotlib.rcParams["svg.hashsalt"] = "superjx"
METADATA = {"Date": None}

POINTS_PER_INCH = 72
MARGIN, BOX_PADDING, BOX_HEIGHT, LEGEND_HEIGHT, TITLE_HEIGHT = 12, 12, 40, 30, 30
NAME_FONT = FontProperties(family="DejaVu Sans", weight="bold", size=10)
DETAIL_FONT = FontProperties(family="DejaVu Sans", size=7.5)
GROUP_FONT = FontProperties(family="DejaVu Sans", weight="bold", size=11)
TITLE_FONT = FontProperties(family="DejaVu Sans", weight="bold", size=13)
INK, DIM, PAPER = "#1f2933", "#52606d", "#ffffff"
FILLS = {"plugin": "#fde8d7", "plugin/ui": "#fdf3cf", "editor": "#dcebfa", "midi": "#dcf3e4", "midi_juce": "#d5f0ef",
         "jx10": "#ebe1f7", "design": "#eceff2"}
LINES = {INHERITS: ("#7b341e", "-"), OWNS: (INK, "-"), REFERS: ("#627d98", (0, (4, 3)))}
MEANINGS = {INHERITS: "derives from", OWNS: "holds", REFERS: "refers to, without holding"}
ARROW, DIAMOND = 9, 6

OPTIONS = {
    "elk.algorithm": "layered", "elk.direction": "DOWN", "elk.edgeRouting": "ORTHOGONAL",
    "elk.hierarchyHandling": "INCLUDE_CHILDREN", "elk.json.shapeCoords": "ROOT", "elk.json.edgeCoords": "ROOT",
    "elk.spacing.nodeNode": "22", "elk.spacing.edgeNode": "14", "elk.spacing.edgeEdge": "9",
    "elk.layered.spacing.nodeNodeBetweenLayers": "34", "elk.layered.spacing.edgeNodeBetweenLayers": "14",
    "elk.layered.spacing.edgeEdgeBetweenLayers": "9", "elk.layered.nodePlacement.strategy": "NETWORK_SIMPLEX",
}
GROUP_OPTIONS = {"elk.padding": "[top=30,left=14,bottom=14,right=14]"}


def layer_of(path):
    """Layer of a source file; the window is shown apart, although it is built with the plugin (RQ-DOC-004, DEC-BLD-003)."""
    inside = PurePosixPath(path).relative_to("src") if path.startswith("src/") else PurePosixPath(path)
    return WINDOW_LAYER if str(inside).startswith(WINDOW_LAYER + "/") else inside.parts[0]


def width_of(text, font):
    """Width of a text in points (DEC-DOC-003)."""
    return TextPath((0, 0), text, prop=font).get_extents().width


def box(identifier, name, detail):
    """Box as wide as its texts (DEC-DOC-003)."""
    width = max(width_of(name, NAME_FONT), width_of(detail, DETAIL_FONT)) + 2 * BOX_PADDING
    return {"id": identifier, "width": width, "height": BOX_HEIGHT, "name": name, "detail": detail}


def layers_graph():
    """One box for each layer, one arrow for each layer that another includes, with the number of includes (RQ-DOC-004)."""
    files = source_files()
    layers = Counter(layer_of(path) for path in files)
    # The library "design" has a generated header too, which is not among the sources
    known = set(layers)
    includes = Counter((layer_of(path), layer_of(target)) for path, source in files.items() for target in source.includes
                       if "/" in target)
    children = [box(layer, layer, f"{count} file{'s' if count > 1 else ''}") | {"layer": layer} for layer, count in sorted(layers.items())]
    edges = [{"id": f"{start}>{end}", "sources": [start], "targets": [end], "relation": REFERS,
              "labels": [{"text": str(count), "width": width_of(str(count), DETAIL_FONT) + 4, "height": 10}]}
             for (start, end), count in sorted(includes.items()) if start != end and end in known]
    return children, edges


def classes_graph(groups):
    """Boxes of the chosen classes in their layers, with the relations of the code; a missing class is an error (RQ-DOC-007)."""
    types = all_types()
    names = [name for members in groups.values() for name in members]
    missing = [name for name in names if name not in types]
    if missing:
        sys.exit(f"draw_views: classes of views.json that the code does not have: {', '.join(missing)}")
    children = []
    for layer, members in groups.items():
        boxes = []
        for name in members:
            declared = types[name][0]
            if layer_of(declared.path) != layer:
                sys.exit(f"draw_views: {name} is in the layer {layer_of(declared.path)}, and not in {layer}")
            detail = PurePosixPath(declared.path).name
            boxes.append(box(name, name, f"«{declared.abstraction}» {detail}" if declared.abstraction else detail) | {"layer": layer})
        children.append({"id": f"group {layer}", "children": boxes, "group": layer, "layoutOptions": GROUP_OPTIONS})
    edges = [{"id": f"{start} {relation} {end}", "sources": [start], "targets": [end], "relation": relation}
             for start, relation, end in relations(names)]
    return children, edges


def laid_out(children, edges):
    """The graph with the places given by ELK (DEC-DOC-003)."""
    graph = {"id": "root", "layoutOptions": OPTIONS, "children": children, "edges": edges}
    result = subprocess.run(["node", str(SKILL / "scripts/layout.mjs")], input=json.dumps(graph), capture_output=True, text=True)
    if result.returncode:
        sys.exit(f"draw_views: ELK failed: {result.stderr.strip()}")
    return json.loads(result.stdout)


def unit(start, end):
    """Direction from a point to another (DEC-DOC-003)."""
    length = ((end[0] - start[0]) ** 2 + (end[1] - start[1]) ** 2) ** 0.5 or 1
    return (end[0] - start[0]) / length, (end[1] - start[1]) / length


def draw_edge(axes, relation, points):
    """Line with the end of its relation: triangle, diamond on the side of the holder, or open arrow (DEC-DOC-003)."""
    colour, style = LINES[relation]
    x, y = zip(*points)
    axes.plot(x, y, color=colour, linestyle=style, linewidth=1.1, zorder=2, solid_joinstyle="round")
    (tip_x, tip_y), (dx, dy) = points[-1], unit(points[-2], points[-1])
    side = ARROW * 0.45
    back = [(tip_x - dx * ARROW - dy * each, tip_y - dy * ARROW + dx * each) for each in (side, -side)]
    if relation == INHERITS:
        axes.add_patch(Polygon([points[-1], *back], closed=True, facecolor=PAPER, edgecolor=colour, linewidth=1.1, zorder=4))
    else:
        axes.plot(*zip(back[0], points[-1], back[1]), color=colour, linewidth=1.1, zorder=4)
    if relation == OWNS:
        (x0, y0), (dx, dy) = points[0], unit(points[0], points[1])
        axes.add_patch(Polygon([(x0, y0), (x0 + dx * DIAMOND - dy * 3.2, y0 + dy * DIAMOND + dx * 3.2),
                                (x0 + 2 * dx * DIAMOND, y0 + 2 * dy * DIAMOND),
                                (x0 + dx * DIAMOND + dy * 3.2, y0 + dy * DIAMOND - dx * 3.2)],
                               closed=True, facecolor=colour, edgecolor=colour, zorder=4))


def draw_box(axes, node):
    """A class or a layer, or a group with its children (DEC-DOC-003)."""
    x, y, width, height = node["x"], node["y"], node["width"], node["height"]
    if "group" in node:
        axes.add_patch(FancyBboxPatch((x, y), width, height, boxstyle="round,pad=0,rounding_size=8", facecolor=FILLS[node["group"]],
                                      edgecolor="#9aa5b1", linewidth=0.9, alpha=0.55, zorder=1))
        axes.text(x + 14, y + 17, node["group"], fontproperties=GROUP_FONT, color=INK, va="center", zorder=5,
                  bbox={"facecolor": PAPER, "edgecolor": "none", "pad": 1.5, "alpha": 0.85})
        for child in node["children"]:
            draw_box(axes, child)
        return
    axes.add_patch(FancyBboxPatch((x, y), width, height, boxstyle="round,pad=0,rounding_size=4", facecolor=FILLS[node["layer"]],
                                  edgecolor=INK, linewidth=1.1, zorder=3))
    axes.text(x + width / 2, y + 15, node["name"], fontproperties=NAME_FONT, color=INK, ha="center", va="center", zorder=5)
    axes.text(x + width / 2, y + 30, node["detail"], fontproperties=DETAIL_FONT, color=DIM, ha="center", va="center", zorder=5)


def draw(name, title, graph, meanings):
    """Writes the picture of a graph that ELK has placed (RQ-DOC-007, DEC-DOC-003)."""
    legend_width = sum(width_of(meaning, DETAIL_FONT) + 58 for meaning in meanings.values())
    width = max(graph["width"], legend_width, width_of(title, TITLE_FONT)) + 2 * MARGIN
    height = graph["height"] + 2 * MARGIN + TITLE_HEIGHT + LEGEND_HEIGHT
    figure = pyplot.figure(figsize=(width / POINTS_PER_INCH, height / POINTS_PER_INCH), facecolor=PAPER)
    axes = figure.add_axes((0, 0, 1, 1))
    axes.set_xlim(-MARGIN, width - MARGIN)
    axes.set_ylim(graph["height"] + MARGIN + LEGEND_HEIGHT, -MARGIN - TITLE_HEIGHT)
    axes.axis("off")
    axes.text(0, -TITLE_HEIGHT / 2 - 4, title, fontproperties=TITLE_FONT, color=INK, va="center")
    for node in graph["children"]:
        draw_box(axes, node)
    for edge in graph["edges"]:
        for section in edge["sections"]:
            places = [section["startPoint"], *section.get("bendPoints", []), section["endPoint"]]
            draw_edge(axes, edge["relation"], [(place["x"], place["y"]) for place in places])
        for label in edge.get("labels", []):
            axes.text(label["x"] + label["width"] / 2, label["y"] + label["height"] / 2, label["text"], fontproperties=DETAIL_FONT,
                      color=INK, ha="center", va="center", zorder=6, bbox={"facecolor": PAPER, "edgecolor": "none", "pad": 1})
    x, y = 0, graph["height"] + LEGEND_HEIGHT / 2 + 4
    for relation, meaning in meanings.items():
        draw_edge(axes, relation, [(x, y), (x + 34, y)])
        axes.text(x + 40, y, meaning, fontproperties=DETAIL_FONT, color=INK, va="center")
        x += width_of(meaning, DETAIL_FONT) + 58
    PICTURES.mkdir(parents=True, exist_ok=True)
    path = PICTURES / f"{name}.svg"
    figure.savefig(path, metadata=METADATA)
    pyplot.close(figure)
    print(f"{path.relative_to(ROOT)}: {len(graph['edges'])} relations")


def main():
    """Draws every view of views.json, or those named on the command line (RQ-DOC-007)."""
    views = json.loads(VIEWS.read_text(encoding="utf-8"))
    views.pop("note")
    for name in sys.argv[1:] or views:
        view = views[name]
        if name == LAYERS_VIEW:
            draw(name, view["title"], laid_out(*layers_graph()), {REFERS: "includes (number of #include lines)"})
        else:
            draw(name, view["title"], laid_out(*classes_graph(view["groups"])), MEANINGS)


if __name__ == "__main__":
    main()
