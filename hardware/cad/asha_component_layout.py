"""Tata letak 2D casing ASHA 'kotak' (versi M, ukuranmu) -- belum desain casing, hanya posisi komponen.

Sumbu: X = searah tali (kaki tali di ujung -X dan +X), Y = searah lengan (+Y = sisi tangan, -Y = sisi siku),
Z = naik dari kulit (Z = 0 = muka bantalan sensor yang menempel ke kulit). Satuan mm.
Opsi A2: layar OLED tepat di tengah; USB-C cas, push button, saklar semua di dinding sisi tangan (+Y).
Jalankan: python asha_component_layout.py  -> hardware/enclosure/images/asha_component_layout.png
"""
import itertools
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, Circle, FancyBboxPatch

C = 0.8            # celah per sisi untuk tiap komponen
T = 2.0            # tebal dinding
PAD = 1.0          # bantalan sensor (menonjol ke kulit)
F = 1.6            # tebal lantai
IL, IW = 48.5, 44.2          # ruang dalam: X (tali) x Y (lengan)
xi, yi = IL / 2, IW / 2
z_floor = PAD + F            # permukaan lantai dalam = 2.6

# (x0, x1, y0, y1, z0, z1, warna, nama)
P = {}
def put(k, x0, x1, y0, y1, z0, z1, col, name):
    P[k] = (x0, x1, y0, y1, z0, z1, col, name)

# ---- lantai: MAX30102 di tengah (21 searah tali, 16 searah lengan), 2 motor kiri-kanan
put("max", -10.5, 10.5, -8.0, 8.0, 1.55, 1.55 + 2.45, "#5b2c6f", "MAX30102 21x16")   # papan + kabel = 4 dari muka chip
put("chip", -1.65, 1.65, -2.8, 2.8, 0.0, 1.55, "#222222", "chip 5.6x3.3")
mx = 10.5 + C + 1.0 + 5.0 + C
for s, k in ((-1, "motor_l"), (1, "motor_r")):
    put(k, s * mx - 5, s * mx + 5, -5, 5, z_floor - 0.6, z_floor - 0.6 + 3.0, "#9ca3af", "motor Ø10")
# ---- lapis 1: baterai tegak (33 searah lengan), TP4056 tegak (USB-C ke sisi tangan), MPU di pojok siku
z1 = 6.0            # 1.0 di atas motor: ruang kabel sensor & motor
put("lipo", -xi + C, -xi + C + 21, -yi + C, -yi + C + 33, z1, z1 + 4, "#cbd5e1", "baterai\n21x33x4")
put("mpu", xi - C - 21, xi - C, -yi + C, -yi + C + 12, z1, z1 + 4, "#2563eb", "MPU 21x12x4")
put("tp", xi - C - 17.3, xi - C, yi - 0.2 - 29.0, yi - 0.2, z1, z1 + 4.3, "#1d4ed8", "TP4056\n17.3x29")
put("btn", -xi + C, -xi + C + 7.0, yi - 8.0, yi, z1, z1 + 7.0, "#d9531e", "button\n7x8x7")
put("sw", -xi + C + 7.0 + 2 * C, -xi + C + 7.0 + 2 * C + 8.7, yi - 3.8, yi, z1 + 1.5, z1 + 5.1, "#b45309", "saklar")
# ---- lapis 2: ESP32 sendirian, tepat di tengah; ruang driver di sampingnya
z2 = z1 + 4.3 + 2.0    # 2.0: ruang kabel baterai, MPU, TP4056
put("esp", -13.5, 13.5, -10.5, 10.5, z2, z2 + 3.3 + 1.2 + 1.2, "#141414", "ESP32-C3 27x21")
put("drv", -xi + C, -13.5 - 2 * C, -yi + C, -10.5 - 2 * C, z2, z2 + 5.0, "#16a34a", "ruang\ndriver")

ez1 = P["esp"][5]
zl = P["esp"][4] + 3.3 + 1.2 + 2.5          # bawah tutup: 2.5 di atas papan ESP (OLED + solderan kabel)
zt = zl + 1.4
OLED = (P["esp"][0] + P["esp"][1]) / 2, (P["esp"][2] + P["esp"][3]) / 2

# ---- cek: tidak ada yang saling tumpang (dengan celah), semua di dalam ruang
def overlap(a, b, g=0.0):
    return all(min(a[2 * i + 1], b[2 * i + 1]) - max(a[2 * i], b[2 * i]) > -g + 1e-6 for i in range(3))
skip = {("max", "chip"), ("chip", "max")}
bad = [(a, b) for a, b in itertools.combinations(P, 2) if (a, b) not in skip and overlap(P[a], P[b])]
outside = [k for k, v in P.items() if v[0] < -xi - 1e-6 or v[1] > xi + 1e-6 or v[2] < -yi - 1e-6 or v[3] > yi + 1e-6]
print("tumpang-tindih:", bad or "tidak ada")
print("keluar ruang:", outside or "tidak ada")
print(f"ruang dalam {IL} x {IW}; luar {IL + 2*T} x {IW + 2*T}; tebal total {zt:.1f} mm (bawah tutup {zl:.1f})")

# ------------------------------------------------------------------ gambar
fig = plt.figure(figsize=(17, 13.5))
axs = [fig.add_subplot(2, 2, i + 1) for i in range(4)]

def case_outline(ax):
    ax.add_patch(FancyBboxPatch((-xi - T, -yi - T), IL + 2 * T, IW + 2 * T, boxstyle="round,pad=0,rounding_size=4",
                                fc="#fde8e8", ec="#b91c1c", lw=1.5))
    ax.add_patch(Rectangle((-xi, -yi), IL, IW, fc="white", ec="#b91c1c", lw=1))
    for sx in (-1, 1):
        for sy in (-1, 1):
            ax.add_patch(Rectangle((sx * (xi + T) - (3.5 if sx < 0 else 0), sy * 11.0 - (3.0 if sy < 0 else 0)), 3.5, 3.0,
                                   fc="#fca5a5", ec="#b91c1c"))
    ax.text(-xi - T - 2, 0, "kaki tali", rotation=90, va="center", ha="right", fontsize=8, color="#b91c1c")
    ax.text(xi + T + 2, 0, "kaki tali", rotation=90, va="center", ha="left", fontsize=8, color="#b91c1c")
    ax.text(0, yi + T + 0.8, "SISI TANGAN  (button · saklar · USB-C cas)", ha="center", fontsize=9, color="#b91c1c")
    ax.text(0, -yi - T - 1.5, "SISI SIKU  (tutup geser masuk dari sini)", ha="center", va="top", fontsize=9, color="#b91c1c")
    ax.set_xlim(-xi - 9, xi + 9); ax.set_ylim(-yi - 7, yi + 6); ax.set_aspect("equal")
    ax.set_xlabel("X mm  (searah tali)"); ax.set_ylabel("Y mm  (searah lengan)")

def box(ax, k, alpha=0.85, label=True, txtc="white", fs=8):
    x0, x1, y0, y1, z0, z1, c, n = P[k]
    ax.add_patch(Rectangle((x0, y0), x1 - x0, y1 - y0, fc=c, ec="black", lw=0.8, alpha=alpha))
    ax.add_patch(Rectangle((x0 - C, y0 - C), x1 - x0 + 2 * C, y1 - y0 + 2 * C, fill=False, ec=c, lw=0.8, ls=":"))
    if label:
        ax.text((x0 + x1) / 2, (y0 + y1) / 2, n, ha="center", va="center", fontsize=fs, color=txtc, weight="bold")

def ghost(ax, keys):
    for k in keys:
        x0, x1, y0, y1, *_ = P[k]
        ax.add_patch(Rectangle((x0, y0), x1 - x0, y1 - y0, fill=False, ec="#9ca3af", lw=0.7, ls="--"))

# 1) lantai
ax = axs[0]; case_outline(ax)
ax.add_patch(FancyBboxPatch((-12.5, -10.0), 25, 20, boxstyle="round,pad=0,rounding_size=3", fc="#fff7ed", ec="#d9531e", lw=1, ls="--"))
ax.add_patch(Rectangle((-10.5 - C, 8.0 + C), 21 + 2 * C, 3.0, fc="#fef3c7", ec="#d97706", lw=0.8))
ax.text(0, 8.0 + C + 1.5, "alur kabel (sisi tangan)", ha="center", va="center", fontsize=7, color="#92400e")
box(ax, "max", alpha=0.75)
ax.add_patch(Rectangle((-2.15, -3.3), 4.3, 6.6, fc="white", ec="#d9531e", lw=1.5))
box(ax, "chip", label=False)
ax.text(0, -4.6, "lubang 4.3x6.6", ha="center", va="top", fontsize=7, color="white")
for k in ("motor_l", "motor_r"):
    cx = (P[k][0] + P[k][1]) / 2
    ax.add_patch(Circle((cx, 0), 5.0 + C, fill=False, ec="#6b7280", ls=":"))
    ax.add_patch(Circle((cx, 0), 5.0, fc="#9ca3af", ec="black"))
    ax.text(cx, 0, "motor\nØ10", ha="center", va="center", fontsize=8)
ax.set_title("1. LANTAI (tampak atas): sensor di tengah, motor kiri-kanan\n"
             "jingga putus-putus = bantalan 1 mm di bawah (ke kulit); titik-titik = celah 0.8", fontsize=10)

# 2) lapis 1
ax = axs[1]; case_outline(ax); ghost(ax, ("max", "motor_l", "motor_r"))
box(ax, "lipo", txtc="black"); box(ax, "mpu"); box(ax, "tp")
box(ax, "btn", fs=7); box(ax, "sw", fs=6)
for k, w in (("btn", 4.4), ("sw", 4.4), ("tp", 10.0)):
    x0, x1 = P[k][0], P[k][1]
    ax.add_patch(Rectangle(((x0 + x1) / 2 - w / 2, yi - 0.5), w, T + 0.5, fc="#fbbf24" if k == "tp" else "#fb923c", ec="black"))
ax.text((P["tp"][0] + P["tp"][1]) / 2, yi + T + 3.4, "USB-C cas", ha="center", fontsize=8)
ax.add_patch(Rectangle((P["lipo"][1] + C, P["tp"][2]), P["tp"][0] - P["lipo"][1] - 2 * C, yi - C - P["tp"][2], fc="#fef3c7", ec="#d97706", ls="--"))
ax.text((P["lipo"][1] + P["tp"][0]) / 2, 5, "ruang\nkabel", ha="center", va="center", fontsize=7, color="#92400e")
ax.set_title(f"2. LAPIS 1 (Z {z1:.1f}-{z1+4.3:.1f}): baterai tegak, TP4056 tegak, MPU di pojok siku\n"
             "button, saklar, USB-C cas berjejer di dinding sisi tangan", fontsize=10)

# 3) lapis 2 + tutup
ax = axs[2]; case_outline(ax); ghost(ax, ("lipo", "mpu", "tp", "btn", "sw"))
box(ax, "esp", label=False); box(ax, "drv", alpha=0.35, txtc="#14532d", fs=7)
ax.text(0, P["esp"][2] + 1.5, "ESP32-C3 27x21", ha="center", fontsize=8, color="white", weight="bold")
ox, oy = OLED
ax.add_patch(Rectangle((ox - 4.5, oy - 6.25), 9, 12.5, fc="#38bdf8", ec="black", lw=1.2, alpha=0.9))
ax.text(ox, oy, "jendela\nOLED\n9x12.5", ha="center", va="center", fontsize=8, weight="bold")
ax.axvline(0, color="#0369a1", lw=0.6, ls="-."); ax.axhline(0, color="#0369a1", lw=0.6, ls="-.")
ax.set_title(f"3. LAPIS 2 (Z {z2:.1f}-{ez1:.1f}): ESP32 sendirian, LAYAR TEPAT DI TENGAH\n"
             "garis titik-strip = sumbu tengah casing; hijau = ruang driver (transistor/dioda/resistor)", fontsize=10)

# 4) potongan samping (searah lengan, di X = 0)
ax = axs[3]
xc = -8.0
ax.add_patch(Rectangle((-yi - T, PAD), IW + 2 * T, zl - PAD, fc="#fde8e8", ec="#b91c1c"))
ax.add_patch(Rectangle((-yi, z_floor), IW, zl - z_floor + 0.01, fc="white", ec="none"))
ax.add_patch(Rectangle((-10.0, 0), 20, PAD, fc="#fde8e8", ec="#b91c1c"))
ax.add_patch(Rectangle((-yi - T, zl), IW + 2 * T, zt - zl, fc="#fecaca", ec="#b91c1c"))
ax.text(0, (zl + zt) / 2, "tutup geser 1.4  (masuk dari sisi siku ←)", ha="center", va="center", fontsize=8)
for k in ("max", "chip", "lipo", "sw", "esp"):
    x0, x1, y0, y1, z0, z1_, c, n = P[k]
    if not (x0 <= xc <= x1):
        continue
    ax.add_patch(Rectangle((y0, z0), y1 - y0, z1_ - z0, fc=c, ec="black", alpha=0.85))
    if k != "chip":
        ax.text((y0 + y1) / 2, (z0 + z1_) / 2, n.split()[0], ha="center", va="center", fontsize=7,
                color="black" if k == "lipo" else "white")
ax.axhline(0, color="#a16207", lw=2); ax.text(-yi - T, -0.6, "kulit", fontsize=8, color="#a16207", va="top")
ax.text(-yi - T, zt + 1.5, "SISI SIKU", fontsize=8, color="#b91c1c"); ax.text(yi + T, zt + 1.5, "SISI TANGAN", fontsize=8, color="#b91c1c", ha="right")
for zz, tt in ((zt, f"{zt:.1f}"), (zl, f"{zl:.1f}"), (z2, f"{z2:.1f}"), (z1, f"{z1:.1f}"), (z_floor, f"{z_floor:.1f}"), (0, "0")):
    ax.plot([yi + T + 0.5, yi + T + 2.5], [zz, zz], color="k", lw=0.6)
    ax.text(yi + T + 3, zz, tt, va="center", fontsize=7)
ax.set_xlim(-yi - 6, yi + 10); ax.set_ylim(-3, zt + 4); ax.set_aspect("equal")
ax.set_xlabel("Y mm  (searah lengan)"); ax.set_ylabel("Z mm  (tebal)")
ax.set_title(f"4. POTONGAN SAMPING (searah lengan, X = -8): tebal total ± {zt:.1f} mm", fontsize=10)

fig.suptitle(f"ASHA casing kotak, tutup geser, versi M (ukuranmu), OPSI A2: layar di tengah, semua lubang di sisi tangan | "
             f"luar ± {IL + 2*T:.1f} x {IW + 2*T:.1f} x {zt:.1f} mm (tanpa kaki tali)", fontsize=13, weight="bold")
plt.tight_layout(rect=(0, 0, 1, 0.96), h_pad=4.0)
OUT = Path(__file__).resolve().parent.parent / "enclosure" / "images" / "asha_component_layout.png"
OUT.parent.mkdir(parents=True, exist_ok=True)
plt.savefig(OUT, dpi=110)
print("tersimpan", OUT)
