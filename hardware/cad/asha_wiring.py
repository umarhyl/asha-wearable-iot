"""Skema wiring + peta penempatan komponen untuk casing kotak ASHA versi M.
Koordinat sama dengan asha_case.py (mm, tampak atas): X = searah tali, +Y = sisi tangan (dinding lubang), -Y = sisi siku.
Jalankan: python asha_wiring.py -> hardware/wiring/asha_wiring_{1_placement,2_schematic,3_checklist}.png + asha_wiring_guide.pdf
"""
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle, FancyBboxPatch
from matplotlib.backends.backend_pdf import PdfPages

OUT = Path(__file__).resolve().parent.parent / "wiring"
OUT.mkdir(exist_ok=True)

XI, YI = 24.25, 22.1
COL = {"bat": "#dc2626", "v5": "#f97316", "v3": "#e11d48", "gnd": "#111827", "sda": "#eab308",
       "scl": "#0ea5e9", "btn": "#16a34a", "pwm": "#9333ea", "mot": "#2563eb"}
NET = {"bat": "BAT+ / OUT+ (≈3,7–4,2 V)", "v5": "5V ESP (setelah saklar)", "v3": "3V3", "gnd": "GND",
       "sda": "SDA (GPIO5)", "scl": "SCL (GPIO6)", "btn": "GPIO3 tombol", "pwm": "GPIO4 → driver",
       "mot": "motor (−) ke kolektor"}

# posisi komponen (dari asha_case.py)
MAX = (-10.5, 10.5, -8.0, 8.0)
MOT = [(-18.1, 0.0), (18.1, 0.0)]
LIPO = (-23.45, -2.45, -21.3, 11.7)
MPU = (2.45, 23.45, -21.3, -9.3)
TP = (5.45, 22.75, -7.1, 21.9)
BTN = (-22.15, -15.15, 14.1, 21.9)
SW = (-13.55, -4.85, 18.3, 22.1)
ESP = (-13.5, 13.5, -10.5, 10.5)
DRV = (-23.4, -15.2, -21.2, -12.2)
PILLARS = [(0.0, -10.2), (0.0, 10.2)]

# titik pin (perkiraan; cocokkan dengan tulisan di papanmu)
max_names = ["VIN", "SDA", "SCL", "INT", "IRD", "RD", "GND"]
P_MAX = {n: (-7.6 + i * 2.54, 6.6) for i, n in enumerate(max_names)}
mpu_names = ["VCC", "GND", "SCL", "SDA", "XDA", "XCL", "AD0", "INT"]
P_MPU = {n: (4.2 + i * 2.54, -10.6) for i, n in enumerate(mpu_names)}
P_TP = {"OUT+": (7.5, -5.9), "B+": (11.0, -5.9), "B-": (17.2, -5.9), "OUT-": (20.7, -5.9)}
P_BAT = {"+": (-6.0, 11.0), "-": (-4.0, 11.0)}
P_SW = {"1": (-11.7, 18.6), "C": (-9.2, 18.6), "3": (-6.7, 18.6)}
P_BTN = {"1": (-21.4, 14.8), "2": (-15.9, 14.8)}
P_MOT = {"L+": (-14.0, 1.8), "L-": (-14.0, -1.8), "R+": (14.0, 1.8), "R-": (14.0, -1.8)}
P_ESP = {"5V": (-8.0, -9.0), "GND": (-5.5, -9.0), "3V3": (-3.0, -9.0), "GPIO3": (-0.5, -9.0),
         "GPIO4": (2.0, -9.0), "GPIO5": (-8.0, 9.0), "GPIO6": (-5.5, 9.0)}
P_DRV = {"R": (-19.3, -13.5), "B": (-19.3, -16.0), "E": (-21.5, -18.5), "C": (-17.0, -18.5), "D": (-17.0, -20.3)}


def casing(ax, title):
    ax.add_patch(FancyBboxPatch((-XI, -YI), 2 * XI, 2 * YI, boxstyle="round,pad=0,rounding_size=2",
                                fc="#fdf2f2", ec="#b91c1c", lw=2.2))
    ax.add_patch(Rectangle((-XI, YI), 2 * XI, 2.0, fc="#b91c1c", ec="none"))
    ax.text(0, YI + 3.2, "DINDING SISI TANGAN  (lubang: button · saklar · USB-C)", ha="center", fontsize=7.5,
            color="#7f1d1d", weight="bold")
    ax.text(0, -YI - 3.6, "sisi siku  (tutup masuk dari sini)", ha="center", fontsize=7.5, color="#7f1d1d")
    for sx in (-1, 1):
        ax.text(sx * (XI + 2.2), 0, "tali", rotation=90, va="center", ha="center", fontsize=7, color="#7f1d1d")
    ax.set_xlim(-XI - 5, XI + 5)
    ax.set_ylim(-YI - 6, YI + 6)
    ax.set_aspect("equal")
    ax.axis("off")
    ax.set_title(title, fontsize=11, weight="bold", loc="left")


def comp(ax, r, fc, label, ec="#111", alpha=1.0, fs=7.5, tc="white", dashed=False):
    x0, x1, y0, y1 = r
    ax.add_patch(Rectangle((x0, y0), x1 - x0, y1 - y0, fc=fc, ec=ec, lw=1.2, alpha=alpha,
                           ls="--" if dashed else "-"))
    ax.text((x0 + x1) / 2, (y0 + y1) / 2, label, ha="center", va="center", fontsize=fs, color=tc, weight="bold")


def pins(ax, P, color="#facc15", names=True, dy=1.3, fs=5.2, keep=None):
    for n, (x, y) in P.items():
        if keep and n not in keep:
            continue
        ax.add_patch(Circle((x, y), 0.55, fc=color, ec="#111", lw=0.6, zorder=6))
        if names:
            ax.text(x, y + dy, n, ha="center", va="center", fontsize=fs, zorder=7, color="#111",
                    bbox=dict(fc="white", ec="none", pad=0.3, alpha=0.85))


def wire(ax, pts, net, lw=1.8, ls="-"):
    xs, ys = zip(*pts)
    ax.plot(xs, ys, color=COL[net], lw=lw, ls=ls, solid_capstyle="round", zorder=5)


def legend(ax, nets):
    for i, n in enumerate(nets):
        ax.plot([], [], color=COL[n], lw=3, label=NET[n])
    ax.legend(loc="lower center", bbox_to_anchor=(0.5, -0.2), ncol=2, fontsize=6.5, frameon=False)


# ====================================================================== 1. penempatan per lapis
fig, axs = plt.subplots(1, 3, figsize=(19, 7.6))
fig.suptitle("ASHA casing kotak versi M · peta penempatan + jalur kabel (tampak atas, satuan mm)",
             fontsize=14, weight="bold")

# --- lapis lantai
ax = axs[0]
casing(ax, "① LANTAI  (dipasang & disolder PERTAMA)")
comp(ax, MAX, "#4c1d95", "MAX30102\nchip ke bawah\n(lewat lubang)")
ax.add_patch(Rectangle((-2.15, -3.3), 4.3, 6.6, fc="none", ec="white", lw=1, ls=":"))
for (cx, cy), lab in zip(MOT, ("motor\nkiri", "motor\nkanan")):
    ax.add_patch(Circle((cx, cy), 5, fc="#9ca3af", ec="#111", lw=1.2))
    ax.text(cx, cy, lab, ha="center", va="center", fontsize=7.5, weight="bold")
ax.add_patch(Rectangle((-11.3, 8.8), 22.6, 3.0, fc="#fde68a", ec="#b45309", lw=0.8, ls="--"))
ax.text(0, 13.0, "alur kabel sensor", ha="center", fontsize=6.5, color="#92400e")
pins(ax, P_MAX, keep={"VIN", "SDA", "SCL", "GND"})
pins(ax, P_MOT, names=False)
for k, (x, y) in P_MOT.items():
    ax.text(x + (1.6 if x > 0 else -1.6), y, ("merah +" if "+" in k else "biru −"), fontsize=5.5,
            ha="left" if x > 0 else "right", va="center")
# ekor kabel naik ke celah tengah
for n, net, xo in (("VIN", "v3", -1.6), ("SDA", "sda", -0.6), ("SCL", "scl", 0.4), ("GND", "gnd", 1.4)):
    x, y = P_MAX[n]
    wire(ax, [(x, y), (x, 10.3), (xo + 1.0, 10.3), (xo + 1.0, 16.0)], net)
wire(ax, [P_MOT["L+"], (-12.0, 1.8), (-12.0, -9.5), (-0.5, -9.5), (-0.5, -14.0)], "v5")
wire(ax, [P_MOT["L-"], (-12.6, -1.8), (-12.6, -10.3), (-1.5, -10.3), (-1.5, -14.0)], "mot")
wire(ax, [P_MOT["R+"], (12.0, 1.8), (12.0, -9.5), (0.5, -9.5), (0.5, -14.0)], "v5")
wire(ax, [P_MOT["R-"], (12.6, -1.8), (12.6, -10.3), (1.5, -10.3), (1.5, -14.0)], "mot")
ax.annotate("4 ekor kabel sensor ±8 cm\nnaik di celah tengah\n→ ke MPU", xy=(1.5, 16), xytext=(9, 18.5),
            fontsize=6.5, arrowprops=dict(arrowstyle="->", lw=0.8), ha="left")
ax.annotate("4 kabel motor ±8 cm\n→ ke rangkaian driver\n(pojok kiri-siku)", xy=(0, -14), xytext=(-21, -19),
            fontsize=6.5, arrowprops=dict(arrowstyle="->", lw=0.8))
legend(ax, ["v3", "sda", "scl", "gnd", "v5", "mot"])

# --- lapis 1
ax = axs[1]
casing(ax, "② LAPIS 1  (di atas motor & sensor)")
comp(ax, MAX, "#4c1d95", "", alpha=0.15, dashed=True)
comp(ax, LIPO, "#cbd5e1", "BATERAI\n21×33×4", tc="#111")
comp(ax, MPU, "#2563eb", "MPU6050\npin ke tengah")
comp(ax, TP, "#1d4ed8", "TP4056\n\nUSB-C ↑\nke dinding")
comp(ax, BTN, "#d9531e", "push\nbutton", fs=6.5)
comp(ax, SW, "#b45309", "saklar", fs=6.5)
for x, y in PILLARS:
    ax.add_patch(Rectangle((x - 1.2, y - 1.2), 2.4, 2.4, fc="#7f1d1d", ec="none", zorder=4))
ax.text(0, 0, "celah\ntengah\n(jalur\nkabel)", ha="center", va="center", fontsize=6, color="#7f1d1d")
pins(ax, P_MPU, keep={"VCC", "GND", "SCL", "SDA"}, dy=1.4)
pins(ax, P_TP, dy=1.4)
pins(ax, P_BAT, dy=-1.4)
pins(ax, P_SW, dy=-1.4)
pins(ax, P_BTN, dy=-1.4)
wire(ax, [P_BAT["+"], (-6.0, 4.0), (3.2, 4.0), (3.2, -3.5), (11.0, -3.5), P_TP["B+"]], "bat")
wire(ax, [P_BAT["-"], (-4.0, 5.0), (4.2, 5.0), (4.2, -2.5), (17.2, -2.5), P_TP["B-"]], "gnd")
wire(ax, [P_TP["OUT+"], (7.5, 13.0), (-9.2, 13.0), P_SW["C"]], "bat")
# I2C + power dari sensor (naik) ke MPU
for n, net, xo in (("VCC", "v3", -1.6), ("GND", "gnd", -0.6), ("SCL", "scl", 1.4), ("SDA", "sda", 0.4)):
    x, y = P_MPU[n]
    wire(ax, [(xo + 1.0, 8.0), (xo + 1.0, -8.0), (x, -8.0), (x, y)], net, lw=1.4)
ax.text(1.0, 8.6, "dari sensor", ha="center", fontsize=5.5)
# ke ESP nanti (ekor ke atas)
for (x, y), net, lab in ((P_SW["1"], "v5", "→ ESP 5V"), (P_BTN["1"], "btn", "→ ESP GPIO3"),
                          (P_BTN["2"], "gnd", "→ GND"), (P_TP["OUT-"], "gnd", "→ ESP GND")):
    wire(ax, [(x, y), (x, y - 3.0)], net)
    ax.text(x, y - 3.8, lab, fontsize=5.3, ha="center", va="top",
            bbox=dict(fc="white", ec="none", pad=0.2, alpha=0.85))
ax.text(13.0, -19.0, "3V3·GND·SCL·SDA\n→ ESP", fontsize=5.3, ha="center",
        bbox=dict(fc="white", ec="none", pad=0.2, alpha=0.85))
legend(ax, ["bat", "gnd", "v3", "sda", "scl", "v5", "btn"])

# --- lapis 2
ax = axs[2]
casing(ax, "③ LAPIS 2  (ESP32 di atas 2 tiang, DIPASANG TERAKHIR)")
for r in (LIPO, MPU, TP):
    comp(ax, r, "#94a3b8", "", alpha=0.15, dashed=True)
comp(ax, ESP, "#4c1d95", "", fs=7)
ax.text(-9.0, 2.5, "ESP32-C3\nlayar\nke atas", ha="center", va="center", fontsize=6.5, color="white", weight="bold")
ax.text(9.5, 2.5, "USB di\nbawah\npapan →", ha="center", va="center", fontsize=6.5, color="white", weight="bold")
ax.add_patch(Rectangle((-4.5, -6.25), 9, 12.5, fc="#0b1220", ec="white", lw=0.8))
ax.text(0, 0, "OLED", color="white", fontsize=6, ha="center", va="center")
comp(ax, DRV, "#16a34a", "DRIVER\nR 1k · 2N2222\n· dioda\n(menggantung,\nbungkus\nheatshrink)", fs=5.6)
pins(ax, P_ESP, dy=-1.3, fs=5)
wire(ax, [P_ESP["GPIO4"], (2.0, -13.0), (-15.0, -13.0)], "pwm")
wire(ax, [P_ESP["5V"], (-8.0, -15.0), (-15.0, -15.0)], "v5")
wire(ax, [P_ESP["GND"], (-5.5, -17.0), (-15.0, -17.0)], "gnd")
ax.text(-11.0, -19.6, "+ 4 kabel motor\ndari lantai", fontsize=5.5, ha="center")
for (x, y), net, lab in ((P_ESP["5V"], "v5", ""), (P_ESP["3V3"], "v3", "3V3 dari MPU"),
                          (P_ESP["GPIO3"], "btn", "dari button"), (P_ESP["GND"], "gnd", "")):
    pass
ax.text(6.5, -15.5, "dari bawah (lapis 1):\n5V ← saklar\nGND ← TP OUT− , button\n3V3 · GND ← MPU\nGPIO3 ← button",
        fontsize=5.8, ha="left", va="top", bbox=dict(fc="white", ec="#999", pad=1.5))
ax.text(-3.0, 14.0, "GPIO5 = SDA · GPIO6 = SCL ← MPU", fontsize=5.8, ha="center",
        bbox=dict(fc="white", ec="#999", pad=1.0))
ax.text(0, -23.2 + 0.0, "", fontsize=1)
legend(ax, ["v5", "gnd", "pwm", "v3", "btn", "sda", "scl"])

fig.text(0.5, 0.005, "Titik pin digambar perkiraan. Urutan pin MAX30102, MPU6050, TP4056 dan ESP32 di papanmu bisa beda: "
         "selalu solder berdasarkan TULISAN di papan, bukan posisi di gambar.", ha="center", fontsize=8.5,
         color="#b91c1c", weight="bold")
plt.tight_layout(rect=(0, 0.03, 1, 0.95))
fig.savefig(OUT / "asha_wiring_1_placement.png", dpi=170)
figs = [fig]

# ====================================================================== 2. skema
fig, ax = plt.subplots(figsize=(17, 10.5))
ax.set_xlim(0, 170)
ax.set_ylim(0, 105)
ax.axis("off")
ax.set_title("ASHA · skema rangkaian (sama dengan rangkaian ASHA sebelumnya)", fontsize=15, weight="bold", loc="left")


def block(x, y, w, h, title, pins_l=(), pins_r=(), fc="#e5e7eb", tc="#111"):
    ax.add_patch(FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0.3,rounding_size=1.5", fc=fc, ec="#111", lw=1.5))
    ax.text(x + w / 2, y + h + 1.6, title, ha="center", fontsize=10, weight="bold")
    out = {}
    for i, n in enumerate(pins_l):
        py = y + h - 3 - i * (h - 4) / max(1, len(pins_l) - 1) if len(pins_l) > 1 else y + h / 2
        ax.text(x + 1, py, n, va="center", fontsize=8, color=tc)
        out[n] = (x, py)
    for i, n in enumerate(pins_r):
        py = y + h - 3 - i * (h - 4) / max(1, len(pins_r) - 1) if len(pins_r) > 1 else y + h / 2
        ax.text(x + w - 1, py, n, va="center", ha="right", fontsize=8, color=tc)
        out[n] = (x + w, py)
    return out


def ln(pts, net, lw=2.2):
    xs, ys = zip(*pts)
    ax.plot(xs, ys, color=COL[net], lw=lw, solid_capstyle="round")


def dot(p, net):
    ax.add_patch(Circle(p, 0.7, fc=COL[net], ec="none", zorder=5))


bat = block(4, 70, 18, 14, "Baterai LiPo\n3,7 V", pins_r=("+", "−"), fc="#cbd5e1")
tp = block(34, 66, 22, 22, "TP4056 (USB-C cas)", pins_l=("B+", "B−"), pins_r=("OUT+", "OUT−"), fc="#bfdbfe")
sw = block(66, 80, 16, 10, "Saklar ON-OFF", pins_l=("tengah",), pins_r=("samping",), fc="#fde68a")
esp = block(96, 50, 30, 42, "ESP32-C3 OLED", pins_l=("5V", "GND", "GPIO3", "GPIO4"),
            pins_r=("3V3", "GPIO5 SDA", "GPIO6 SCL"), fc="#ddd6fe")
mpu = block(140, 72, 24, 20, "MPU6050", pins_l=("VCC", "GND", "SDA", "SCL"), fc="#bfdbfe")
mx = block(140, 44, 24, 20, "MAX30102", pins_l=("VIN", "GND", "SDA", "SCL"), fc="#e9d5ff")
btn = block(66, 40, 16, 10, "Push button", pins_l=("kaki 1",), pins_r=("kaki 2",), fc="#fed7aa")

# baterai -> TP
ln([bat["+"], (28, bat["+"][1]), (28, tp["B+"][1]), tp["B+"]], "bat")
ln([bat["−"], (30, bat["−"][1]), (30, tp["B−"][1]), tp["B−"]], "gnd")
# OUT+ -> saklar -> 5V
ln([tp["OUT+"], (61, tp["OUT+"][1]), (61, sw["tengah"][1]), sw["tengah"]], "bat")
ln([sw["samping"], (88, sw["samping"][1]), (88, esp["5V"][1]), esp["5V"]], "v5")
# GND bus (y=30)
GY = 35
ln([tp["OUT−"], (59, tp["OUT−"][1]), (59, GY), (92, GY)], "gnd")
ln([(92, GY), (92, esp["GND"][1]), esp["GND"]], "gnd")
dot((92, GY), "gnd")
# 3V3 ke MPU & MAX
ln([esp["3V3"], (128, esp["3V3"][1]), (128, 95), (134, 95), (134, mpu["VCC"][1]), mpu["VCC"]], "v3")
ln([(134, mpu["VCC"][1]), (134, mx["VIN"][1]), mx["VIN"]], "v3")
dot((134, mpu["VCC"][1]), "v3")
# GND ke MPU & MAX
ln([(92, GY), (136, GY), (136, mx["GND"][1]), mx["GND"]], "gnd")
ln([(136, mx["GND"][1]), (136, mpu["GND"][1]), mpu["GND"]], "gnd")
dot((136, mx["GND"][1]), "gnd")
# SDA / SCL
ln([esp["GPIO5 SDA"], (130, esp["GPIO5 SDA"][1]), (130, mpu["SDA"][1]), mpu["SDA"]], "sda")
ln([(130, mpu["SDA"][1]), (130, mx["SDA"][1]), mx["SDA"]], "sda")
ln([esp["GPIO6 SCL"], (132, esp["GPIO6 SCL"][1]), (132, mpu["SCL"][1]), mpu["SCL"]], "scl")
ln([(132, mpu["SCL"][1]), (132, mx["SCL"][1]), mx["SCL"]], "scl")
for p in ((130, mpu["SDA"][1]), (132, mpu["SCL"][1])):
    dot(p, "sda" if p[0] == 130 else "scl")
ax.text(124, 54, "OLED di papan ESP juga\npakai SDA/SCL ini", fontsize=7, ha="right", color="#555")
# button
ln([esp["GPIO3"], (86, esp["GPIO3"][1]), (86, 45), btn["kaki 2"]], "btn")
ln([btn["kaki 1"], (62, 45), (62, GY), (92, GY)], "gnd")
dot((62, GY), "gnd")
ax.text(60.5, 47, "pakai INPUT_PULLUP\n(ditekan = LOW)", ha="right", fontsize=7, color="#555")

# driver motor
ax.add_patch(FancyBboxPatch((8, 2), 90, 28, boxstyle="round,pad=0.4,rounding_size=1.5", fc="#f0fdf4",
                            ec="#16a34a", lw=1.2, ls="--"))
ax.text(10, 28.2, "DRIVER MOTOR (disolder menggantung, dibungkus heatshrink, di pojok kiri-siku lapis 2)",
        fontsize=8.5, color="#166534", weight="bold")
RX, RY = 38, 12
ax.add_patch(Rectangle((RX, RY - 1.2), 8, 2.4, fc="#93c5fd", ec="#111"))
ax.text(RX + 4, RY + 2.4, "R 1 kΩ", ha="center", fontsize=8)
ln([esp["GPIO4"], (94, esp["GPIO4"][1]), (94, 32), (30, 32), (30, RY), (RX, RY)], "pwm")
# transistor
TX, TY = 56, 12
ax.add_patch(Circle((TX, TY), 3.2, fc="#e5e7eb", ec="#111", lw=1.2))
ax.text(TX, TY, "2N2222\nNPN", ha="center", va="center", fontsize=6.5)
ln([(RX + 8, RY), (TX - 3.2, TY)], "pwm")
ax.text(TX - 4.6, TY + 1.0, "B", fontsize=8, weight="bold")
ln([(TX + 1.6, TY - 2.8), (TX + 1.6, 4.5), (TX + 20, 4.5)], "gnd")
ax.text(TX + 2.4, TY - 4.6, "E", fontsize=8, weight="bold")
ax.text(TX + 21, 4.5, "→ GND", va="center", fontsize=8)
ln([(TX + 1.6, TY + 2.8), (TX + 1.6, 18), (82, 18)], "mot")
ax.text(TX + 2.4, TY + 3.6, "C", fontsize=8, weight="bold")
dot((70, 18), "mot")
# dioda (anoda di kolektor, katoda/garis ke 5V)
ax.plot([70, 70], [18, 21.5], color="#111", lw=1.5)
ax.add_patch(plt.Polygon([(68.3, 21.5), (71.7, 21.5), (70, 23.8)], fc="#111"))
ax.plot([68.3, 71.7], [24.0, 24.0], color="#111", lw=2.5)
ax.text(60, 21.0, "dioda 1N4148\n(garis → 5V)", fontsize=7, ha="right")
ln([(70, 24.0), (70, 25.6), (88, 25.6), (88, esp["5V"][1])], "v5")
dot((88, esp["5V"][1]), "v5")
# motor
for i, lab in enumerate(("motor kiri", "motor kanan")):
    mxp = 84 + i * 8
    ax.add_patch(Circle((mxp, 12), 3.0, fc="#cbd5e1", ec="#111", lw=1.2))
    ax.text(mxp, 12, "M", ha="center", va="center", fontsize=9, weight="bold")
    ax.text(mxp, 7.4, lab, ha="center", fontsize=6.5)
    ln([(mxp, 15.0), (mxp, 18)], "mot")
    ax.text(mxp + 0.6, 16.0, "−", fontsize=8)
    ln([(mxp + 2.2, 14.2), (mxp + 2.2, 25.6)], "v5")
    ax.text(mxp + 2.8, 14.6, "+", fontsize=8)
ln([(82, 18), (92, 18)], "mot")
ln([(88, 25.6), (94.2, 25.6)], "v5")
ax.text(117, 9, "Motor kiri & kanan dipasang PARALEL:\n• kabel merah (+) dua-duanya → 5V\n"
        "• kabel biru (−) dua-duanya → kolektor (C)\n• dioda melindungi transistor dari\n  lonjakan tegangan motor",
        fontsize=8, va="center", bbox=dict(fc="white", ec="#999", pad=3))
for i, n in enumerate(["bat", "v5", "v3", "gnd", "sda", "scl", "btn", "pwm", "mot"]):
    ax.plot([110 + (i % 3) * 20, 114 + (i % 3) * 20], [29 - (i // 3) * 3.2] * 2, color=COL[n], lw=3)
    ax.text(115 + (i % 3) * 20, 29 - (i // 3) * 3.2, NET[n], fontsize=6.3, va="center")
fig.savefig(OUT / "asha_wiring_2_schematic.png", dpi=150, bbox_inches="tight")
figs.append(fig)

# ====================================================================== 3. daftar sambungan + urutan
rows = [
    ("TAHAP 1 · sebelum dilem (lantai)", None, None, None, None),
    ("1", "MAX30102 VIN", "MPU6050 VCC", "merah muda", "ekor 8 cm"),
    ("2", "MAX30102 GND", "MPU6050 GND", "hitam", "ekor 8 cm"),
    ("3", "MAX30102 SDA", "MPU6050 SDA", "kuning", "ekor 8 cm"),
    ("4", "MAX30102 SCL", "MPU6050 SCL", "biru muda", "ekor 8 cm"),
    ("5", "Motor kiri & kanan (kabel bawaan)", "→ driver, sambung kabel bila kurang", "merah / biru", "panjangkan jadi ±8 cm"),
    ("TAHAP 2 · lapis 1 (setelah dilem)", None, None, None, None),
    ("6", "Baterai +", "TP4056 B+", "merah", "4 cm"),
    ("7", "Baterai −", "TP4056 B−", "hitam", "4 cm"),
    ("8", "TP4056 OUT+", "Saklar kaki TENGAH", "merah", "5 cm"),
    ("9", "Saklar kaki SAMPING", "ESP32 5V", "oranye", "6 cm"),
    ("10", "TP4056 OUT−", "ESP32 GND", "hitam", "6 cm"),
    ("11", "Push button kaki 1", "ESP32 GND", "hitam", "6 cm"),
    ("12", "Push button kaki 2", "ESP32 GPIO3", "hijau", "6 cm"),
    ("13", "MPU6050 VCC", "ESP32 3V3", "merah muda", "5 cm"),
    ("14", "MPU6050 GND", "ESP32 GND", "hitam", "5 cm"),
    ("15", "MPU6050 SDA", "ESP32 GPIO5", "kuning", "5 cm"),
    ("16", "MPU6050 SCL", "ESP32 GPIO6", "biru muda", "5 cm"),
    ("TAHAP 3 · driver motor (menggantung)", None, None, None, None),
    ("17", "ESP32 GPIO4", "Resistor 1 kΩ → basis (B) 2N2222", "ungu", "6 cm"),
    ("18", "2N2222 emitor (E)", "ESP32 GND", "hitam", "5 cm"),
    ("19", "2N2222 kolektor (C)", "Dioda anoda + motor kiri − + motor kanan −", "biru", "langsung"),
    ("20", "Dioda katoda (garis)", "ESP32 5V + motor kiri + + motor kanan +", "oranye", "5 cm"),
]
fig, ax = plt.subplots(figsize=(14, 11))
ax.axis("off")
ax.set_title("ASHA · daftar sambungan (centang satu-satu saat menyolder)", fontsize=15, weight="bold", loc="left")
hdr = ["No", "Dari", "Ke", "Warna kabel", "Panjang"]
xs = [0.0, 0.05, 0.33, 0.73, 0.87]
y = 0.96
for x, h in zip(xs, hdr):
    ax.text(x, y, h, fontsize=10.5, weight="bold", transform=ax.transAxes)
y -= 0.03
for r in rows:
    if r[1] is None:
        y -= 0.008
        ax.add_patch(Rectangle((0, y - 0.012), 1, 0.03, transform=ax.transAxes, fc="#fee2e2", ec="none"))
        ax.text(0.005, y, r[0], fontsize=10, weight="bold", color="#991b1b", transform=ax.transAxes, va="center")
        y -= 0.033
        continue
    ax.text(xs[0], y, "☐ " + r[0], fontsize=9.5, transform=ax.transAxes, va="center")
    for x, v in zip(xs[1:], r[1:]):
        ax.text(x, y, v, fontsize=9.5, transform=ax.transAxes, va="center")
    y -= 0.03
notes = [
    "URUTAN PASANG: (1) solder ekor kabel di MAX30102 → lem sensor & motor  (2) lem baterai, MPU, TP4056, button, saklar → solder no. 6–16 sisi bawah",
    "(3) rakit driver no. 17–20 di luar casing, bungkus heatshrink, lem di pojok kiri-siku  (4) solder semua kabel ke ESP32 dari BAWAH papan",
    "(5) TES dulu sebelum ESP32 dilem: saklar ON → layar menyala, scan I2C harus ketemu 0x68 (MPU) dan 0x57 (MAX)  (6) lem ESP32 di 2 tiang, geser tutup.",
    "• Kabel silikon AWG 28–30 lebih lentur & tipis. Ruang kabel di atas lapis 1 cuma ±2 mm, jadi jangan menumpuk lebih dari 2 kabel di satu titik.",
    "• Pin INT, XDA, XCL, AD0 (MPU) dan INT, IRD, RD (MAX) dibiarkan kosong. Jangan sampai lem tembak menutup lubang chip sensor.",
    "• Urutan kaki 2N2222 beda antar merek (E-B-C atau C-B-E). Cek datasheet sesuai tulisan di badannya, atau tes pakai multimeter mode dioda.",
]
y -= 0.01
for n in notes:
    ax.text(0, y, n, fontsize=8.6, transform=ax.transAxes, va="center",
            color="#7f1d1d" if n.startswith(("URUTAN", "(3)", "(5)")) else "#111")
    y -= 0.028
fig.savefig(OUT / "asha_wiring_3_checklist.png", dpi=150, bbox_inches="tight")
figs.append(fig)

with PdfPages(OUT / "asha_wiring_guide.pdf") as pdf:
    for f in figs:
        pdf.savefig(f, bbox_inches="tight")
print("ok")
