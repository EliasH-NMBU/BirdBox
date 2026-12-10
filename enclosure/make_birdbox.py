"""
Generates finger-joint laser-cut panels for the BirdBox enclosure.
External box: 140mm (W) x 120mm (D) x 100mm (H), 3mm plywood.
Open-top box (bottom + 4 sides, finger-jointed) with a flat slip-on lid.

No kerf compensation is baked in -- test-cut one joint on scrap first and
adjust TAB_GROW below if the fit is too tight/loose for your laser.
"""
import math
from pathlib import Path

T = 3.0            # material thickness (mm)
TARGET_FINGER = 10.0  # aim for ~10mm wide fingers
TAB_GROW = 0.0      # kerf compensation: mm to grow tabs / shrink notches (per side). Tune on your machine.

W, D, H = 140.0, 120.0, 100.0  # external width, depth, height

OUT_DIR = Path(__file__).parent / "lasercut"
OUT_DIR.mkdir(parents=True, exist_ok=True)


def segments(length, target=TARGET_FINGER):
    """Split an edge into an odd number of equal segments close to `target` width.
    First and last segment are always the 'tab' type on the tab-panel."""
    n = max(1, round(length / target))
    if n % 2 == 0:
        n += 1
    w = length / n
    return n, w


def edge_points(length, thickness, mode, grow=TAB_GROW):
    """Return a list of (pos, out) pairs walking along one edge, where `out` is
    the perpendicular offset (0 = nominal edge, +thickness = tab sticks out,
    -thickness = notch cut in) for each segment boundary, as (start_pos, depth)
    segments to be turned into polyline points by the caller.
    mode: 'tab' (this panel protrudes at odd-indexed-from-0 segments) or
          'notch' (this panel is recessed at the same segments) or None (flush)."""
    if mode is None:
        return [(0.0, 0.0), (length, 0.0)]
    n, w = segments(length)
    pts = []
    pos = 0.0
    for i in range(n):
        is_tab_segment = (i % 2 == 0)  # segments 0,2,4... are tabs on the tab-panel
        if mode == "tab":
            depth = thickness + grow if is_tab_segment else 0.0
        else:  # notch
            depth = -(thickness + grow) if is_tab_segment else 0.0
        pts.append((pos, depth))
        pts.append((pos + w, depth))
        pos += w
    return pts


def panel_path(w, h, edges, holes=None):
    """edges: dict with keys 'bottom','right','top','left' -> None|'tab'|'notch'.
    Builds a closed polyline walking clockwise from (0,0), offsetting outward (+)
    or inward (-) perpendicular to each edge for finger joints.
    Returns (path_d, holes_svg, bbox)."""
    # bottom edge: y=0, x 0->w, tabs point down (-y)
    bottom = [(pos, -depth) for pos, depth in edge_points(w, T, edges.get("bottom"))]
    # right edge: x=w, y 0->h, tabs point right (+x)
    right = [(w + depth, pos) for pos, depth in edge_points(h, T, edges.get("right"))]
    # top edge: y=h, x w->0, tabs point up (+y)
    top = [(w - pos, h + depth) for pos, depth in edge_points(w, T, edges.get("top"))]
    # left edge: x=0, y h->0, tabs point left (-x)
    left = [(-depth, h - pos) for pos, depth in edge_points(h, T, edges.get("left"))]

    # Insert the true nominal corner between edges whenever the edge's end point
    # has drifted off it (tab/notch depth != 0 right at the corner), so the path
    # turns in clean right angles instead of cutting diagonally across corners.
    corners = [(w, 0.0), (w, h), (0.0, h), (0.0, 0.0)]
    runs = [bottom, right, top, left]
    pts_world = []
    for i, run in enumerate(runs):
        pts_world.extend(run)
        corner = corners[i]
        nxt = runs[(i + 1) % 4][0]
        if run[-1] != corner or nxt != corner:
            pts_world.append(corner)

    d = "M " + " L ".join(f"{x:.3f},{y:.3f}" for x, y in pts_world) + " Z"

    holes_svg = ""
    if holes:
        for (cx, cy, r) in holes:
            holes_svg += f'<circle cx="{cx:.3f}" cy="{cy:.3f}" r="{r:.3f}" fill="none" stroke="black" stroke-width="0.1"/>\n'

    margin = T + 2
    bbox = (-margin, -margin, w + 2 * margin, h + 2 * margin)
    return d, holes_svg, bbox


def write_svg(name, w, h, edges, holes=None):
    d, holes_svg, (minx, miny, bw, bh) = panel_path(w, h, edges, holes)
    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{bw}mm" height="{bh}mm" viewBox="{minx} {miny} {bw} {bh}">
<path d="{d}" fill="none" stroke="black" stroke-width="0.1"/>
{holes_svg}</svg>
'''
    (OUT_DIR / f"{name}.svg").write_text(svg)
    print(f"{name}: panel {w}x{h}mm, file bbox {bw:.1f}x{bh:.1f}mm")


# --- Panels -----------------------------------------------------------------
# Convention: Bottom panel has TABS on all 4 edges. Front/Back/Left/Right have
# matching NOTCHES on their bottom edge. Front/Back have TABS on their left/right
# edges; Left/Right have matching NOTCHES there. Top edges are left plain (flush,
# no joint) since the lid is a flat panel that simply rests on top.

write_svg("bottom", W, D, {"bottom": "tab", "right": "tab", "top": "tab", "left": "tab"})

# Front panel: width W, height H. Bottom edge mates with Bottom panel (notch).
# Left/right edges mate with Left/Right panels (tab).
hc_sr04_holes = [
    (W / 2 - 13, H / 2, 8.5),   # left transducer, 17mm dia, 26mm center-to-center
    (W / 2 + 13, H / 2, 8.5),   # right transducer
]
write_svg("front", W, H, {"bottom": "notch", "right": "tab", "top": None, "left": "tab"}, holes=hc_sr04_holes)

# Back panel: same size as front. Power-cable pass-through hole, 12mm dia,
# centered horizontally, 20mm up from the bottom edge (adjust once the Uno's
# barrel jack position inside the box is finalised).
cable_hole = [(W / 2, 20.0, 6.0)]
write_svg("back", W, H, {"bottom": "notch", "right": "tab", "top": None, "left": "tab"}, holes=cable_hole)

# Left/Right panels: depth D, height H. Bottom edge mates with Bottom (notch).
# Front/back edges mate with Front/Back panels (notch, since Front/Back are tabs there).
write_svg("left", D, H, {"bottom": "notch", "right": "notch", "top": None, "left": "notch"})
write_svg("right", D, H, {"bottom": "notch", "right": "notch", "top": None, "left": "notch"})

# Lid: flat rectangle matching the external footprint, no joints -- simply
# rests on top of the assembled box for easy removal (SD card / wiring access).
lid_svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{W + 4}mm" height="{D + 4}mm" viewBox="{-2} {-2} {W + 4} {D + 4}">
<rect x="0" y="0" width="{W}" height="{D}" fill="none" stroke="black" stroke-width="0.1"/>
</svg>
'''
(OUT_DIR / "lid.svg").write_text(lid_svg)
print(f"lid: flat panel {W}x{D}mm, rests on top")

print(f"\nAll files written to: {OUT_DIR}")
