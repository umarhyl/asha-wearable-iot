"""ASHA casing 'kotak' versi M (ukuranmu) -- tutup geser, tanpa baut, tanpa sekat; komponen dilem tembak.
Mengikuti tata letak opsi A2 (asha_component_layout.py).

Models (cad run asha_case.py):
  case_body        : badan. Cetak lantai di bawah; support dari bed di bawah bantalan sensor.
  case_lid         : tutup geser (posisi dipakai).
  case_assembly    : badan + tutup + semua komponen + ujung tali 22 mm
  case_exploded    : sama, diurai
  case_print_plate : plat cetak (badan + tutup terbalik)

Sumbu: X = searah tali (kaki tali di -X/+X), Y = searah lengan (+Y = sisi tangan, -Y = sisi siku),
Z naik; Z = 0 = bawah lantai, bantalan sensor menonjol sampai Z = -1 (menempel kulit).

Tanpa sekat: yang ada hanya cekungan sensor, lubang tembus motor (dengan bibir penahan), dudukan button/saklar,
dan 2 tiang penyangga ESP32. Baterai/MPU/TP4056 dilem di atas motor & sensor (RISERS = False).
"""

import build123d as bd
from cad import model

_C, _MIN = bd.Align.CENTER, bd.Align.MIN

IL = model.param("inner_length", 48.5, min=46, max=54, step=0.5, unit="mm")     # X, searah tali
IW = model.param("inner_width", 44.2, min=42, max=50, step=0.1, unit="mm")      # Y, searah lengan
WALL = model.param("wall", 2.0, min=1.8, max=3, step=0.1, unit="mm")
FLOOR = model.param("floor", 1.6, min=1.2, max=3, step=0.1, unit="mm")
CORNER_R = model.param("corner_r", 4.0, min=3.5, max=5, step=0.5, unit="mm")
LID_T = model.param("lid_t", 1.4, min=1.0, max=2.5, step=0.1, unit="mm")
FIT = model.param("fit", 0.4, min=0.1, max=0.7, step=0.05, unit="mm")            # celah tutup geser
CLR = model.param("pocket_clearance", 0.8, min=0.4, max=1.2, step=0.1, unit="mm")
PAD_H = model.param("sensor_pad_h", 1.0, min=0.6, max=1.5, step=0.1, unit="mm")
Z1 = model.param("layer1_z", 5.0, min=4.5, max=6.5, step=0.1, unit="mm")          # bawah baterai/MPU/TP4056
WIRE_GAP = model.param("wire_gap", 2.0, min=1.0, max=4.0, step=0.1, unit="mm")    # ruang kabel di atas lapis 1
TOP_GAP = model.param("top_gap", 2.5, min=1.8, max=4.0, step=0.1, unit="mm")      # papan ESP -> bawah tutup
LUG_GAP = model.param("lug_gap", 22.0, min=18, max=24, step=0.1, unit="mm")
EAR_T = model.param("ear_t", 3.0, min=2, max=4, step=0.1, unit="mm")
EAR_OUT = model.param("ear_reach", 3.5, min=2.5, max=6, step=0.1, unit="mm")
EAR_H = model.param("ear_h", 5.0, min=5, max=8, step=0.1, unit="mm")
SPRING_HOLE_D = model.param("spring_hole_d", 1.2, min=0.8, max=2, step=0.05, unit="mm")
SPRING_HOLE_DEPTH = model.param("spring_hole_depth", 1.5, min=0.8, max=2.4, step=0.05, unit="mm")
BTN_HOLE_D = model.param("button_hole_d", 4.4, min=3.6, max=5.5, step=0.1, unit="mm")
OLED_W = model.param("oled_window_x", 9.0, min=6, max=14, step=0.5, unit="mm")
OLED_H = model.param("oled_window_y", 12.5, min=8, max=16, step=0.5, unit="mm")   # sisi panjang searah lengan
OLED_BEVEL = model.param("oled_bevel", 0.9, min=0, max=1.2, step=0.1, unit="mm")
MOTOR_HOLE_D = model.param("motor_hole_d", 8.4, min=6, max=9.4, step=0.1, unit="mm")   # lubang tembus motor
MOTOR_LIP = model.param("motor_lip_t", 0.6, min=0.4, max=1.0, step=0.05, unit="mm")      # bibir penahan motor
BTN_RECESS_D = model.param("button_recess_d", 8.0, min=6, max=10, step=0.5, unit="mm")   # cekungan luar di depan tombol
WALL_AT_CTRL = model.param("wall_at_controls", 1.0, min=0.8, max=2.0, step=0.1, unit="mm")  # dinding sisa di depan button/saklar
RISERS = False   # batang penyangga rendah di bawah lapis 1 (dimatikan: rongga kosong, komponen dilem)
GROOVE = 1.0
MARK = ""   # tanpa logo

_AXIS = {"z": (0, 0, 0), "x": (0, 90, 0), "-x": (0, -90, 0), "+y": (-90, 0, 0), "-y": (90, 0, 0)}


# ------------------------------------------------------------------ helpers
def _box(x0, x1, y0, y1, z0, z1):
    x0, x1 = min(x0, x1), max(x0, x1)
    y0, y1 = min(y0, y1), max(y0, y1)
    z0, z1 = min(z0, z1), max(z0, z1)
    return bd.Box(x1 - x0, y1 - y0, z1 - z0, align=(_MIN, _MIN, _MIN)).moved(bd.Location((x0, y0, z0)))


def _cyl(r, h, p, axis="z"):
    return bd.Location(p) * bd.Rotation(*_AXIS[axis]) * bd.Cylinder(r, h, align=(_C, _C, _MIN))


def _rrect(l, w, r, z0, h):
    return bd.extrude(bd.RectangleRounded(l, w, r), h).moved(bd.Location((0, 0, z0)))


def _prism_x(x0, x1, pts):
    """Polygon in (Y, Z), extruded along X from x0 to x1."""
    x0, x1 = min(x0, x1), max(x0, x1)
    s = bd.extrude(bd.Plane.YZ * bd.Polygon(*pts, align=None), x1 - x0)
    return s.moved(bd.Location((x0 - s.bounding_box().min.X, 0, 0)))


def _prism_y(y0, y1, pts):
    """Polygon in (X, Z), extruded along Y from y0 to y1."""
    y0, y1 = min(y0, y1), max(y0, y1)
    s = bd.extrude(bd.Plane.XZ * bd.Polygon(*pts, align=None), y1 - y0)
    return s.moved(bd.Location((0, y0 - s.bounding_box().min.Y, 0)))


def _single(shape, label, color):
    solids = shape.solids()
    if len(solids) != 1:
        info = sorted((round(x.volume, 2), [round(v, 2) for v in (x.bounding_box().min.X, x.bounding_box().max.X,
                       x.bounding_box().min.Y, x.bounding_box().max.Y, x.bounding_box().min.Z, x.bounding_box().max.Z)])
                      for x in solids)
        raise AssertionError(f"{label}: expected one solid, got {len(solids)}: {info[:-1]}")
    s = solids[0]
    s.label, s.color = label, color
    return s


def _tag(s, label, color):
    s.label, s.color = label, color
    return s


# ------------------------------------------------------------------ tata letak (ukuranmu, celah dihitung di sini)
def layout():
    xi, yi, C, F = IL / 2, IW / 2, CLR, FLOOR
    z2 = Z1 + 4.3 + WIRE_GAP                       # bawah lapis 2 (USB-C di bawah papan ESP)
    ez0 = z2 + 3.3                                 # bawah papan ESP
    return {
        "xi": xi, "yi": yi, "z2": z2,
        # lantai
        "max": (-10.5, 10.5, -8.0, 8.0, -PAD_H + 1.55, -PAD_H + 4.0),   # papan 21 (tali) x 16 (lengan), 4 tebal dari muka chip
        "motor_l": (-18.1, 0.0), "motor_r": (18.1, 0.0),               # Ø10 x 3
        # lapis 1
        "lipo": (-xi + C, -xi + C + 21, -yi + C, -yi + C + 33, Z1, Z1 + 4),
        "mpu": (xi - C - 21, xi - C, -yi + C, -yi + C + 12, Z1, Z1 + 4),
        "tp": (xi - 1.5 - 17.3, xi - 1.5, yi - 0.2 - 29.0, yi - 0.2, Z1, Z1 + 1.0),   # PCB; USB-C di ujung +Y
        "btn": (-xi + 2.1, -xi + 2.1 + 7.0, yi - 8.0, yi, Z1, Z1 + 7.0),
        "sw": (-xi + 2.1 + 7.0 + 2 * C, -xi + 2.1 + 7.0 + 2 * C + 8.7, yi - 3.8, yi, Z1 + 1.5, Z1 + 5.1),
        # lapis 2
        "esp": (-13.5, 13.5, -10.5, 10.5, ez0, ez0 + 1.2),
        "zl": ez0 + 1.2 + TOP_GAP,
    }


def zl_():
    return layout()["zl"]


# ------------------------------------------------------------------ tutup geser (dovetail, masuk dari -Y)
def _dovetail(grow, y_from, zl, extra_top=0.0):
    xi, yi = IL / 2, IW / 2
    ri = CORNER_R - WALL
    D = GROOVE + grow
    top = zl + LID_T + extra_top
    rr = lambda z: bd.Plane.XY.offset(z) * bd.RectangleRounded(2 * (xi + D), 2 * (yi + D), ri + GROOVE)
    a = bd.extrude(rr(zl), 0.4)
    b = bd.extrude(rr(zl + 0.4), LID_T - 0.4, taper=45)
    w = xi + D
    pts = [(-w, zl), (w, zl), (w, zl + 0.4), (w - (LID_T - 0.4), zl + LID_T), (w - (LID_T - 0.4), top),
           (-(w - (LID_T - 0.4)), top), (-(w - (LID_T - 0.4)), zl + LID_T), (-w, zl + 0.4)]
    s = a + b + _prism_y(y_from, 0.0, pts)
    if extra_top:
        s = s + _box(-xi + 0.1, xi - 0.1, -yi + 0.1, yi - 0.1, zl, top)
    return s


# ------------------------------------------------------------------ badan
def shell_body():
    L = layout()
    xi, yi, T, F, C = L["xi"], L["yi"], WALL, FLOOR, CLR
    zl = L["zl"]
    H = zl + LID_T
    body = _rrect(IL + 2 * T, IW + 2 * T, CORNER_R, 0, H) - _rrect(IL, IW, CORNER_R - T, F, H)

    # kaki tali di dinding -X / +X (tali searah X), pin sejajar Y
    gi, er = LUG_GAP / 2, EAR_H / 2
    bar_x = xi + T + EAR_OUT
    for sx in (-1, 1):
        for sy in (-1, 1):
            y0 = gi if sy > 0 else -gi - EAR_T
            body = body + _box(sx * (xi + 0.4), sx * bar_x, y0, y0 + EAR_T, 0, EAR_H)
            body = body + _cyl(er, EAR_T, (sx * bar_x, y0, er), "+y")

    mx0, mx1, my0, my1, mz0, mz1 = L["max"]
    add = []
    # bantalan sensor (1 mm, menempel kulit)
    pad0 = bd.Plane.XY.offset(-PAD_H) * bd.RectangleRounded(mx1 - mx0 + 2.4 - 2 * PAD_H, my1 - my0 + 2.4 - 2 * PAD_H, 4.0)
    pad1 = bd.Plane.XY.offset(0.01) * bd.RectangleRounded(mx1 - mx0 + 2.4, my1 - my0 + 2.4, 4.0 + PAD_H)
    add.append(bd.loft([pad0, pad1]))

    # batang penyangga rendah (lantai -> Z1) di bawah baterai, MPU, TP4056 -- bukan sekat, hanya alas
    lx0, lx1, ly0, ly1, *_ = L["lipo"]
    gx0, gx1, gy0, gy1, *_ = L["mpu"]
    tx0, tx1, ty0, ty1, *_ = L["tp"]
    for x0, x1, y0, y1 in ((lx0 + 1, lx1 - 1.5, ly0 + 1, ly0 + 3),            # baterai, ujung siku
                           (lx0 + 1, lx1 - 1.5, -12.5, -10.5),                # baterai, tengah
                           (lx0 + 1, -12.6, 8.0, 10.5),                       # baterai, ujung tangan
                           (gx0 + 1.5, gx1 - 1, gy0 + 1, gy0 + 3),            # MPU
                           (gx0 + 1.5, gx1 - 1, -12.0, -10.3),
                           (12.6, tx1 - 1, 7.0, 9.0),                         # TP4056
                           (tx0 + 1, tx1 - 1, 13.0, 15.0),
                           (tx0 + 1, tx1 - 1, 18.5, 20.5)) if RISERS else ():
        add.append(_box(x0, x1, y0, y1, F - 0.01, Z1))

    # push button: dudukan + penahan belakang; saklar: dudukan
    bx0, bx1, by0, by1, bz0, bz1 = L["btn"]
    add.append(_box(bx0, bx1, by0 + 0.6, yi, F - 0.01, bz0))
    add.append(_box(bx0 + 1.0, bx1 - 1.0, by0 - C - 0.8, by0 - C, F - 0.01, bz0 + 5.0))
    sx0, sx1, sy0, sy1, sz0, sz1 = L["sw"]
    add.append(_box(sx0, sx1, sy0 + 0.4, yi, F - 0.01, sz0))

    # 2 tiang penyangga ESP32 (di tengah sisi panjangnya), kepala-T dengan bawah 45 derajat
    ex0, ex1, ey0, ey1, ez0, ez1 = L["esp"]
    for ya, yb in ((ey0 - 0.9, ey0 + 1.5), (ey1 - 1.5, ey1 + 0.9)):
        add.append(_prism_y(ya, yb, [(-1.2, F - 0.01), (1.2, F - 0.01), (1.2, ez0 - 1.4 - 2.8), (4.0, ez0 - 1.4),
                                      (4.0, ez0), (-4.0, ez0), (-4.0, ez0 - 1.4), (-1.2, ez0 - 1.4 - 2.8)]))
    body = body + add

    cuts = []
    # alur tutup geser di dinding +-X dan +Y, terbuka di -Y (sisi siku)
    cuts.append(_dovetail(0.0, -yi - T - 5, zl, extra_top=1.0))
    yn = -yi - T / 2
    cuts.append(_prism_x(-4.2, 4.2, [(yn - 0.5, zl + 0.01), (yn + 0.5, zl + 0.01), (yn, zl - 0.4)]))
    cuts.append(_prism_x(-4.2, 4.2, [(-yi - T - 0.01, zl + 0.01), (-yi - T + 0.45, zl + 0.01), (-yi - T - 0.01, zl - 0.45)]))
    # sensor MAX30102: cekungan papan, ruang komponen kecil di bawah papan, lubang chip, alur kabel sisi tangan
    cuts.append(_box(mx0 - C, mx1 + C, my0 - C, my1 + C, mz0, F + 0.01))
    cuts.append(_box(mx0 + 2.0, mx1 - 2.0, my0 - C, my1 + C, -PAD_H + 0.45, mz0 + 0.01))
    cuts.append(_box(-2.15, 2.15, -3.3, 3.3, -PAD_H - 1, mz0 + 0.01))
    for xa, xb in ((mx0 - C, -2.0), (2.0, mx1 + C)):
        cuts.append(_box(xa, xb, my1, my1 + C + 3.0, mz0, F + 0.01))
    # motor: lubang tembus ke kulit; bibir 0.6 mm (lebar 1.4) di bawah menahan motor supaya tidak jatuh
    for k in ("motor_l", "motor_r"):
        cx, cy = L[k]
        cuts.append(_cyl(5.0 + C, F - MOTOR_LIP + 0.01, (cx, cy, MOTOR_LIP)))
        cuts.append(_cyl(MOTOR_HOLE_D / 2, F + PAD_H + 2, (cx, cy, -PAD_H - 1)))
    # dinding sisi tangan (+Y): USB-C cas, push button, tuas saklar
    ux = (tx0 + tx1) / 2
    tz1 = Z1 + 1.0
    cuts.append(_box(ux - 4.47 - C, ux + 4.47 + C, yi - 1.0, yi + T + 1, tz1 - C, tz1 + 3.26 + C))   # USB-C + 0.8 tiap sisi
    uz = tz1 + 1.63
    cuts.append(_box(ux - 6.5, ux + 6.5, yi + T - 1.0, yi + T + 1, uz - 3.6, uz + 3.6))
    cuts.append(_cyl(BTN_HOLE_D / 2, T + 2, ((bx0 + bx1) / 2, yi - 0.5, (bz0 + bz1) / 2), "+y"))
    scx, scz = (sx0 + sx1) / 2 + 1.0, (sz0 + sz1) / 2
    cuts.append(_box(scx - 2.3, scx + 2.3, yi - 0.5, yi + T + 1, scz - 1.25, scz + 1.25))
    # dinding di depan button & saklar ditipiskan dari luar (cekungan), supaya tombol/tuas menonjol dan mudah ditekan
    cuts.append(_cyl(BTN_RECESS_D / 2, T - WALL_AT_CTRL + 1, ((bx0 + bx1) / 2, yi + WALL_AT_CTRL, (bz0 + bz1) / 2), "+y"))
    cuts.append(_box(scx - 3.6, scx + 3.6, yi + WALL_AT_CTRL, yi + T + 1, scz - 2.3, scz + 2.3))
    # lubang pin tali
    for sx in (-1, 1):
        for sy in (-1, 1):
            cuts.append(_cyl(SPRING_HOLE_D / 2, SPRING_HOLE_DEPTH + 0.01, (sx * bar_x, sy * (gi - 0.01), er),
                             "+y" if sy > 0 else "-y"))
    # tanda versi di lantai dalam, di bawah baterai (tidak terlihat dari luar)
    if MARK:
        mpl = bd.Plane(origin=(-12.0, -16.0, F), x_dir=(1, 0, 0), z_dir=(0, 0, 1))
        cuts.append(bd.extrude(mpl * bd.Text(MARK, 6.0, font_style=bd.FontStyle.BOLD), amount=-0.4))
    return _single(body - cuts, "shell", "#c0392b")


# ------------------------------------------------------------------ tutup
def lid_body():
    L = layout()
    xi, yi, T = L["xi"], L["yi"], WALL
    zl = L["zl"]
    top = zl + LID_T
    lid = _dovetail(-FIT, -yi - T, zl)
    y_edge = -yi - T
    # lidah lentur + tonjolan klik di ujung siku
    lid = lid - _box(4.0, 4.8, y_edge - 1, y_edge + 9.0, zl - 1, top + 1)
    lid = lid - _box(-4.8, -4.0, y_edge - 1, y_edge + 9.0, zl - 1, top + 1)
    yn = -yi - T / 2
    lid = lid + _prism_x(-3.6, 3.6, [(yn - 0.4, zl + 0.01), (yn + 0.4, zl + 0.01), (yn, zl - 0.32)])
    # alur pegangan jari
    for gy in (y_edge + 1.6, y_edge + 3.0, y_edge + 4.4):
        lid = lid - _prism_x(-12, 12, [(gy - 0.45, top + 0.01), (gy + 0.45, top + 0.01), (gy, top - 0.35)])
    # jendela OLED tepat di tengah, miring keluar
    lid = lid - _box(-OLED_W / 2, OLED_W / 2, -OLED_H / 2, OLED_H / 2, zl - 1, top + 1)
    if OLED_BEVEL > 0:
        f0 = bd.Plane.XY.offset(top - OLED_BEVEL) * bd.Rectangle(OLED_W, OLED_H)
        f1 = bd.Plane.XY.offset(top + 0.01) * bd.Rectangle(OLED_W + 2 * OLED_BEVEL + 0.02, OLED_H + 2 * OLED_BEVEL + 0.02)
        lid = lid - bd.loft([f0, f1])
    if MARK:
        mpl = bd.Plane(origin=(16.0, -14.0, zl), x_dir=(-1, 0, 0), z_dir=(0, 0, -1))
        lid = lid - bd.extrude(mpl * bd.Text(MARK, 6.0, font_style=bd.FontStyle.BOLD), amount=-0.4)
    return _single(lid, "lid", "#e74c3c")


# ------------------------------------------------------------------ komponen (ukuranmu)
def components():
    L = layout()
    F = FLOOR
    out = []
    x0, x1, y0, y1, z0, z1 = L["max"]
    out.append(_tag(bd.Compound(children=[
        _tag(_box(x0, x1, y0, y1, z0, z0 + 1.6), "max_pcb", "#111111"),
        _tag(_box(-1.65, 1.65, -2.8, 2.8, z0 - 1.55, z0), "max_chip", "#333333"),
        _tag(_box(x0 + 2.5, -2.2, y0 + 0.5, y1 - 0.5, z0 - 0.9, z0), "max_smd_kiri", "#555555"),
        _tag(_box(2.2, x1 - 2.5, y0 + 0.5, y1 - 0.5, z0 - 0.9, z0), "max_smd_kanan", "#555555"),
        _tag(_box(x0 + 1, x1 - 1, y1 - 4.0, y1 - 1.0, z0 + 1.6, z1), "max_kabel", "#dc2626")]), "max30102", "#111111"))
    for k in ("motor_l", "motor_r"):
        cx, cy = L[k]
        out.append(_tag(_cyl(5.0, 3.0, (cx, cy, MOTOR_LIP)), k, "#9ca3af"))
    out.append(_tag(_box(*L["lipo"]), "lipo", "#cbd5e1"))
    out.append(_tag(_box(*L["mpu"]), "mpu6050", "#2563eb"))
    x0, x1, y0, y1, z0, z1 = L["tp"]
    cx = (x0 + x1) / 2
    out.append(_tag(bd.Compound(children=[
        _tag(_box(x0, x1, y0, y1 - 1.0, z0, z1), "tp_pcb", "#1d4ed8"),
        _tag(_box(cx - 4.47, cx + 4.47, y1 - 7.35, y1, z1, z1 + 3.26), "tp_usbc", "#b8c0cc"),
        _tag(_box(cx - 3, cx + 3, y0 + 6, y0 + 14, z1, z1 + 1.5), "tp_ic", "#222222")]), "tp4056", "#1d4ed8"))
    x0, x1, y0, y1, z0, z1 = L["btn"]
    cx, cz = (x0 + x1) / 2, (z0 + z1) / 2
    out.append(_tag(bd.Compound(children=[
        _tag(_box(x0, x1, y0, y1, z0, z1), "btn_body", "#141414"),
        _tag(_cyl(1.75, 1.6, (cx, y1, cz), "+y"), "btn_plunger", "#d9531e")]), "push_button", "#141414"))
    x0, x1, y0, y1, z0, z1 = L["sw"]
    cx, cz = (x0 + x1) / 2, (z0 + z1) / 2
    out.append(_tag(bd.Compound(children=[
        _tag(_box(x0, x1, y0, y1, z0, z1), "sw_body", "#b8c0cc"),
        _tag(_box(cx + 0.25, cx + 1.75, y1, y1 + 1.6, cz - 0.75, cz + 0.75), "sw_lever", "#141414")]), "saklar", "#b8c0cc"))
    x0, x1, y0, y1, z0, z1 = L["esp"]
    out.append(_tag(bd.Compound(children=[
        _tag(_box(x0, x1, y0, y1, z0, z1), "esp_pcb", "#4c1d95"),
        _tag(_box(-5.5, 5.5, -6.0, 6.0, z1, z1 + 1.2), "oled", "#0b1220"),
        _tag(_box(x1 - 7.35, x1, -4.47, 4.47, z0 - 3.26, z0), "esp_usbc", "#b8c0cc")]), "esp32_c3_oled", "#4c1d95"))
    return out


def strap_end(label):
    w = 21.8
    tube = bd.Rotation(-90, 0, 0) * bd.Cylinder(2.25, w)
    band = bd.Box(40, w, 2.5, align=(_MIN, _C, _C))
    body = ((tube + band) - bd.Rotation(-90, 0, 0) * bd.Cylinder(0.8, w + 1)).solids()[0]
    bar = bd.Rotation(-90, 0, 0) * bd.Cylinder(0.75, w)
    return _tag(bd.Compound(children=[_tag(body, f"{label}_silikon", "#1c1f24"),
                                      _tag(bar, f"{label}_pin", "#b8c0cc")]), label, "#1c1f24")


def _straps():
    bar_x = IL / 2 + WALL + EAR_OUT
    out = []
    for sx, label, rot in ((1, "tali_kanan", 0), (-1, "tali_kiri", 180)):
        s = strap_end(label).moved(bd.Location((sx * bar_x, 0, EAR_H / 2)) * bd.Rotation(0, 0, rot))
        s.label = label
        out.append(s)
    return out


NAMES = {"shell": "Badan casing", "lid": "Tutup geser", "max30102": "Sensor nadi MAX30102", "motor_l": "Motor getar kiri",
         "motor_r": "Motor getar kanan", "lipo": "Baterai LiPo 33x21x4", "mpu6050": "MPU6050", "tp4056": "Modul cas TP4056",
         "push_button": "Push button", "saklar": "Saklar ON-OFF", "esp32_c3_oled": "ESP32-C3 OLED",
         "tali_kanan": "Tali kanan", "tali_kiri": "Tali kiri"}


def _named(s):
    if getattr(s, "label", "") in NAMES:
        s.label = NAMES[s.label]
    return s


def _print_parts():
    top = zl_() + LID_T
    shell = shell_body().moved(bd.Location((0, 0, PAD_H)))
    shell.label = "badan_casing"
    lid = _single(bd.Location((0, 0, top)) * bd.Rotation(180, 0, 0) * lid_body(), "tutup_geser", "#e74c3c")
    sb, lb = shell.bounding_box(), lid.bounding_box()
    lid = lid.moved(bd.Location((0, sb.min.Y - 6.0 - lb.max.Y, -lb.min.Z)))
    lid.label = "tutup_geser"
    return shell, lid


@model
def case_body():
    return shell_body()


@model
def case_lid():
    return lid_body()


@model
def case_assembly():
    g = bd.Compound(children=[_named(c) for c in (shell_body(), lid_body(), *components(), *_straps())])
    g.label = "asha_case_assembly"
    return g


@model
def case_exploded():
    parts = []
    lift = {"lipo": 16, "mpu6050": 16, "tp4056": 16, "push_button": 16, "saklar": 16, "esp32_c3_oled": 30}
    for c in components():
        m = c.moved(bd.Location((0, 0, lift.get(c.label, 0) + 12)))
        m.label = c.label
        parts.append(_named(m))
    lid = lid_body().moved(bd.Location((0, -60, 0)))
    lid.label = "Tutup geser (masuk dari sisi siku)"
    g = bd.Compound(children=[_named(shell_body()), lid, *parts, *_straps()])
    g.label = "asha_case_exploded"
    return g


@model
def case_print_plate():
    shell, lid = _print_parts()
    g = bd.Compound(children=[shell, lid])
    g.label = "asha_case_print_plate"
    return g


if __name__ == "__main__":
    case_body()
    case_lid()
    case_assembly()
    case_exploded()
    case_print_plate()
