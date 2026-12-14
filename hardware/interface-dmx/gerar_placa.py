#!/usr/bin/env python3
"""Gera a placa de interface DMX do Ilumina.

A placa recebe o chicote de 3 fios do módulo XLR "entrada e saída DMX"
(XLR macho IN + XLR fêmea OUT já ligados em paralelo numa plaquinha) e
entrega o sinal ao ESP32 por um MAX485 que só escuta.

Placa de face simples (cobre só embaixo), componentes PTH, 48 x 36 mm.
Saídas, na pasta deste script:

  gerber/            Gerbers RS-274X + furação Excellon, para fábrica (1 camada)
  ilumina-dmx-gerber.zip
  cobre-bottom-1x1.svg  arte do cobre em escala 1:1, para transferência térmica
  montagem.svg          vista de cima: componentes, ligações e rótulos

Sem dependências além da biblioteca padrão do Python. Antes de escrever os
arquivos, roda uma verificação de regras (folga entre redes e conectividade);
se falhar, não escreve nada.

    python3 gerar_placa.py
"""

from __future__ import annotations

import math
import sys
import zipfile
from dataclasses import dataclass, field
from pathlib import Path

OUT = Path(__file__).resolve().parent
BOARD_W = 48.0
BOARD_H = 36.0
MIN_CLEARANCE = 0.5  # mm entre cobre de redes diferentes
NAME = "ilumina-dmx"

# --------------------------------------------------------------------------
# Modelo


@dataclass
class Pad:
    ref: str
    pin: str
    x: float
    y: float
    dia: float
    drill: float
    net: str
    square: bool = False


@dataclass
class Track:
    net: str
    width: float
    points: list[tuple[float, float]]


@dataclass
class Hole:
    x: float
    y: float
    dia: float
    label: str


@dataclass
class Component:
    ref: str
    value: str
    outline: tuple[float, float, float, float]  # x0, y0, x1, y1
    label_at: tuple[float, float]
    pads: list[Pad] = field(default_factory=list)
    wire: bool = False  # jumper de fio: desenhado como linha entre os pads


pads: list[Pad] = []
tracks: list[Track] = []
holes: list[Hole] = []
components: list[Component] = []


def comp(ref, value, outline, label_at):
    c = Component(ref, value, outline, label_at)
    components.append(c)
    return c


def pad(c: Component, pin, x, y, net, dia=1.8, drill=0.8, square=False):
    p = Pad(c.ref, str(pin), x, y, dia, drill, net, square)
    c.pads.append(p)
    pads.append(p)
    return p


def track(net, *points, width=0.8):
    tracks.append(Track(net, width, list(points)))


# --------------------------------------------------------------------------
# Placa
#
# Redes:
#   SH   pino 1 do XLR (comum/malha) -> W1 -> GND
#   DM   Data−, pino 2 do XLR -> MAX485 B (7)
#   DP   Data+, pino 3 do XLR -> MAX485 A (6)
#   GND  terra da placa e do ESP32
#   VCC  5 V
#   RO   saída do receptor (5 V)
#   RX   RO dividido para 3,0 V -> GPIO16 do ESP32
#   TERM entre R3 (120 Ω) e o jumper JP1

# Furos de fixação M3
holes += [
    Hole(3.5, 3.5, 3.2, "M3"), Hole(44.5, 3.5, 3.2, "M3"),
    Hole(3.5, 32.5, 3.2, "M3"), Hole(44.5, 32.5, 3.2, "M3"),
]

# U1: MAX485 DIP-8, chanfro para cima. Coluna esquerda 1..4 de cima para baixo,
# coluna direita 8..5 de cima para baixo.
UL, UR = 22.0, 29.62
row = [22.0, 19.46, 16.92, 14.38]
u1 = comp("U1", "MAX485 (DIP-8, em soquete)", (20.3, 12.9, 31.32, 23.5), (25.81, 11.2))
pad(u1, 1, UL, row[0], "RO", square=True)
pad(u1, 2, UL, row[1], "GND")   # /RE = 0: receptor sempre ligado
pad(u1, 3, UL, row[2], "GND")   # DE  = 0: driver sempre desligado
pad(u1, 4, UL, row[3], "GND")   # DI  sem uso
pad(u1, 5, UR, row[3], "GND")
pad(u1, 6, UR, row[2], "DP")    # A
pad(u1, 7, UR, row[1], "DM")    # B
pad(u1, 8, UR, row[0], "VCC")

# J1: chicote do módulo XLR (1 comum, 2 Data−, 3 Data+), passo 2,54 mm.
# Serve barra de pinos, conector JST XH de 3 vias ou os fios soldados direto.
j1 = comp("J1", "chicote XLR: 1 comum, 2 D−, 3 D+", (40.8, 15.7, 43.2, 23.2), (45.4, 18.9))
pad(j1, 1, 42.0, 22.0, "SH", dia=1.9, drill=1.0, square=True)
pad(j1, 2, 42.0, row[1], "DM", dia=1.9, drill=1.0)
pad(j1, 3, 42.0, row[2], "DP", dia=1.9, drill=1.0)

# R1 2k2 (série) e R2 3k3 (para GND): RO de 5 V vira 3,0 V no GPIO16
r1 = comp("R1", "2k2", (7.0, 24.5, 18.8, 26.4), (13.0, 27.4))
pad(r1, 1, 18.0, 25.46, "RO")
pad(r1, 2, 7.84, 25.46, "RX")
r2 = comp("R2", "3k3", (6.84, 10.0, 8.84, 21.8), (10.4, 16.0))
pad(r2, 1, 7.84, 21.0, "RX")
pad(r2, 2, 7.84, 10.84, "GND")

# J3: fios para o ESP32 (5V, RX -> GPIO16, GND)
j3 = comp("J3", "ESP32: 5V RX(GPIO16) GND", (2.8, 21.7, 5.2, 29.2), (4.0, 30.6))
pad(j3, "5V", 4.0, 28.0, "VCC", dia=1.9, drill=1.0, square=True)
pad(j3, "RX", 4.0, 25.46, "RX", dia=1.9, drill=1.0)
pad(j3, "GND", 4.0, 22.92, "GND", dia=1.9, drill=1.0)

# C1 100 nF entre 5 V e GND, junto do pino 8
c1 = comp("C1", "100nF", (26.2, 24.8, 30.5, 26.2), (28.35, 27.0))
pad(c1, 1, UR, 25.5, "VCC", square=True)
pad(c1, 2, 27.08, 25.5, "GND")

# R3 120 Ω + JP1: terminação, só se o Ilumina for o último aparelho da linha.
# R3 passa por cima da trilha de Data+.
r3 = comp("R3", "120R", (35.0, 8.5, 37.0, 20.3), (34.0, 13.0))
pad(r3, 1, 36.0, row[1], "DM")
pad(r3, 2, 36.0, 9.3, "TERM")
jp1 = comp("JP1", "TERM (jumper)", (38.3, 8.1, 43.2, 10.5), (40.73, 6.6))
pad(jp1, 1, 39.46, 9.3, "TERM", dia=1.9, drill=1.0, square=True)
pad(jp1, 2, 42.0, 9.3, "DP", dia=1.9, drill=1.0)

# W1: fio isolado do pino 1 (comum) ao GND, por cima da placa
w1 = comp("W1", "comum-GND (fio)", (0, 0, 0, 0), (36.0, 26.6))
w1.wire = True
pad(w1, 1, 42.0, 25.5, "SH")
pad(w1, 2, 25.81, 24.3, "GND")  # fora do corpo do soquete

# --- Trilhas -------------------------------------------------------------

# Barramento DMX: J1 -> MAX485, com a terminação no meio
track("DM", (UR, row[1]), (42.0, row[1]))
track("DP", (UR, row[2]), (42.0, row[2]))
track("TERM", (36.0, 9.3), (39.46, 9.3))
track("DP", (42.0, 9.3), (42.0, row[2]))
track("SH", (42.0, 22.0), (42.0, 25.5))

# RO -> R1 -> RX -> J3 e R2
track("RO", (UL, row[0]), (UL, 25.46), (18.0, 25.46))
track("RX", (7.84, 25.46), (4.0, 25.46))
track("RX", (7.84, 25.46), (7.84, 21.0))

# GND: barramento em y = 8 e ramos
track("GND", (4.0, 22.92), (4.0, 8.0), (UR, 8.0), (UR, row[3]))
track("GND", (7.84, 10.84), (7.84, 8.0))
track("GND", (UL, row[1]), (UL, 8.0))
track("GND", (27.08, 25.5), (25.81, 25.5), (25.81, 8.0))

# VCC: J3.5V -> topo -> pino 8, passando por C1
track("VCC", (4.0, 28.0), (UR, 28.0), (UR, row[0]))


# --------------------------------------------------------------------------
# Verificação (DRC simples + conectividade)


def seg_point_dist(ax, ay, bx, by, px, py):
    dx, dy = bx - ax, by - ay
    if dx == dy == 0:
        return math.hypot(px - ax, py - ay)
    t = max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / (dx * dx + dy * dy)))
    return math.hypot(px - (ax + t * dx), py - (ay + t * dy))


def seg_seg_dist(a, b, c, d):
    def ccw(p, q, r):
        return (r[1] - p[1]) * (q[0] - p[0]) - (q[1] - p[1]) * (r[0] - p[0])

    d1, d2 = ccw(c, d, a), ccw(c, d, b)
    d3, d4 = ccw(a, b, c), ccw(a, b, d)
    if ((d1 > 0) != (d2 > 0)) and ((d3 > 0) != (d4 > 0)) and 0 not in (d1, d2, d3, d4):
        return 0.0
    return min(
        seg_point_dist(*a, *b, *c), seg_point_dist(*a, *b, *d),
        seg_point_dist(*c, *d, *a), seg_point_dist(*c, *d, *b),
    )


@dataclass
class Shape:
    net: str
    kind: str  # "pad" (redondo) | "sq" (quadrado, r = meio lado) | "seg"
    data: tuple
    r: float
    name: str


def shapes() -> list[Shape]:
    out = [Shape(p.net, "sq" if p.square else "pad", (p.x, p.y), p.dia / 2, f"{p.ref}.{p.pin}")
           for p in pads]
    for i, t in enumerate(tracks):
        for a, b in zip(t.points, t.points[1:]):
            out.append(Shape(t.net, "seg", (a, b), t.width / 2, f"trilha {t.net}#{i}"))
    return out


def rect_point_dist(cx, cy, h, px, py):
    dx = max(abs(px - cx) - h, 0.0)
    dy = max(abs(py - cy) - h, 0.0)
    return math.hypot(dx, dy)


def rect_seg_dist(cx, cy, h, a, b):
    corners = [(cx - h, cy - h), (cx + h, cy - h), (cx + h, cy + h), (cx - h, cy + h)]
    if rect_point_dist(cx, cy, h, *a) == 0 or rect_point_dist(cx, cy, h, *b) == 0:
        return 0.0
    edges = list(zip(corners, corners[1:] + corners[:1]))
    return min(
        [rect_point_dist(cx, cy, h, *a), rect_point_dist(cx, cy, h, *b)]
        + [seg_seg_dist(a, b, e0, e1) for e0, e1 in edges]
    )


def gap(s1: Shape, s2: Shape) -> float:
    # pad quadrado: kind "sq", r = meio lado
    if s2.kind == "sq" and s1.kind != "sq":
        s1, s2 = s2, s1
    if s1.kind == "sq":
        cx, cy = s1.data
        if s2.kind == "seg":
            return rect_seg_dist(cx, cy, s1.r, *s2.data) - s2.r
        if s2.kind == "pad":
            return rect_point_dist(cx, cy, s1.r, *s2.data) - s2.r
        # quadrado com quadrado
        dx = max(abs(s2.data[0] - cx) - s1.r - s2.r, 0.0)
        dy = max(abs(s2.data[1] - cy) - s1.r - s2.r, 0.0)
        if dx == 0 and dy == 0:
            return -1.0
        return math.hypot(dx, dy)
    if s1.kind == "pad" and s2.kind == "pad":
        d = math.dist(s1.data, s2.data)
    elif s1.kind == "pad":
        d = seg_point_dist(*s2.data[0], *s2.data[1], *s1.data)
    elif s2.kind == "pad":
        d = seg_point_dist(*s1.data[0], *s1.data[1], *s2.data)
    else:
        d = seg_seg_dist(*s1.data, *s2.data)
    return d - s1.r - s2.r


def check() -> list[str]:
    errors = []
    ss = shapes()

    # folga entre redes diferentes
    for i, a in enumerate(ss):
        for b in ss[i + 1:]:
            if a.net != b.net:
                g = gap(a, b)
                if g < MIN_CLEARANCE:
                    errors.append(f"folga {g:.2f} mm entre {a.name} ({a.net}) e {b.name} ({b.net})")

    # conectividade: cada rede deve ser um único bloco de cobre
    parent = list(range(len(ss)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for i, a in enumerate(ss):
        for j in range(i + 1, len(ss)):
            b = ss[j]
            if a.net == b.net and gap(a, b) <= 1e-6:
                parent[find(i)] = find(j)
    for net in sorted({s.net for s in ss}):
        roots = {find(i) for i, s in enumerate(ss) if s.net == net}
        if len(roots) != 1:
            names = [s.name for i, s in enumerate(ss) if s.net == net and s.kind == "pad"]
            errors.append(f"rede {net} partida em {len(roots)} blocos: {names}")

    # furos sem cobre longe do cobre e da borda
    for h in holes:
        for s in ss:
            g = gap(Shape("", "pad", (h.x, h.y), h.dia / 2, h.label), s)
            if g < MIN_CLEARANCE:
                errors.append(f"furo {h.label} ({h.x},{h.y}) a {g:.2f} mm de {s.name}")
    for s in ss:
        pts = list(s.data) if s.kind == "seg" else [s.data]
        reach = s.r * math.sqrt(2) if s.kind == "sq" else s.r
        for x, y in pts:
            if min(x, y, BOARD_W - x, BOARD_H - y) - reach < 1.0:
                errors.append(f"{s.name} a menos de 1 mm da borda")
    return errors


# --------------------------------------------------------------------------
# Gerber / Excellon


def gnum(v: float) -> str:
    return str(int(round(v * 1_000_000)))


class Gerber:
    def __init__(self, function: str, polarity: str = "Positive"):
        self.lines = [
            "%TF.GenerationSoftware,Ilumina,gerar_placa.py,1*%",
            f"%TF.FileFunction,{function}*%",
            f"%TF.FilePolarity,{polarity}*%",
            "%FSLAX46Y46*%",
            "%MOMM*%",
            "%LPD*%",
        ]
        self.apertures: dict[tuple, int] = {}
        self.body: list[str] = []
        self.current = None

    def _ap(self, kind: str, *size: float) -> int:
        key = (kind, *[round(s, 4) for s in size])
        if key not in self.apertures:
            code = 10 + len(self.apertures)
            self.apertures[key] = code
            dims = "X".join(f"{s:.4f}" for s in size)
            self.lines.append(f"%ADD{code}{kind},{dims}*%")
        return self.apertures[key]

    def _select(self, code: int):
        if self.current != code:
            self.body.append(f"D{code}*")
            self.current = code

    def flash(self, x, y, dia, square=False):
        self._select(self._ap("R", dia, dia) if square else self._ap("C", dia))
        self.body.append(f"X{gnum(x)}Y{gnum(y)}D03*")

    def path(self, points, width):
        self._select(self._ap("C", width))
        (x0, y0), *rest = points
        self.body.append(f"X{gnum(x0)}Y{gnum(y0)}D02*")
        for x, y in rest:
            self.body.append(f"X{gnum(x)}Y{gnum(y)}D01*")

    def text(self) -> str:
        return "\n".join(self.lines + ["G01*"] + self.body + ["M02*"]) + "\n"


def notch_points():
    """Chanfro do U1: um V no meio da borda de cima do contorno."""
    x0, _, x1, y1 = u1.outline
    xm = (x0 + x1) / 2
    return [(xm - 1.2, y1), (xm, y1 - 0.9), (xm + 1.2, y1)]


def outline_points(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)]


def write_gerbers() -> list[Path]:
    gdir = OUT / "gerber"
    gdir.mkdir(exist_ok=True)
    files = []

    cu = Gerber("Copper,L1,Bot")
    for t in tracks:
        cu.path(t.points, t.width)
    for p in pads:
        cu.flash(p.x, p.y, p.dia, p.square)
    files.append((f"{NAME}-B_Cu.gbl", cu))

    mask = Gerber("Soldermask,Bot", "Negative")
    for p in pads:
        mask.flash(p.x, p.y, p.dia + 0.2, p.square)
    files.append((f"{NAME}-B_Mask.gbs", mask))

    silk = Gerber("Legend,Top")
    for c in components:
        if c.wire:
            silk.path([(p.x, p.y) for p in c.pads], 0.15)
        else:
            silk.path(outline_points(*c.outline), 0.15)
    # marca de pino 1 do U1 (chanfro)
    silk.path(notch_points(), 0.15)
    files.append((f"{NAME}-F_Silkscreen.gto", silk))

    edge = Gerber("Profile,NP")
    edge.path(outline_points(0, 0, BOARD_W, BOARD_H), 0.1)
    files.append((f"{NAME}-Edge_Cuts.gm1", edge))

    written = []
    for fname, g in files:
        path = gdir / fname
        path.write_text(g.text(), encoding="ascii")
        written.append(path)

    def drill_file(name, items, plated):
        tools: dict[float, list[tuple[float, float]]] = {}
        for x, y, d in items:
            tools.setdefault(round(d, 2), []).append((x, y))
        lines = ["M48", "; Ilumina interface DMX", "FMAT,2", "METRIC,TZ",
                 f"; #@! TF.FileFunction,{'Plated' if plated else 'NonPlated'},1,2,{'PTH' if plated else 'NPTH'}"]
        for i, d in enumerate(sorted(tools), start=1):
            lines.append(f"T{i}C{d:.2f}")
        lines.append("%")
        lines.append("G05")
        for i, d in enumerate(sorted(tools), start=1):
            lines.append(f"T{i}")
            for x, y in tools[d]:
                lines.append(f"X{x:.3f}Y{y:.3f}")
        lines.append("M30")
        path = gdir / name
        path.write_text("\n".join(lines) + "\n", encoding="ascii")
        written.append(path)

    drill_file(f"{NAME}-PTH.drl", [(p.x, p.y, p.drill) for p in pads], True)
    drill_file(f"{NAME}-NPTH.drl", [(h.x, h.y, h.dia) for h in holes], False)

    zpath = OUT / f"{NAME}-gerber.zip"
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_DEFLATED) as z:
        for p in written:
            z.write(p, p.name)
    return written + [zpath]


# --------------------------------------------------------------------------
# SVG

def sx(x):
    return f"{x:.3f}"


def sy(y):
    return f"{BOARD_H - y:.3f}"


def svg_copper(color="#000", hole_color="#fff") -> list[str]:
    out = []
    for t in tracks:
        pts = " ".join(f"{sx(x)},{sy(y)}" for x, y in t.points)
        out.append(f'<polyline points="{pts}" fill="none" stroke="{color}" '
                   f'stroke-width="{t.width}" stroke-linecap="round" stroke-linejoin="round"/>')
    for p in pads:
        if p.square:
            h = p.dia / 2
            out.append(f'<rect x="{sx(p.x - h)}" y="{sy(p.y + h)}" width="{p.dia}" '
                       f'height="{p.dia}" fill="{color}"/>')
        else:
            out.append(f'<circle cx="{sx(p.x)}" cy="{sy(p.y)}" r="{p.dia / 2}" fill="{color}"/>')
    # furo-guia de 0,6 mm no centro dos pads: ajuda a centralizar a broca
    for p in pads:
        out.append(f'<circle cx="{sx(p.x)}" cy="{sy(p.y)}" r="0.3" fill="{hole_color}"/>')
    return out


def write_copper_svg() -> Path:
    body = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{BOARD_W}mm" height="{BOARD_H}mm" '
        f'viewBox="0 0 {BOARD_W} {BOARD_H}">',
        '<!-- Cobre (lado de baixo) visto de cima, escala 1:1. Imprimir SEM espelhar e SEM ajustar à página. -->',
        f'<rect x="0" y="0" width="{BOARD_W}" height="{BOARD_H}" fill="#fff" stroke="#000" stroke-width="0.1"/>',
    ]
    body += svg_copper()
    for h in holes:
        body.append(f'<circle cx="{sx(h.x)}" cy="{sy(h.y)}" r="{h.dia / 2}" fill="none" '
                    f'stroke="#000" stroke-width="0.1"/>')
    body.append("</svg>")
    path = OUT / "cobre-bottom-1x1.svg"
    path.write_text("\n".join(body) + "\n", encoding="utf-8")
    return path


PIN_LABELS = {
    ("J1", "1"): "1 comum", ("J1", "2"): "2 D−", ("J1", "3"): "3 D+",
    ("J3", "5V"): "5V", ("J3", "RX"): "RX", ("J3", "GND"): "GND",
}


def write_assembly_svg() -> Path:
    scale = 10  # 1 mm = 10 px
    m = 14  # margem em mm
    W, H = BOARD_W + 2 * m + 12, BOARD_H + 2 * m + 6
    body = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{W * scale}" height="{H * scale}" '
        f'viewBox="{-m} {-m} {W} {H}" font-family="sans-serif">',
        f'<rect x="{-m}" y="{-m}" width="{W}" height="{H}" fill="#fff"/>',
        f'<rect x="0" y="0" width="{BOARD_W}" height="{BOARD_H}" rx="1" fill="#e9f2e3" '
        f'stroke="#333" stroke-width="0.2"/>',
    ]
    # cobre visto por transparência
    body.append('<g opacity="0.55">')
    body += svg_copper(color="#c98b3b", hole_color="#e9f2e3")
    body.append("</g>")
    for h in holes:
        body.append(f'<circle cx="{sx(h.x)}" cy="{sy(h.y)}" r="{h.dia / 2}" fill="#fff" '
                    f'stroke="#333" stroke-width="0.15"/>')
    # contornos e rótulos
    for c in components:
        if c.wire:
            a, b = c.pads
            body.append(f'<line x1="{sx(a.x)}" y1="{sy(a.y)}" x2="{sx(b.x)}" y2="{sy(b.y)}" '
                        f'stroke="#1f3a93" stroke-width="0.35" stroke-dasharray="0.8 0.5"/>')
            lx, ly = c.label_at
            body.append(f'<text x="{sx(lx)}" y="{sy(ly)}" font-size="1.5" fill="#1f3a93" '
                        f'text-anchor="middle" font-weight="bold">{c.ref}</text>')
            continue
        x0, y0, x1, y1 = c.outline
        body.append(f'<rect x="{sx(x0)}" y="{sy(y1)}" width="{x1 - x0:.3f}" height="{y1 - y0:.3f}" '
                    f'fill="none" stroke="#1f3a93" stroke-width="0.2"/>')
        lx, ly = c.label_at
        body.append(f'<text x="{sx(lx)}" y="{sy(ly)}" font-size="1.5" fill="#1f3a93" '
                    f'text-anchor="middle" font-weight="bold">{c.ref}</text>')
    # chanfro do U1 (pino 1 à esquerda, em cima)
    (ax, ay), (bx, by), (cx, cy) = notch_points()
    body.append(f'<path d="M {sx(ax)} {sy(ay)} L {sx(bx)} {sy(by)} L {sx(cx)} {sy(cy)}" '
                f'fill="none" stroke="#1f3a93" stroke-width="0.2"/>')
    for (ref, pin), text in PIN_LABELS.items():
        p = next(p for p in pads if p.ref == ref and p.pin == pin)
        if ref == "J1":
            body.append(f'<text x="{sx(BOARD_W + 1.5)}" y="{sy(p.y - 0.4)}" font-size="1.2">{text}</text>')
        else:
            body.append(f'<text x="{sx(-1.5)}" y="{sy(p.y - 0.4)}" font-size="1.2" text-anchor="end">{text}</text>')
    # pino 1 do U1
    u = next(p for p in pads if p.ref == "U1" and p.pin == "1")
    body.append(f'<text x="{sx(u.x - 1.4)}" y="{sy(u.y - 0.4)}" font-size="1.0" text-anchor="end">1</text>')

    body.append(f'<text x="{BOARD_W + 1.5}" y="{sy(row[0] + 4)}" font-size="1.6" font-weight="bold">'
                f'chicote do módulo XLR</text>')
    body.append(f'<text x="-1.5" y="{sy(31)}" font-size="1.6" font-weight="bold" '
                f'text-anchor="end">ESP32</text>')

    parts = [f"{c.ref} {c.value}" for c in components if c.ref not in ("J1", "J2")]
    notes = [
        "Vista de cima (lado dos componentes). Cobre embaixo, visto por transparência.",
        "   ".join(parts[:3]),
        "   ".join(parts[3:6]),
        "   ".join(parts[6:]),
        "JP1 com jumper = terminação 120 Ω (só no último aparelho da linha). W1 = fio comum–GND.",
    ]
    for i, n in enumerate(notes):
        body.append(f'<text x="0" y="{BOARD_H + 4 + i * 2.2}" font-size="1.3" fill="#333">{n}</text>')
    body.append("</svg>")
    path = OUT / "montagem.svg"
    path.write_text("\n".join(body) + "\n", encoding="utf-8")
    return path


def main() -> int:
    errors = check()
    if errors:
        print("Verificação falhou:", file=sys.stderr)
        for e in errors:
            print("  -", e, file=sys.stderr)
        return 1
    written = write_gerbers() + [write_copper_svg(), write_assembly_svg()]
    print(f"Verificação ok: {len(pads)} pads, {sum(len(t.points) - 1 for t in tracks)} segmentos, "
          f"folga mínima {MIN_CLEARANCE} mm.")
    for p in written:
        print(" ", p.relative_to(OUT))
    return 0


if __name__ == "__main__":
    sys.exit(main())
