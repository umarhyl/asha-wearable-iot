"""ASHA (Adaptive Stress & Haptic Assistant) — Parametric 3D CAD Enclosure & Assembly.

Models:
  - asha_bottom_shell : Printable FDM bottom casing (flat on Z=0)
  - asha_top_lid      : Printable FDM top lid (outer face on Z=0, zero support)
  - asha_assembled    : Complete wristband with electronic modules, wiring, fasteners & strap
  - asha_exploded     : Static exploded-view assembly showing layers, components & wiring
  - asha_wiring_bench : Flat soldering reference with labeled pins and color-coded wires
"""

import build123d as bd
from bd_materials import metals, plastics, textile
from bd_materials.processes import fdm
from cad import model
from cad.build123d import animation, materials

# Tunable enclosure parameters (mm)
INNER_L = model.param("inner_l", 42.0, min=36.0, max=54.0, step=1.0, unit="mm")
INNER_W = model.param("inner_w", 30.0, min=24.0, max=40.0, step=1.0, unit="mm")
INNER_H = model.param("inner_h", 16.4, min=13.0, max=22.0, step=0.5, unit="mm")
WALL_T = model.param("wall_t", 2.0, min=1.2, max=3.2, step=0.2, unit="mm")
FLOOR_T = model.param("floor_t", 1.6, min=1.2, max=2.4, step=0.2, unit="mm")
LID_T = model.param("lid_t", 1.8, min=1.2, max=2.6, step=0.2, unit="mm")
FIT_TOL = model.param("fit_tol", 0.35, min=0.2, max=0.6, step=0.05, unit="mm")

CORNER_R = 4.0
SCREW_X = 18.8
SCREW_Y = 12.8
BOSS_R = 2.4


def _rounded_prism(length: float, width: float, height: float, radius: float) -> bd.Solid:
    face = bd.RectangleRounded(length, width, radius)
    return bd.extrude(face, height)


def _wire_tube(points: list[tuple[float, float, float]], radius: float, label: str, color: str) -> bd.Shape:
    wire = bd.Polyline(*points)
    plane = bd.Plane(origin=wire @ 0, z_dir=wire % 0)
    profile = plane * bd.Circle(radius)
    tube = bd.sweep(profile, wire, transition=bd.Transition.ROUND)
    tube.label = label
    tube.material = plastics.tpu()
    tube.color = color
    return tube


def _build_bottom_shell() -> bd.Solid:
    outer_l = INNER_L + 2 * WALL_T
    outer_w = INNER_W + 2 * WALL_T
    body_h = FLOOR_T + INNER_H

    # Main rounded body
    body = _rounded_prism(outer_l, outer_w, body_h, CORNER_R)

    # Dual strap lugs (21 mm inner slot for 20 mm nylon velcro strap, 3.2 mm outer bar)
    lug_slot_w = 21.0
    lug_ear_w = lug_slot_w + 6.0  # 27 mm total width
    lug_gap_l = 3.0
    lug_bar_t = 3.2
    lug_h = 7.0
    for sx in (-1.0, 1.0):
        ear_l = lug_gap_l + lug_bar_t + 2.0
        ear = _rounded_prism(ear_l, lug_ear_w, lug_h, 1.5).moved(
            bd.Location((sx * (outer_l / 2 + (lug_gap_l + lug_bar_t) / 2 - 1.0), 0, 0))
        )
        slot = bd.Box(lug_gap_l + 0.6, lug_slot_w, lug_h + 2.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
            bd.Location((sx * (outer_l / 2 + lug_gap_l / 2 - 0.3), 0, -1.0))
        )
        body = body + (ear - slot)

    # Inner cavity
    cavity = _rounded_prism(INNER_L, INNER_W, INNER_H + 1.0, max(1.5, CORNER_R - WALL_T)).moved(
        bd.Location((0, 0, FLOOR_T))
    )
    body = body - cavity

    # Re-add 4 corner M2 screw bosses inside cavity
    for sx in (-1.0, 1.0):
        for sy in (-1.0, 1.0):
            boss = bd.Cylinder(
                BOSS_R, INNER_H, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)
            ).moved(bd.Location((sx * SCREW_X, sy * SCREW_Y, FLOOR_T)))
            body = body + boss

    # Collect all precision cutouts in one clean batch
    cuts = []

    # 4x M2 self-tapping pilot holes (dia 1.8 mm, 8.2 mm deep from top)
    for sx in (-1.0, 1.0):
        for sy in (-1.0, 1.0):
            cuts.append(
                bd.Cylinder(
                    0.9, 8.6, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)
                ).moved(bd.Location((sx * SCREW_X, sy * SCREW_Y, body_h - 8.2)))
            )

    # 2x 1030 coin motor pockets in inner floor (dia 10.6 mm, 0.8 mm deep, leaving 0.8 mm floor skin)
    for mx in (-13.5, 13.5):
        cuts.append(
            bd.Cylinder(
                5.3, 1.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)
            ).moved(bd.Location((mx, 0, FLOOR_T - 0.8)))
        )

    # Flush underside MAX30102 optical window (10.4 x 7.4 mm)
    cuts.append(
        _rounded_prism(10.4, 7.4, FLOOR_T + 1.4, 1.2).moved(bd.Location((0, 0, -0.7)))
    )

    # Optional finger-ring silicone cable exit notch (-Y lower wall)
    cuts.append(
        bd.Box(5.0, WALL_T * 3, 3.8, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
            bd.Location((0, -outer_w / 2, FLOOR_T + 0.4))
        )
    )

    # TP4056 USB-C port cutout (-Y wall, centered at x=+8, z=11.0)
    usbc_slot = bd.extrude(bd.RectangleRounded(9.8, 4.0, 1.4), WALL_T * 3)
    usbc_slot = usbc_slot.moved(bd.Location((0, 0, -WALL_T * 1.5)))
    usbc_slot = bd.Location((8.0, -outer_w / 2, 11.0)) * bd.Rotation(90, 0, 0) * usbc_slot
    cuts.append(usbc_slot)

    # Tactile button round hole (+Y wall, centered at x=-7, z=12.0, dia 4.4 mm)
    btn_hole = bd.Cylinder(2.2, WALL_T * 3, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER))
    btn_hole = bd.Location((-7.0, outer_w / 2, 12.0)) * bd.Rotation(90, 0, 0) * btn_hole
    cuts.append(btn_hole)

    # Slide switch ON/OFF cutout (+Y wall, centered at x=+8, z=12.0, 8.6 x 4.0 mm)
    cuts.append(
        bd.Box(8.6, WALL_T * 3, 4.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER)).moved(
            bd.Location((8.0, outer_w / 2, 12.0))
        )
    )

    body = body - cuts
    assert body.solids(), "Bottom shell Boolean returned empty solid"
    solid = body.solids()[0]
    solid.label = "bottom_shell"
    solid.material = plastics.pla(process=fdm(layer_height_mm=0.2))
    solid.color = "#252930"
    return solid


def _build_top_lid() -> bd.Solid:
    """Built outer-face-down on Z=0 for support-free FDM printing."""
    outer_l = INNER_L + 2 * WALL_T
    outer_w = INNER_W + 2 * WALL_T
    lip_h = 1.6
    lip_t = 1.2

    lid = _rounded_prism(outer_l, outer_w, LID_T, CORNER_R)

    # Stepped alignment lip with FDM tolerance, cleared around the 4 corner M2 bosses
    lip_l = INNER_L - 2 * FIT_TOL
    lip_w = INNER_W - 2 * FIT_TOL
    lip = _rounded_prism(lip_l, lip_w, lip_h, 1.8) - _rounded_prism(
        lip_l - 2 * lip_t, lip_w - 2 * lip_t, lip_h + 1.0, 1.0
    ).moved(bd.Location((0, 0, -0.5)))
    boss_clear = []
    for sx in (-1.0, 1.0):
        for sy in (-1.0, 1.0):
            boss_clear.append(
                bd.Cylinder(BOSS_R + 0.65, lip_h + 1.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
                    bd.Location((sx * SCREW_X, sy * SCREW_Y, -0.5))
                )
            )
    lip = (lip - boss_clear).moved(bd.Location((0, 0, LID_T)))
    lid = lid + lip

    # Parallel guide ribs holding the purple ESP32-C3 Mini OLED (18.6 mm channel)
    for sy in (-1.0, 1.0):
        rib = bd.Box(21.0, 1.4, 2.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
            bd.Location((0, sy * 10.0, LID_T))
        )
        lid = lid + rib

    # Cutouts: OLED 0.42" window (with 45 deg viewing bevel) + 4x M2 countersunk holes
    cuts = []
    oled_main = _rounded_prism(13.0, 9.2, LID_T + 2.0, 1.0).moved(bd.Location((0, 0, -0.5)))
    cuts.append(oled_main)
    # 45-degree outer chamfer bezel on OLED opening (0.6 mm deep on Z=0 face)
    bevel_step = _rounded_prism(14.0, 10.2, 0.6, 1.3).moved(bd.Location((0, 0, -0.1)))
    cuts.append(bevel_step)

    for sx in (-1.0, 1.0):
        for sy in (-1.0, 1.0):
            cuts.append(
                bd.Cylinder(1.15, LID_T + lip_h + 2.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
                    bd.Location((sx * SCREW_X, sy * SCREW_Y, -0.5))
                )
            )
            cuts.append(
                bd.Cylinder(2.1, 0.9, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
                    bd.Location((sx * SCREW_X, sy * SCREW_Y, -0.1))
                )
            )

    lid = lid - cuts
    assert lid.solids(), "Top lid Boolean returned empty solid"
    solid = lid.solids()[0]
    solid.label = "top_lid"
    solid.material = plastics.pla(process=fdm(layer_height_mm=0.2))
    solid.color = "#2F353F"
    return solid


def _build_max30102() -> bd.Compound:
    """MH-ET LIVE MAX30102 optical PPG module (sensor face pointing -Z)."""
    pcb = bd.Box(15.0, 14.0, 1.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((0, 0, 1.8))
    )
    pcb.label = "max30102_pcb"
    pcb.material = materials.soldermask_matte_black()

    sensor_ic = bd.Box(5.6, 3.3, 1.1, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((0, 0, 0.7))
    )
    sensor_ic.label = "max30102_optical_ic"
    sensor_ic.material = materials.mold_compound()

    led_glint = bd.Box(1.8, 1.8, 0.25, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((-1.0, 0, 0.45))
    )
    led_glint.label = "max30102_red_led"
    led_glint.material = materials.led_lens("red")

    comp = bd.Compound(children=[pcb, sensor_ic, led_glint])
    comp.label = "max30102"
    return comp


def _build_coin_motor(x_pos: float, label: str) -> bd.Solid:
    motor = bd.Cylinder(5.0, 3.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((x_pos, 0, 0.9))
    )
    motor.label = label
    motor.material = metals.stainless()
    motor.color = "#B8C0CC"
    return motor


def _build_lipo_battery() -> bd.Compound:
    """3.7V 500mAh LiPo pouch battery (31 x 21 x 5.0 mm)."""
    pouch = _rounded_prism(31.0, 21.0, 5.0, 1.5).moved(bd.Location((0, 0, 4.4)))
    pouch.label = "lipo_pouch"
    pouch.material = metals.aluminum()
    pouch.color = "#CBD5E1"

    kapton = bd.Box(1.0, 17.0, 4.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((-16.05, 0, 4.8))
    )
    kapton.label = "lipo_protection_tape"
    kapton.material = plastics.pc()
    kapton.color = "#D97706"

    comp = bd.Compound(children=[pouch, kapton])
    comp.label = "lipo_500mah"
    return comp


def _build_mpu6050() -> bd.Compound:
    """GY-521 MPU6050 accelerometer/gyroscope breakout (blue PCB)."""
    pcb = bd.Box(14.5, 11.5, 1.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((-7.8, 0.0, 9.8))
    )
    pcb.label = "mpu6050_pcb"
    pcb.material = materials.soldermask("blue")

    ic = bd.Box(4.0, 4.0, 0.9, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((-7.8, 0.0, 11.05))
    )
    ic.label = "mpu6050_ic"
    ic.material = materials.mold_compound()

    comp = bd.Compound(children=[pcb, ic])
    comp.label = "mpu6050"
    return comp


def _build_tp4056() -> bd.Compound:
    """TP4056 USB-C LiPo charger + protection module aligned flush to -Y cutout."""
    pcb = bd.Box(15.0, 10.0, 1.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((8.0, -9.2, 9.8))
    )
    pcb.label = "tp4056_pcb"
    pcb.material = materials.soldermask("blue")

    # USB-C port sits cleanly on top of PCB edge, flush with outer -Y wall (-17.0)
    usbc = _rounded_prism(8.4, 5.2, 2.8, 1.0).moved(bd.Location((8.0, -14.3, 11.05)))
    usbc.label = "tp4056_usbc"
    usbc.material = metals.stainless()

    comp = bd.Compound(children=[pcb, usbc])
    comp.label = "tp4056_charger"
    return comp


def _build_haptic_driver() -> bd.Compound:
    """2N2222 TO-92 NPN transistor + 1 kOhm resistor + 1N4148 flyback diode."""
    # TO-92 transistor body
    trans = bd.Cylinder(2.1, 4.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((15.4, 3.8, 10.0))
    )
    trans.label = "npn_2n2222"
    trans.material = materials.mold_compound()

    # 1 kOhm blue metal-film resistor
    res = bd.Cylinder(1.0, 5.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER))
    res = bd.Location((14.6, 8.2, 11.8)) * bd.Rotation(0, 90, 0) * res
    res.label = "resistor_1k"
    res.material = plastics.pc()
    res.color = "#2563EB"

    # 1N4148 glass flyback diode
    diode = bd.Cylinder(0.85, 4.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER))
    diode = bd.Location((15.4, -0.5, 11.4)) * bd.Rotation(90, 0, 0) * diode
    diode.label = "diode_1n4148"
    diode.material = materials.led_lens("red")

    comp = bd.Compound(children=[trans, res, diode])
    comp.label = "haptic_driver"
    return comp


def _build_side_controls() -> bd.Compound:
    """Tactile button (GPIO 3) & ON/OFF slide switch mounted on +Y wall."""
    btn_body = bd.Box(5.6, 3.0, 5.6, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER)).moved(
        bd.Location((-7.0, 13.0, 12.0))
    )
    btn_body.label = "tactile_body"
    btn_body.material = materials.connector_housing("black")

    btn_cap = bd.Cylinder(1.8, 3.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER))
    btn_cap = bd.Location((-7.0, 16.2, 12.0)) * bd.Rotation(90, 0, 0) * btn_cap
    btn_cap.label = "tactile_cap"
    btn_cap.material = plastics.abs_()
    btn_cap.color = "#D9531E"

    sw_body = bd.Box(8.2, 3.0, 3.6, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER)).moved(
        bd.Location((8.0, 13.0, 12.0))
    )
    sw_body.label = "switch_body"
    sw_body.material = metals.stainless()

    sw_knob = bd.Box(2.4, 2.8, 2.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER)).moved(
        bd.Location((6.5, 16.0, 12.0))
    )
    sw_knob.label = "switch_slider"
    sw_knob.material = plastics.abs_()
    sw_knob.color = "#111827"

    comp = bd.Compound(children=[btn_body, btn_cap, sw_body, sw_knob])
    comp.label = "side_controls"
    return comp


def _build_esp32_c3() -> bd.Compound:
    """Purple ESP32-C3 Mini with onboard 0.42-inch OLED screen (clear of USB-C)."""
    pcb = bd.Box(24.0, 17.6, 1.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((0, 0, 12.8))
    )
    pcb.label = "esp32_pcb"
    pcb.material = materials.soldermask("#5B2C6F")

    oled_glass = bd.Box(12.2, 8.6, 1.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((0, 0, 14.25))
    )
    oled_glass.label = "oled_042_screen"
    oled_glass.material = materials.mold_compound()
    oled_glass.color = "#0B1120"

    oled_active = bd.Box(10.6, 6.0, 0.15, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(
        bd.Location((0, 0, 15.7))
    )
    oled_active.label = "oled_active_area"
    oled_active.material = plastics.pc()
    oled_active.color = "#38BDF8"

    # USB-C port cleanly behind OLED glass at -X edge (x in [-11.8, -6.8], clear of OLED x >= -6.1)
    usbc = _rounded_prism(5.0, 8.2, 2.2, 0.8).moved(bd.Location((-9.3, 0, 14.25)))
    usbc.label = "esp32_usbc"
    usbc.material = metals.stainless()

    comp = bd.Compound(children=[pcb, oled_glass, oled_active, usbc])
    comp.label = "esp32_c3_oled"
    return comp


def _build_wiring_harness() -> bd.Compound:
    """Color-coded 3D AWG 26/28 wiring harness matching ASHA schematic."""
    r = 0.38
    wires = [
        # Red: LiPo B+ -> TP4056 -> Switch -> ESP32 V5 -> Motors (+)
        _wire_tube(
            [(-15.5, -5.0, 7.2), (-17.6, -5.0, 7.2), (-17.6, -12.6, 7.2), (1.0, -12.6, 10.2)],
            r, "wire_lipo_pos", "#DC2626",
        ),
        _wire_tube(
            [(13.5, -5.5, 10.6), (18.2, -5.5, 10.6), (18.2, 10.8, 12.0), (10.5, 12.2, 12.0)],
            r, "wire_out_pos_switch", "#DC2626",
        ),
        _wire_tube(
            [(5.5, 12.2, 12.2), (5.5, 11.2, 13.2), (9.5, 8.6, 13.2)],
            r, "wire_switch_v5", "#DC2626",
        ),
        _wire_tube(
            [(9.5, 8.6, 13.0), (16.6, 8.6, 13.0), (16.6, -0.5, 11.4), (16.6, -2.5, 4.2), (13.5, -2.5, 4.2)],
            r, "wire_v5_motors", "#DC2626",
        ),
        # Red: ESP32 V3 -> MPU6050 VCC -> MAX30102 VIN
        _wire_tube(
            [(-9.0, -8.6, 13.0), (-16.8, -8.6, 13.0), (-16.8, -4.5, 10.4), (-14.8, -4.5, 10.4)],
            r, "wire_3v3_mpu", "#EF4444",
        ),
        _wire_tube(
            [(-14.8, -4.5, 10.2), (-16.8, -4.5, 10.2), (-16.8, -4.5, 3.2), (-7.2, -4.5, 3.2)],
            r, "wire_3v3_max", "#EF4444",
        ),
        # Black: Common GND rail
        _wire_tube(
            [(-15.5, 5.0, 7.2), (-18.4, 5.0, 7.2), (-18.4, -10.5, 10.4), (1.0, -10.5, 10.4)],
            r, "wire_gnd_lipo", "#1F2937",
        ),
        _wire_tube(
            [(-6.5, -8.6, 13.0), (-18.4, -8.6, 13.0), (-18.4, -2.0, 10.4), (-14.8, -2.0, 10.4)],
            r, "wire_gnd_mpu", "#1F2937",
        ),
        _wire_tube(
            [(-14.8, -2.0, 10.2), (-18.4, -2.0, 10.2), (-18.4, 3.0, 3.2), (-7.2, 3.0, 3.2)],
            r, "wire_gnd_max", "#1F2937",
        ),
        # Yellow: GPIO 5 (SDA) ESP32 -> MPU6050 -> MAX30102
        _wire_tube(
            [(-4.0, -8.6, 13.0), (-16.0, -10.4, 13.0), (-16.0, 1.0, 10.4), (-14.8, 1.0, 10.4)],
            r, "wire_sda_mpu", "#F59E0B",
        ),
        _wire_tube(
            [(-14.8, 1.0, 10.2), (-16.0, 1.0, 10.2), (-16.0, 1.0, 3.2), (-7.2, 1.0, 3.2)],
            r, "wire_sda_max", "#F59E0B",
        ),
        # Cyan: GPIO 6 (SCL) ESP32 -> MPU6050 -> MAX30102
        _wire_tube(
            [(-1.5, -8.6, 13.0), (-15.2, -11.4, 13.0), (-15.2, 3.5, 10.4), (-14.8, 3.5, 10.4)],
            r, "wire_scl_mpu", "#0EA5E9",
        ),
        _wire_tube(
            [(-14.8, 3.5, 10.2), (-15.2, 3.5, 10.2), (-15.2, -1.5, 3.2), (-7.2, -1.5, 3.2)],
            r, "wire_scl_max", "#0EA5E9",
        ),
        # Green: GPIO 3 -> Tactile Button
        _wire_tube(
            [(-7.0, 8.6, 13.2), (-7.0, 11.4, 12.2)],
            r, "wire_gpio3_btn", "#10B981",
        ),
        # Purple: GPIO 4 (PWM) -> R 1k -> NPN B -> C -> Motors (-)
        _wire_tube(
            [(11.5, 6.0, 13.0), (12.2, 8.2, 11.8)],
            r, "wire_gpio4_res", "#9333EA",
        ),
        _wire_tube(
            [(17.0, 8.2, 11.8), (17.0, 3.8, 11.8), (15.4, 3.8, 11.8)],
            r, "wire_res_npn", "#9333EA",
        ),
        _wire_tube(
            [(15.4, 1.8, 10.6), (15.4, -0.5, 10.6), (15.4, 2.5, 4.2), (13.5, 2.5, 4.2)],
            r, "wire_npn_motor_r", "#9333EA",
        ),
        _wire_tube(
            [(13.5, 2.5, 4.2), (13.5, 11.2, 4.2), (-13.5, 11.2, 4.2), (-13.5, 2.5, 4.2)],
            r, "wire_motor_parallel", "#9333EA",
        ),
    ]
    comp = bd.Compound(children=wires)
    comp.label = "wiring_harness"
    return comp


def _build_m2_screws(z_head_top: float) -> bd.Compound:
    screws = []
    idx = 1
    for sx in (-1.0, 1.0):
        for sy in (-1.0, 1.0):
            head = bd.Cylinder(1.9, 0.75, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX))
            shank = bd.Cylinder(0.86, 5.8, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MAX)).moved(
                bd.Location((0, 0, -0.75))
            )
            sc = (head + shank).moved(bd.Location((sx * SCREW_X, sy * SCREW_Y, z_head_top)))
            sc.label = f"m2_screw_{idx}"
            sc.material = materials.black_oxide()
            screws.append(sc)
            idx += 1
    comp = bd.Compound(children=screws)
    comp.label = "m2_screws"
    return comp


def _build_strap() -> bd.Compound:
    """20 mm black woven nylon velcro strap segments starting cleanly outside the 3.2 mm lug bar."""
    outer_l = INNER_L + 2 * WALL_T
    parts = []
    for sx, name in ((-1.0, "strap_left"), (1.0, "strap_right")):
        band = _rounded_prism(22.0, 20.0, 2.2, 1.0).moved(
            bd.Location((sx * (outer_l / 2 + 17.8), 0, 2.4))
        )
        band.label = name
        band.material = textile.woven()
        band.color = "#1C1F24"
        parts.append(band)
    comp = bd.Compound(children=parts)
    comp.label = "nylon_strap"
    return comp


@model
def asha_bottom_shell():
    return _build_bottom_shell()


@model
def asha_top_lid():
    return _build_top_lid()


@model
def asha_assembled():
    body_h = FLOOR_T + INNER_H
    bottom = asha_bottom_shell().shape
    lid_print = asha_top_lid().shape
    # Flip top lid 180 deg around X so outer face sits at Z = body_h + LID_T
    lid = (bd.Location((0, 0, body_h + LID_T)) * bd.Rotation(180, 0, 0) * lid_print)
    lid.label = "top_lid"

    max_mod = _build_max30102()
    m_left = _build_coin_motor(-13.5, "motor_1030_left")
    m_right = _build_coin_motor(13.5, "motor_1030_right")
    lipo = _build_lipo_battery()
    mpu = _build_mpu6050()
    tp = _build_tp4056()
    drv = _build_haptic_driver()
    ctrls = _build_side_controls()
    esp = _build_esp32_c3()
    wires = _build_wiring_harness()
    screws = _build_m2_screws(body_h + LID_T)
    strap = _build_strap()

    asm = bd.Compound(
        children=[
            bottom,
            strap,
            max_mod,
            m_left,
            m_right,
            lipo,
            mpu,
            tp,
            drv,
            ctrls,
            wires,
            esp,
            lid,
            screws,
        ]
    )
    asm.label = "asha_watch"

    # Baked GLB explode -> hold -> reassemble showcase animation
    anim = animation(asm, "explode_showcase", duration=6.0)
    offsets = [
        ("max30102", 18.0),
        ("motor_1030_left", 18.0),
        ("motor_1030_right", 18.0),
        ("lipo_500mah", 36.0),
        ("mpu6050", 54.0),
        ("tp4056_charger", 54.0),
        ("haptic_driver", 54.0),
        ("side_controls", 54.0),
        ("wiring_harness", 70.0),
        ("esp32_c3_oled", 86.0),
        ("top_lid", 106.0),
        ("m2_screws", 122.0),
    ]
    for name, dz in offsets:
        anim.translation(name, by=(0, 0, dz), start=0.4, end=2.4)
        anim.translation(name, by=(0, 0, -dz), start=3.6, end=5.6)

    return asm


@model
def asha_exploded():
    """Static exploded-view assembly so every layer, component & wire is visible immediately."""
    body_h = FLOOR_T + INNER_H
    bottom = asha_bottom_shell().shape
    lid_print = asha_top_lid().shape
    lid = bd.Location((0, 0, body_h + LID_T + 106.0)) * bd.Rotation(180, 0, 0) * lid_print
    lid.label = "top_lid"

    parts = [
        bottom,
        _build_strap(),
        _build_max30102().moved(bd.Location((0, 0, 20.0))),
        _build_coin_motor(-13.5, "motor_1030_left").moved(bd.Location((0, 0, 20.0))),
        _build_coin_motor(13.5, "motor_1030_right").moved(bd.Location((0, 0, 20.0))),
        _build_lipo_battery().moved(bd.Location((0, 0, 38.0))),
        _build_mpu6050().moved(bd.Location((0, 0, 56.0))),
        _build_tp4056().moved(bd.Location((0, 0, 56.0))),
        _build_haptic_driver().moved(bd.Location((0, 0, 56.0))),
        _build_side_controls().moved(bd.Location((0, 0, 56.0))),
        _build_wiring_harness().moved(bd.Location((0, 0, 74.0))),
        _build_esp32_c3().moved(bd.Location((0, 0, 90.0))),
        lid,
        _build_m2_screws(body_h + LID_T + 122.0),
    ]
    asm = bd.Compound(children=parts)
    asm.label = "asha_exploded_assembly"
    return asm


def _gold_pad(x: float, y: float, z: float, label: str) -> bd.Solid:
    ring = (
        bd.Cylinder(0.85, 0.25, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
        - bd.Cylinder(0.45, 0.6, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((0, 0, -0.15)))
    ).moved(bd.Location((x, y, z)))
    ring.label = label
    ring.material = materials.enig()
    return ring


def _label_3d(
    text: str,
    x: float,
    y: float,
    z: float,
    font_size: float,
    color: str,
    label: str,
    align_x: bd.Align = bd.Align.CENTER,
) -> bd.Shape:
    txt = bd.Text(text, font_size=font_size, font_style=bd.FontStyle.BOLD, align=(align_x, bd.Align.CENTER))
    solid = bd.extrude(txt, 0.16).moved(bd.Location((x, y, z)))
    solid.label = label
    solid.material = materials.silkscreen(color)
    solid.color = color
    return solid


def _bench_wire(
    p_start: tuple[float, float, float],
    waypoints_xy: list[tuple[float, float]],
    p_end: tuple[float, float, float],
    z_run: float,
    label: str,
    color: str,
    radius: float = 0.42,
) -> bd.Shape:
    """Clean orthogonal 3D wire rising out of start pad, routing at z_run, and dropping into end pad."""
    pts = [p_start, (p_start[0], p_start[1], z_run)]
    for wx, wy in waypoints_xy:
        pts.append((wx, wy, z_run))
    pts.append((p_end[0], p_end[1], z_run))
    pts.append(p_end)
    # Remove consecutive duplicate points
    clean = [pts[0]]
    for pt in pts[1:]:
        dx = pt[0] - clean[-1][0]
        dy = pt[1] - clean[-1][1]
        dz = pt[2] - clean[-1][2]
        if dx * dx + dy * dy + dz * dz > 1e-4:
            clean.append(pt)
    return _wire_tube(clean, radius, label, color)


@model
def asha_wiring_bench():
    """Flat 3D bench soldering & wiring guide matching exact physical pinouts of Umar's boards.

    Board orientation (top-down +Z view):
      - ESP32-C3 Purple (center, OLED up, USB-C bottom):
          Left edge  (top->bottom): 3, 4, 5, 6, 7, 8, 9, 10
          Right edge (top->bottom): 0, 1, 2, TX, RX, V3, GD, V5
      - MPU6050 Blue (upper-right, 8 pins on left, top->bottom):
          VCC, GND, SCL, SDA, XDA, XCL, AD0, INT
      - MH-ET LIVE MAX30102 Black (far upper-right, 4 pins on left, top->bottom):
          VIN, SDA, SCL, GND  (optical face down, MH-ET LIVE text up)
      - 2N2222 TO-92 (lower-right, flat face up): Left=E, Center=B, Right=C
      - Diode 1N4148: Black cathode stripe connects to V5 & Red(+) motor wires
    """
    parts: list[bd.Shape] = []
    pitch = 2.54

    # ===== 1. PURPLE ESP32-C3 MINI OLED (center x=0, y=0, OLED up, USB-C at -Y) =====
    esp_pcb = bd.Box(18.0, 24.5, 1.6, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN))
    esp_pcb.label = "esp32_pcb"
    esp_pcb.material = materials.soldermask("#5B2C6F")
    esp_oled = bd.Box(8.6, 8.8, 1.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((0, 2.5, 1.6)))
    esp_oled.label = "esp32_oled_042"
    esp_oled.material = materials.mold_compound()
    esp_oled_px = bd.Box(7.4, 4.8, 0.15, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((0, 2.8, 3.0)))
    esp_oled_px.label = "esp32_oled_active"
    esp_oled_px.material = plastics.pc()
    esp_oled_px.color = "#38BDF8"
    esp_usbc = _rounded_prism(7.0, 6.2, 2.6, 0.9).moved(bd.Location((0, -9.8, 1.6)))
    esp_usbc.label = "esp32_usbc"
    esp_usbc.material = metals.stainless()

    esp_pads = []
    left_names = ["GPIO3", "GPIO4", "GPIO5_SDA", "GPIO6_SCL", "GPIO7", "GPIO8", "GPIO9", "GPIO10"]
    right_names = ["GPIO0", "GPIO1", "GPIO2", "TX", "RX", "V3", "GD", "V5"]
    esp_pin: dict[str, tuple[float, float, float]] = {}
    for i, name in enumerate(left_names):
        py = 8.9 - i * pitch
        esp_pin[name] = (-7.6, py, 1.6)
        esp_pads.append(_gold_pad(-7.6, py, 1.6, f"esp_pad_{name}"))
    for i, name in enumerate(right_names):
        py = 8.9 - i * pitch
        esp_pin[name] = (7.6, py, 1.6)
        esp_pads.append(_gold_pad(7.6, py, 1.6, f"esp_pad_{name}"))

    esp_asm = bd.Compound(children=[esp_pcb, esp_oled, esp_oled_px, esp_usbc, *esp_pads])
    esp_asm.label = "ESP32_C3_Purple"
    parts.append(esp_asm)

    # ===== 2. BLUE GY-521 MPU6050 (upper-right x=32, y=14, 8 pins left top->bottom) =====
    mpu_x, mpu_y = 32.0, 14.0
    mpu_pcb = bd.Box(16.0, 21.0, 1.6, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((mpu_x, mpu_y, 0)))
    mpu_pcb.label = "mpu_pcb"
    mpu_pcb.material = materials.soldermask("blue")
    mpu_ic = bd.Box(4.2, 4.2, 0.9, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((mpu_x + 1.5, mpu_y, 1.6)))
    mpu_ic.label = "mpu_ic"
    mpu_ic.material = materials.mold_compound()
    mpu_names = ["VCC", "GND", "SCL", "SDA", "XDA", "XCL", "AD0", "INT"]
    mpu_pin: dict[str, tuple[float, float, float]] = {}
    mpu_pads = []
    for i, name in enumerate(mpu_names):
        px, py = mpu_x - 6.4, mpu_y + 8.9 - i * pitch
        mpu_pin[name] = (px, py, 1.6)
        mpu_pads.append(_gold_pad(px, py, 1.6, f"mpu_pad_{name}"))
    mpu_asm = bd.Compound(children=[mpu_pcb, mpu_ic, *mpu_pads])
    mpu_asm.label = "MPU6050_Blue_0x68"
    parts.append(mpu_asm)

    # ===== 3. BLACK MH-ET LIVE MAX30102 (far upper-right x=60, y=14, 4 pins left: VIN, SDA, SCL, GND) =====
    max_x, max_y = 60.0, 14.0
    max_pcb = _rounded_prism(14.0, 19.0, 1.4, 1.5).moved(bd.Location((max_x, max_y, 0)))
    max_pcb.label = "max_pcb"
    max_pcb.material = materials.soldermask_matte_black()
    max_red = bd.Box(3.0, 4.5, 0.3, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((max_x, max_y, 1.4)))
    max_red.label = "max_sensor_marker"
    max_red.material = materials.led_lens("red")
    max_names = ["VIN", "SDA", "SCL", "GND"]
    max_pin: dict[str, tuple[float, float, float]] = {}
    max_pads = []
    for i, name in enumerate(max_names):
        px, py = max_x - 5.4, max_y + 3.8 - i * pitch
        max_pin[name] = (px, py, 1.4)
        max_pads.append(_gold_pad(px, py, 1.4, f"max_pad_{name}"))
    max_asm = bd.Compound(children=[max_pcb, max_red, *max_pads])
    max_asm.label = "MAX30102_Black_0x57"
    parts.append(max_asm)

    # ===== 4. POWER CHAIN (left side: LiPo -> TP4056 -> Slide Switch ON/OFF) =====
    # LiPo 3.7V 500mAh (far left x=-56, y=12)
    lipo_x, lipo_y = -56.0, 12.0
    lipo_body = _rounded_prism(22.0, 32.0, 5.2, 1.5).moved(bd.Location((lipo_x, lipo_y, 0)))
    lipo_body.label = "lipo_body"
    lipo_body.material = metals.aluminum()
    lipo_body.color = "#CBD5E1"
    lipo_tape = bd.Box(20.0, 2.2, 4.4, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((lipo_x, lipo_y - 16.2, 0.4)))
    lipo_tape.label = "lipo_tape"
    lipo_tape.material = plastics.pc()
    lipo_tape.color = "#D97706"
    lipo_pos = (lipo_x + 4.0, lipo_y - 16.5, 2.2)
    lipo_neg = (lipo_x - 4.0, lipo_y - 16.5, 2.2)
    parts.append(bd.Compound(children=[lipo_body, lipo_tape]))
    parts[-1].label = "LiPo_3V7_500mAh"

    # TP4056 USB-C (left-bottom x=-56, y=-24)
    tp_x, tp_y = -56.0, -24.0
    tp_pcb = bd.Box(17.0, 24.0, 1.6, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((tp_x, tp_y, 0)))
    tp_pcb.label = "tp_pcb"
    tp_pcb.material = materials.soldermask("blue")
    tp_usbc = _rounded_prism(8.8, 6.2, 2.8, 1.0).moved(bd.Location((tp_x, tp_y - 10.5, 1.6)))
    tp_usbc.label = "tp_usbc"
    tp_usbc.material = metals.stainless()
    tp_bpos = (tp_x + 4.0, tp_y + 10.0, 1.6)
    tp_bneg = (tp_x - 4.0, tp_y + 10.0, 1.6)
    tp_outpos = (tp_x + 6.5, tp_y + 6.0, 1.6)
    tp_outneg = (tp_x + 6.5, tp_y - 2.0, 1.6)
    tp_asm = bd.Compound(children=[
        tp_pcb, tp_usbc,
        _gold_pad(*tp_bpos, "tp_B_plus"),
        _gold_pad(*tp_bneg, "tp_B_minus"),
        _gold_pad(*tp_outpos, "tp_OUT_plus"),
        _gold_pad(*tp_outneg, "tp_OUT_minus"),
    ])
    tp_asm.label = "TP4056_USBC_Charger"
    parts.append(tp_asm)

    # Slide Switch ON/OFF (x=-29, y=-18)
    sw_x, sw_y = -29.0, -18.0
    sw_box = bd.Box(9.0, 4.5, 4.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((sw_x, sw_y, 0)))
    sw_box.label = "sw_housing"
    sw_box.material = metals.stainless()
    sw_knob = bd.Box(2.4, 2.6, 2.8, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((sw_x - 1.5, sw_y, 4.0)))
    sw_knob.label = "sw_knob_OFF"
    sw_knob.material = plastics.abs_()
    sw_knob.color = "#D9531E"
    sw_mid = (sw_x, sw_y - 2.6, 1.2)
    sw_side = (sw_x + 2.8, sw_y - 2.6, 1.2)
    parts.append(bd.Compound(children=[sw_box, sw_knob]))
    parts[-1].label = "Slide_Switch_ON_OFF"

    # ===== 5. TACTILE BUTTON (upper-left x=-29, y=14) =====
    btn_x, btn_y = -29.0, 14.0
    btn_base = bd.Box(6.0, 6.0, 3.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((btn_x, btn_y, 0)))
    btn_base.label = "btn_base"
    btn_base.material = materials.connector_housing("black")
    btn_top = bd.Cylinder(1.8, 2.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((btn_x, btn_y, 3.2)))
    btn_top.label = "btn_cap"
    btn_top.material = plastics.abs_()
    btn_top.color = "#10B981"
    btn_p1 = (btn_x + 3.2, btn_y + 2.2, 1.0)
    btn_p2 = (btn_x - 3.2, btn_y - 2.2, 1.0)
    parts.append(bd.Compound(children=[btn_base, btn_top]))
    parts[-1].label = "Tactile_Button_GPIO3"

    # ===== 6. HAPTIC DRIVER & 2x COIN MOTORS (lower-right) =====
    # Resistor 1 kOhm (x=20, y=-14)
    res_x, res_y = 20.0, -14.0
    res_body = bd.Location((res_x, res_y, 2.2)) * bd.Rotation(0, 90, 0) * bd.Cylinder(1.1, 6.5, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER))
    res_body.label = "Resistor_1kOhm"
    res_body.material = plastics.pc()
    res_body.color = "#2563EB"
    parts.append(res_body)
    res_l = (res_x - 3.4, res_y, 2.2)
    res_r = (res_x + 3.4, res_y, 2.2)

    # 2N2222 NPN TO-92 Transistor (x=34, y=-18, flat face up: Left=E, Center=B, Right=C)
    tr_x, tr_y = 34.0, -18.0
    tr_body = bd.Cylinder(2.3, 4.6, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((tr_x, tr_y, 0)))
    tr_body.label = "NPN_2N2222_E_B_C"
    tr_body.material = materials.mold_compound()
    tr_e = (tr_x - 2.2, tr_y - 2.5, 1.4)
    tr_b = (tr_x,       tr_y - 2.5, 1.4)
    tr_c = (tr_x + 2.2, tr_y - 2.5, 1.4)
    tr_legs = [
        _wire_tube([(tr_x - 2.2, tr_y, 1.4), tr_e], 0.25, "leg_E_left", "#D1D5DB"),
        _wire_tube([(tr_x, tr_y, 1.4), tr_b], 0.25, "leg_B_center", "#D1D5DB"),
        _wire_tube([(tr_x + 2.2, tr_y, 1.4), tr_c], 0.25, "leg_C_right", "#D1D5DB"),
    ]
    parts.append(bd.Compound(children=[tr_body, *tr_legs]))
    parts[-1].label = "Transistor_2N2222_LeftE_MidB_RightC"

    # Diode 1N4148 Flyback (x=48, y=-22; left=Anode no stripe, right=BLACK CATHODE STRIPE -> +5V!)
    di_x, di_y = 48.0, -22.0
    di_glass = bd.Location((di_x, di_y, 2.0)) * bd.Rotation(0, 90, 0) * bd.Cylinder(0.95, 4.2, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER))
    di_glass.label = "diode_glass_anode"
    di_glass.material = materials.led_lens("red")
    di_stripe = bd.Location((di_x + 1.5, di_y, 2.0)) * bd.Rotation(0, 90, 0) * bd.Cylinder(1.02, 0.9, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.CENTER))
    di_stripe.label = "diode_black_cathode_stripe"
    di_stripe.material = materials.mold_compound()
    di_anode = (di_x - 2.3, di_y, 2.0)
    di_cathode = (di_x + 2.3, di_y, 2.0)
    parts.append(bd.Compound(children=[di_glass, di_stripe]))
    parts[-1].label = "Diode_1N4148_StripeToV5"

    # 2x Coin Vibration Motors 1030 (x=62, y=-15 and y=-29)
    m1_x, m1_y = 63.0, -14.0
    m2_x, m2_y = 63.0, -28.0
    m1 = bd.Cylinder(5.0, 3.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((m1_x, m1_y, 0)))
    m1.label = "Motor_1030_1"
    m1.material = metals.stainless()
    m1.color = "#CBD5E1"
    m2 = bd.Cylinder(5.0, 3.0, align=(bd.Align.CENTER, bd.Align.CENTER, bd.Align.MIN)).moved(bd.Location((m2_x, m2_y, 0)))
    m2.label = "Motor_1030_2"
    m2.material = metals.stainless()
    m2.color = "#CBD5E1"
    parts.extend([m1, m2])
    m1_blue, m1_red = (m1_x - 5.0, m1_y + 1.4, 1.5), (m1_x - 5.0, m1_y - 1.4, 1.5)
    m2_blue, m2_red = (m2_x - 5.0, m2_y + 1.4, 1.5), (m2_x - 5.0, m2_y - 1.4, 1.5)

    # ===== 7. COLOR-CODED 3D WIRES (NON-OVERLAPPING STAGGERED Z PLANES!) =====
    # Z levels: Power Red=3.6, GND Black=2.8, SDA Yellow=4.6, SCL Cyan=5.6, Button Green=4.2, PWM Purple=6.4
    wires = [
        # --- POWER (RED) ---
        _bench_wire(lipo_pos, [], tp_bpos, 3.6, "W_RED_LiPoPlus_to_TP4056_BPlus", "#DC2626"),
        _bench_wire(tp_outpos, [(-40.0, -18.0), (-40.0, -23.0), (sw_mid[0], -23.0)], sw_mid, 3.6, "W_RED_TP4056_OUTPlus_to_SwitchMid", "#DC2626"),
        _bench_wire(sw_side, [(sw_side[0], -25.0), (12.0, -25.0), (12.0, esp_pin["V5"][1])], esp_pin["V5"], 3.6, "W_RED_Switch_to_ESP32_V5", "#DC2626"),
        _bench_wire(esp_pin["V5"], [(12.0, esp_pin["V5"][1]), (12.0, -34.0), (53.0, -34.0), (53.0, di_cathode[1])], di_cathode, 3.6, "W_RED_V5_to_DiodeCathodeStripe", "#DC2626"),
        _bench_wire(di_cathode, [(54.0, di_cathode[1]), (54.0, m1_red[1])], m1_red, 3.6, "W_RED_DiodeCathode_to_Motor1Plus", "#DC2626"),
        _bench_wire(di_cathode, [(54.0, di_cathode[1]), (54.0, m2_red[1])], m2_red, 3.6, "W_RED_DiodeCathode_to_Motor2Plus", "#DC2626"),
        _bench_wire(esp_pin["V3"], [(15.5, esp_pin["V3"][1]), (15.5, mpu_pin["VCC"][1])], mpu_pin["VCC"], 3.6, "W_RED_ESP32_V3_to_MPU_VCC", "#EF4444"),
        _bench_wire(mpu_pin["VCC"], [(mpu_pin["VCC"][0], 26.8), (47.0, 26.8), (47.0, max_pin["VIN"][1])], max_pin["VIN"], 3.6, "W_RED_MPU_VCC_to_MAX_VIN", "#EF4444"),

        # --- GND (BLACK) ---
        _bench_wire(lipo_neg, [], tp_bneg, 2.8, "W_BLK_LiPoMinus_to_TP4056_BMinus", "#1F2937"),
        _bench_wire(tp_outneg, [(-42.0, -26.0), (-42.0, -30.0), (14.0, -30.0), (14.0, esp_pin["GD"][1])], esp_pin["GD"], 2.8, "W_BLK_TP4056_OUTMinus_to_ESP32_GD", "#1F2937"),
        _bench_wire(btn_p2, [(-37.0, btn_p2[1]), (-37.0, -30.0)], (14.0, -30.0, 2.8), 2.8, "W_BLK_Button_to_GND", "#1F2937"),
        _bench_wire(tr_e, [(tr_e[0], -30.0)], (14.0, -30.0, 2.8), 2.8, "W_BLK_2N2222_E_to_GND", "#1F2937"),
        _bench_wire(esp_pin["GD"], [(17.5, esp_pin["GD"][1]), (17.5, mpu_pin["GND"][1])], mpu_pin["GND"], 2.8, "W_BLK_ESP32_GD_to_MPU_GND", "#1F2937"),
        _bench_wire(mpu_pin["GND"], [(22.0, mpu_pin["GND"][1]), (22.0, 28.5), (49.0, 28.5), (49.0, max_pin["GND"][1])], max_pin["GND"], 2.8, "W_BLK_MPU_GND_to_MAX_GND", "#1F2937"),

        # --- I2C SDA (YELLOW: GPIO 5 -> MPU SDA [4th pin] -> MAX SDA [2nd pin]) ---
        _bench_wire(esp_pin["GPIO5_SDA"], [(-13.5, esp_pin["GPIO5_SDA"][1]), (-13.5, 19.0), (19.5, 19.0), (19.5, mpu_pin["SDA"][1])], mpu_pin["SDA"], 4.6, "W_YEL_GPIO5_SDA_to_MPU_SDA", "#F59E0B"),
        _bench_wire(mpu_pin["SDA"], [(23.0, mpu_pin["SDA"][1]), (23.0, 30.2), (45.0, 30.2), (45.0, max_pin["SDA"][1])], max_pin["SDA"], 4.6, "W_YEL_MPU_SDA_to_MAX_SDA", "#F59E0B"),

        # --- I2C SCL (CYAN: GPIO 6 -> MPU SCL [3rd pin] -> MAX SCL [3rd pin]) ---
        _bench_wire(esp_pin["GPIO6_SCL"], [(-15.5, esp_pin["GPIO6_SCL"][1]), (-15.5, 21.5), (21.5, 21.5), (21.5, mpu_pin["SCL"][1])], mpu_pin["SCL"], 5.6, "W_BLU_GPIO6_SCL_to_MPU_SCL", "#0EA5E9"),
        _bench_wire(mpu_pin["SCL"], [(24.0, mpu_pin["SCL"][1]), (24.0, 32.0), (43.0, 32.0), (43.0, max_pin["SCL"][1])], max_pin["SCL"], 5.6, "W_BLU_MPU_SCL_to_MAX_SCL", "#0EA5E9"),

        # --- TACTILE BUTTON (GREEN: GPIO 3 -> Button Kaki 1) ---
        _bench_wire(esp_pin["GPIO3"], [(-17.5, esp_pin["GPIO3"][1]), (-17.5, btn_p1[1])], btn_p1, 4.2, "W_GRN_GPIO3_to_ButtonPin1", "#10B981"),

        # --- HAPTIC PWM (PURPLE: GPIO 4 -> R 1k -> 2N2222 B -> C -> Diode Anode & Motor Blue -) ---
        _bench_wire(esp_pin["GPIO4"], [(-11.5, esp_pin["GPIO4"][1]), (-11.5, -14.0)], res_l, 6.4, "W_PRP_GPIO4_to_Resistor1k", "#9333EA"),
        _bench_wire(res_r, [(res_r[0], -23.0), (tr_b[0], -23.0)], tr_b, 6.4, "W_PRP_Resistor1k_to_2N2222_B", "#9333EA"),
        _bench_wire(tr_c, [(tr_c[0], -22.0)], di_anode, 6.4, "W_PRP_2N2222_C_to_DiodeAnode", "#9333EA"),
        _bench_wire(di_anode, [(44.0, di_anode[1]), (44.0, m1_blue[1])], m1_blue, 6.4, "W_PRP_2N2222_C_to_Motor1Blue", "#9333EA"),
        _bench_wire(di_anode, [(44.0, di_anode[1]), (44.0, m2_blue[1])], m2_blue, 6.4, "W_PRP_2N2222_C_to_Motor2Blue", "#9333EA"),
    ]
    wire_asm = bd.Compound(children=wires)
    wire_asm.label = "Wiring_AWG26_ColorCoded"
    parts.append(wire_asm)

    # ===== 8. 3D SILKSCREEN PIN & COMPONENT LABELS =====
    labels: list[bd.Shape] = []
    # ESP32-C3 pin labels (white silkscreen on purple PCB)
    labels.append(_label_3d("ESP32-C3", 0.0, 10.6, 1.62, 2.0, "#FFFFFF", "lbl_esp_title"))
    left_short = ["3", "4", "5", "6", "7", "8", "9", "10"]
    right_short = ["0", "1", "2", "TX", "RX", "V3", "GD", "V5"]
    for i, lbl in enumerate(left_short):
        py = 8.9 - i * pitch
        labels.append(_label_3d(lbl, -6.2, py, 1.62, 1.35, "#FFFFFF", f"lbl_esp_L_{lbl}", bd.Align.MIN))
    for i, lbl in enumerate(right_short):
        py = 8.9 - i * pitch
        labels.append(_label_3d(lbl, 6.2, py, 1.62, 1.35, "#FFFFFF", f"lbl_esp_R_{lbl}", bd.Align.MAX))

    # MPU6050 pin labels (white silkscreen on blue PCB)
    labels.append(_label_3d("MPU6050", mpu_x + 1.5, mpu_y + 11.6, 0.1, 2.2, "#1E3A8A", "lbl_mpu_title"))
    for i, lbl in enumerate(mpu_names):
        py = mpu_y + 8.9 - i * pitch
        labels.append(_label_3d(lbl, mpu_x - 4.8, py, 1.62, 1.35, "#FFFFFF", f"lbl_mpu_{lbl}", bd.Align.MIN))

    # MAX30102 pin labels (white silkscreen on black PCB)
    labels.append(_label_3d("MAX30102", max_x, max_y + 11.2, 0.1, 2.2, "#141413", "lbl_max_title"))
    for i, lbl in enumerate(max_names):
        py = max_y + 3.8 - i * pitch
        labels.append(_label_3d(lbl, max_x - 3.9, py, 1.42, 1.35, "#FFFFFF", f"lbl_max_{lbl}", bd.Align.MIN))

    # LiPo & TP4056 labels
    labels.append(_label_3d("LiPo 3.7V", lipo_x, lipo_y + 3.0, 5.22, 2.6, "#141413", "lbl_lipo_1"))
    labels.append(_label_3d("500mAh", lipo_x, lipo_y - 2.0, 5.22, 2.3, "#334155", "lbl_lipo_2"))
    labels.append(_label_3d("+", lipo_pos[0], lipo_pos[1] + 2.4, 5.22, 2.4, "#DC2626", "lbl_lipo_p"))
    labels.append(_label_3d("-", lipo_neg[0], lipo_neg[1] + 2.4, 5.22, 2.4, "#141413", "lbl_lipo_n"))

    labels.append(_label_3d("TP4056", tp_x - 1.5, tp_y - 5.2, 1.62, 2.0, "#FFFFFF", "lbl_tp_title"))
    labels.append(_label_3d("B+", tp_bpos[0], tp_bpos[1] - 2.2, 1.62, 1.5, "#FFFFFF", "lbl_tp_bp"))
    labels.append(_label_3d("B-", tp_bneg[0], tp_bneg[1] - 2.2, 1.62, 1.5, "#FFFFFF", "lbl_tp_bn"))
    labels.append(_label_3d("OUT+", tp_outpos[0] - 1.5, tp_outpos[1], 1.62, 1.4, "#FFFFFF", "lbl_tp_op", bd.Align.MAX))
    labels.append(_label_3d("OUT-", tp_outneg[0] - 1.5, tp_outneg[1], 1.62, 1.4, "#FFFFFF", "lbl_tp_on", bd.Align.MAX))

    # Button, Switch, Resistor, 2N2222 (E/B/C), 1N4148, Motors
    labels.append(_label_3d("BTN", btn_x, btn_y + 5.2, 0.1, 2.1, "#141413", "lbl_btn"))
    labels.append(_label_3d("SW ON/OFF", sw_x, sw_y + 4.4, 0.1, 1.9, "#141413", "lbl_sw"))
    labels.append(_label_3d("1k", res_x, res_y + 3.0, 0.1, 2.1, "#1D4ED8", "lbl_res"))

    labels.append(_label_3d("2N2222", tr_x, tr_y + 4.6, 0.1, 2.0, "#141413", "lbl_tr_title"))
    labels.append(_label_3d("E", tr_e[0] - 1.8, tr_e[1] - 0.8, 0.1, 1.9, "#141413", "lbl_tr_e"))
    labels.append(_label_3d("B", tr_b[0], tr_b[1] - 4.7, 0.1, 1.9, "#7E22CE", "lbl_tr_b"))
    labels.append(_label_3d("C", tr_c[0] + 1.8, tr_c[1] + 0.8, 0.1, 1.9, "#7E22CE", "lbl_tr_c"))

    labels.append(_label_3d("1N4148", di_x + 1.4, di_y + 3.4, 0.1, 1.8, "#141413", "lbl_diode"))
    labels.append(_label_3d("+", di_cathode[0] + 0.5, di_cathode[1] - 2.8, 0.1, 2.0, "#DC2626", "lbl_diode_k"))

    labels.append(_label_3d("M1", m1_x, m1_y, 3.02, 3.2, "#141413", "lbl_m1"))
    labels.append(_label_3d("M2", m2_x, m2_y, 3.02, 3.2, "#141413", "lbl_m2"))

    lbl_asm = bd.Compound(children=labels)
    lbl_asm.label = "Pin_Labels_Silkscreen"
    parts.append(lbl_asm)

    bench = bd.Compound(children=parts)
    bench.label = "asha_wiring_bench"
    return bench


if __name__ == "__main__":
    asha_bottom_shell()
    asha_top_lid()
    asha_assembled()
    asha_exploded()
    asha_wiring_bench()
