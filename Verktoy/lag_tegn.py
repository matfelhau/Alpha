"""Lager Source/Hordespill/Meny/TegnData.inl: de fylte tegnene paa kortene og elementene, delt i trekanter.

Kjoeres bare naar et tegn endres:  pip install shapely mapbox_earcut svgelements  og  python Verktoy/lag_tegn.py [bilde.svg]

Reglene: alt er innenfor -1,3..1,3, fylte former, ett lag skygge paa hoeyre side, og snitt som er minst 0,16 brede.
form = det som fylles, snitt = det som klippes bort, skygge = den moerke siden (klippes av formen).
"""
import math
import sys
from pathlib import Path

import mapbox_earcut
import numpy as np
from shapely import affinity
from shapely.geometry import MultiPolygon, Point, Polygon, box
from shapely.geometry.polygon import orient
from shapely.ops import unary_union
from svgelements import Path as SvgPath


def sti(data):
    """En SVG-sti som flate."""
    deler = []
    for del_ in SvgPath(data).as_subpaths():
        punkter = []
        for bit in SvgPath(del_):
            navn = type(bit).__name__
            if navn == "Move":
                punkter.append((bit.end.x, bit.end.y))
            elif navn in ("Line", "Close"):
                if bit.end is not None:
                    punkter.append((bit.end.x, bit.end.y))
            else:
                punkter += [(p.x, p.y) for p in (bit.point(n / 14) for n in range(1, 15))]
        deler.append(Polygon(punkter).buffer(0))
    return unary_union(deler)


def sirkel(x, y, r):
    return Point(x, y).buffer(r, 20)


def roter(form, grader):
    return affinity.rotate(form, grader, origin=(0, 0))


HOEYRE = box(0, -2, 2, 2)
FLAMME = sti("M.06,-1.16 C.2,-.72 .84,-.4 .84,.3 C.84,.82 .46,1.1 0,1.1 C-.46,1.1 -.84,.82 -.84,.3 C-.84,-.06 -.66,-.3 -.5,-.5 C-.46,-.28 -.36,-.16 -.2,-.12 C-.26,-.5 -.2,-.86 .06,-1.16Z")
TOM = Polygon()


def hestesko():
    return sti("M-.94,-.66 H-.42 V.14 A.42,.42 0 0 0 .42,.14 V-.66 H.94 V.14 A.94,.94 0 0 1 -.94,.14Z M-.94,-1.1 H-.42 V-.8 H-.94Z M.42,-1.1 H.94 V-.8 H.42Z")


def bloom():
    blad = sti("M0,-.3 C-.34,-.42 -.56,-.74 -.4,-1.02 C-.32,-1.15 -.14,-1.16 0,-1.08 C.14,-1.16 .32,-1.15 .4,-1.02 C.56,-.74 .34,-.42 0,-.3Z")
    skygge = sti("M0,-.25 L0,-1.3 L.8,-1.3 L.4,-.35Z")
    # Skyggen hoerer til sitt eget blad.
    return unary_union([roter(blad, 72 * n) for n in range(5)] + [sirkel(0, 0, .17)]), TOM, unary_union([roter(blad.buffer(.04).intersection(skygge), 72 * n) for n in range(5)])


def gravity():
    ellipse = lambda x, y: affinity.scale(sirkel(0, 0, 1), x, y)
    bane = ellipse(1.26, .46).difference(ellipse(1.02, .24))
    kule = sirkel(0, 0, .6)
    # Banen gaar foran kula nederst og bak den oeverst.
    foran = bane.intersection(box(-2, 0, 2, 2))
    bak = bane.difference(box(-2, 0, 2, 2)).difference(kule.buffer(.14))
    over = max(kule.difference(foran.buffer(.13)).geoms, key=lambda d: d.area)
    form = unary_union([over, foran, bak])
    return roter(form, -24), TOM, HOEYRE


def magnetism():
    # Streker foran polene viser at den drar. Kortet Magnet staar rett og har en krystall.
    streker = [box(x - .1, y, x + .1, y + .34) for x, y in ((-.68, -1.62), (0, -1.36), (.68, -1.62))]
    form = affinity.scale(unary_union([hestesko(), *streker]), .8, .8, origin=(0, 0))
    return roter(affinity.translate(form, 0, .2), 32), TOM, roter(HOEYRE, 32)


def fusion():
    ring = lambda x: sirkel(x, 0, .78).difference(sirkel(x, 0, .5))
    venstre, hoeyre = ring(-.46), ring(.46)
    # Over hverandre annenhver gang, saa de henger sammen.
    oppe, nede = box(-1, -2, 1, 0), box(-1, 0, 1, 2)
    glipe = .1
    a = venstre.difference(hoeyre.buffer(glipe).intersection(oppe))
    b = hoeyre.difference(venstre.buffer(glipe).intersection(nede))
    return unary_union([a, b]), TOM, b.buffer(.04)


def swift_snitt():
    return sti("M-.5,-.74 H.6 V-.6 H-.5Z M-.5,.64 H1.3 V.74 H-.5Z")


# Rekkefoelgen staar ogsaa i filen som lages.
TEGN = {
    "Power": lambda: (unary_union([sti("M0,-1.24 L.31,-.8 L.31,.3 L-.31,.3 L-.31,-.8Z"), sti("M-.72,.26 L.72,.26 L.6,.54 L-.6,.54Z"), box(-.13, .5, .13, .9), Polygon([(0, .78), (.22, 1), (0, 1.22), (-.22, 1)])]), TOM, HOEYRE),
    "Tempo": lambda: (unary_union([sirkel(.24, .1, .86), box(.04, -1.14, .44, -.9), sti("M-1.34,-.36 L-1.16,-.47 H-.7 V-.25 H-1.16Z"), sti("M-1.46,.08 L-1.24,-.03 H-.78 V.19 H-1.24Z"), sti("M-1.34,.52 L-1.16,.41 H-.7 V.63 H-1.16Z")]), sti("M.14,-.52 H.34 V.02 L.72,.26 L.6,.43 L.14,.14Z"), box(.24, -2, 2, 2)),
    "Swift": lambda: (unary_union([sti("M-.22,-1.02 H.42 C.4,-.6 .36,-.3 .4,.02 C.62,.26 1.1,.3 1.16,.68 V.96 H.34 L.2,.82 L.04,.96 H-.26 C-.3,.6 -.12,.3 -.16,0Z"), sti("M-.34,-.12 C-.7,-.1 -1.1,-.36 -1.26,-.86 C-.96,-.68 -.62,-.62 -.36,-.6Z"), sti("M-.32,.06 C-.56,.12 -.88,-.02 -1.04,-.3 C-.82,-.14 -.56,-.08 -.33,-.1Z"), sti("M-.3,.26 C-.46,.32 -.7,.24 -.84,.04 C-.66,.12 -.46,.12 -.31,.08Z")]), swift_snitt(), box(.14, -2, 2, 2)),
    "Magnet": lambda: (unary_union([hestesko(), Polygon([(0, -.98), (.2, -.62), (0, -.16), (-.2, -.62)])]), TOM, HOEYRE),
    "Vitality": lambda: (sti("M0,1.02 C-.5,.62 -1.1,.2 -1.1,-.36 C-1.1,-.74 -.82,-1 -.5,-1 C-.26,-1 -.08,-.86 0,-.66 C.08,-.86 .26,-1 .5,-1 C.82,-1 1.1,-.74 1.1,-.36 C1.1,.2 .5,.62 0,1.02Z"), sti("M-.84,-.36 C-.84,-.6 -.68,-.76 -.5,-.76 L-.5,-.58 C-.6,-.58 -.66,-.5 -.66,-.36Z"), HOEYRE),
    "Mend": lambda: (unary_union([box(-.34, -1, .34, 1), box(-1, -.34, 1, .34)]), TOM, HOEYRE),
    "Potency": lambda: (FLAMME, sti("M0,.02 L.42,.5 H.17 V.86 H-.17 V.5 H-.42Z"), HOEYRE),
    "Fusion": fusion,
    "CritChance": lambda: (unary_union([sirkel(0, 0, .9).difference(sirkel(0, 0, .62)), sirkel(0, 0, .2), *[roter(box(-.13, -1.24, .13, -.44), 90 * n) for n in range(4)]]), TOM, HOEYRE),
    "CritDamage": lambda: (Polygon([(r * math.sin(math.pi * n / 8), -r * math.cos(math.pi * n / 8)) for n in range(16) for r in ((1.24, .8)[n % 2],)]), sti("M0,-.58 L.44,-.06 H.18 V.5 H-.18 V-.06 H-.44Z"), HOEYRE),
    "Fire": lambda: (FLAMME, sti("M.04,.1 C.12,.34 .36,.44 .36,.68 C.36,.88 .2,.98 0,.98 C-.2,.98 -.36,.88 -.36,.68 C-.36,.44 -.04,.36 .04,.1Z"), HOEYRE),
    "Sound": lambda: (unary_union([box((n - 2) * .46 - .11, .035 - h, (n - 2) * .46 + .11, h - .035).buffer(.035) for n, h in enumerate((.34, .72, 1.08, .6, .3))]), TOM, HOEYRE),
    "Bloom": bloom,
    "Water": lambda: (sti("M0,-1.16 C.2,-.7 .82,-.2 .82,.34 C.82,.82 .44,1.1 0,1.1 C-.44,1.1 -.82,.82 -.82,.34 C-.82,-.2 -.2,-.7 0,-1.16Z"), sti("M-.58,.34 C-.58,.64 -.34,.86 -.08,.88 L-.08,.7 C-.26,.68 -.4,.54 -.4,.34Z"), HOEYRE),
    "Time": lambda: (unary_union([box(-.82, -1.12, .82, -.88), box(-.82, .88, .82, 1.12), sti("M-.64,-.72 H.64 C.64,-.3 .16,-.18 .13,0 C.16,.18 .64,.3 .64,.72 H-.64 C-.64,.3 -.16,.18 -.13,0 C-.16,-.18 -.64,-.3 -.64,-.72Z")]), sti("M-.44,-.62 H.44 C.4,-.46 .32,-.38 .24,-.31 H-.24 C-.32,-.38 -.4,-.46 -.44,-.62Z"), HOEYRE),
    "Gravity": gravity,
    "Magnetism": magnetism,
    "Ink": lambda: (unary_union([sti("M-.62,.72 C-.66,.2 -.4,-.36 .1,-.76 C.4,-1 .72,-1.12 1.06,-1.16 C1.06,-.7 .94,-.3 .62,.04 C.3,.4 -.16,.6 -.62,.72Z"), sti("M-.98,.92 C-.4,.84 .3,.82 .98,.92 V1.12 C.3,1.02 -.4,1.04 -.98,1.12Z")]), sti("M-.72,.78 L.5,-.7 L.6,-.6 L-.58,.86Z"), sti("M-.65,.75 L1.06,-1.16 L2,-1 L2,2 L0,2 L0,.8Z")),
}


def deler(form):
    form = form.simplify(.006)
    return [d for d in (form.geoms if isinstance(form, MultiPolygon) else [form] if isinstance(form, Polygon) else [g for g in form.geoms if isinstance(g, Polygon)]) if d.area > .002]


def lag(form):
    """Punkter, trekanter og kantene (lengden paa hver ring)."""
    punkter, trekanter, kanter = [], [], []
    for flate in deler(form):
        # Formen ligger til venstre for hver kant, saa den myke kanten kan legges paa hoeyre side.
        flate = orient(flate)
        ringer = [np.array(r.coords[:-1]) for r in (flate.exterior, *flate.interiors)]
        ender = np.cumsum([len(r) for r in ringer]).astype(np.uint32)
        alle = np.concatenate(ringer)
        flater = mapbox_earcut.triangulate_float64(alle, ender)
        areal = sum(abs(np.cross(*(np.append(alle[flater[n + k]] - alle[flater[n]], 0) for k in (1, 2)))[2]) / 2 for n in range(0, len(flater), 3))
        assert abs(areal - flate.area) < .001, "trekantene dekker ikke formen"
        trekanter += [int(f) + len(punkter) for f in flater]
        kanter += [len(r) for r in ringer]
        punkter += [tuple(p) for p in alle]
    return punkter, trekanter, kanter


def main():
    mappe = Path(__file__).resolve().parent.parent
    ut = ["// Laget av Verktoy/lag_tegn.py. Endre tegnene der.", ""]
    tabell, svg = [], []
    tall = lambda v: f"{v:.3f}".rstrip("0").rstrip(".") if "." in f"{v:.3f}" else f"{v:.3f}"
    kommatall = lambda v: (lambda t: ("0" if t in ("-0", "") else t))(tall(v))
    for plass, (navn, oppskrift) in enumerate(TEGN.items()):
        form, snitt, skygge = oppskrift()
        if navn == "Ink":
            # Spissen gikk ut i kanten av ruteren.
            form, snitt, skygge = (affinity.scale(f, .9, .9, origin=(0, 0)) for f in (form, snitt, skygge))
        hel = form.buffer(.035, 4).difference(snitt)
        moerk = hel.intersection(skygge)
        assert max(map(abs, hel.bounds)) < 1.52, navn
        rad = []
        for lagnavn, flate in (("Light", hel), ("Shade", moerk)):
            punkter, trekanter, kanter = lag(flate)
            assert len(punkter) < 400, (navn, len(punkter))
            ut.append(f"const float {navn}{lagnavn}Points[] = {{ {', '.join((lambda t: t + 'f' if '.' in t else t + '.f')(kommatall(v)) for p in punkter for v in p)} }};")
            ut.append(f"const uint16 {navn}{lagnavn}Faces[] = {{ {', '.join(map(str, trekanter))} }};")
            ut.append(f"const uint16 {navn}{lagnavn}Rings[] = {{ {', '.join(map(str, kanter))} }};")
            rad.append(f"{{ {navn}{lagnavn}Points, {navn}{lagnavn}Faces, {navn}{lagnavn}Rings }}")
            farge = "#F2D08A" if lagnavn == "Light" else "#D29A4B"
            for n in range(0, len(trekanter), 3):
                svg.append((plass, farge, [punkter[t] for t in trekanter[n:n + 3]]))
        tabell.append(f"\t{{ TEXT(\"{navn}\"), {', '.join(rad)} }},")
    ut += ["", "const FSign Signs[] = {", *tabell, "};", ""]
    (mappe / "Source/Hordespill/Meny/TegnData.inl").write_text("\n".join(ut), encoding="utf-8", newline="\n")
    if len(sys.argv) > 1:
        # Til aa se over: alle tegnene i to stoerrelser.
        linjer = ['<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="780" style="background:#15172B">']
        for plass, farge, tre in svg:
            for stor, x, y in ((66, 100 + 200 * (plass % 8), 110 + 260 * (plass // 8)), (13, 100 + 200 * (plass % 8), 225 + 260 * (plass // 8))):
                linjer.append(f'<path fill="{farge}" stroke="{farge}" stroke-width=".6" d="M{" L".join(f"{x + stor * px:.2f},{y + stor * py:.2f}" for px, py in tre)}Z"/>')
        Path(sys.argv[1]).write_text("\n".join([*linjer, "</svg>"]), encoding="utf-8")


main()
