// ============================================================================
// ASHA (Adaptive Stress & Haptic Assistant) — 3D Printable Wristband Enclosure
// Parametric OpenSCAD Design (FDM 0.4mm nozzle, PLA+ / PETG)
//
// Cara pakai di OpenSCAD:
//   Ubah `part` di bawah ini untuk export masing-masing STL:
//   - "bottom"    -> export asha_case_bottom.stl (cetak dasar menghadap bed)
//   - "lid"       -> export asha_case_top_lid.stl (cetak permukaan atas menghadap bed)
//   - "both"      -> tampilkan kedua bagian berdampingan siap cetak
//   - "assembled" -> pratinjau terpasang (tutup sedikit diangkat)
// ============================================================================

part = "both"; // "bottom" | "lid" | "both" | "assembled"

// --- Dimensi Utama (ubah sesuai hasil ukur jangka sorong komponen fisik!) ---
inner_l = 42.0;        // Panjang ruang dalam (mm) — muat LiPo 500mAh + 2x motor 1030 + MAX30102
inner_w = 30.0;        // Lebar ruang dalam (mm)
inner_h = 15.8;        // Tinggi ruang dalam total (mm) untuk 3 lapis komponen

wall_t  = 2.0;         // Ketebalan dinding samping (mm) -> 5 wall loops @ 0.4mm nozzle
floor_t = 1.6;         // Ketebalan dasar bawah (mm)
lid_t   = 1.8;         // Ketebalan tutup atas (mm)
corner_r = 4.0;        // Radius sudut luar membulat (mm)
tol     = 0.35;        // Clearance/toleransi FDM (+0.35 mm)

outer_l = inner_l + 2 * wall_t; // 46.0 mm
outer_w = inner_w + 2 * wall_t; // 34.0 mm
body_h  = floor_t + inner_h;    // 17.4 mm (+ lid 1.8 mm = 19.2 mm total)

// --- Strap Lugs (untuk tali jam nylon velcro 20 mm -> celah 21 mm) ---
lug_slot_w = 21.0;
lug_bar_t  = 3.2;      // Minimal 3 mm sesuai PROJECT_SPEC.md
lug_gap_l  = 3.0;      // Celah untuk memasukkan tali velcro
lug_h      = 7.0;      // Tinggi kupingan strap

// --- Bukaan Sensor, Aktuator & Port ---
use_wrist_ppg_window = true;   // true = jendela bawah MAX30102 di pergelangan
use_finger_cable_slot = true;  // true = sediakan celah kabel cincin jari (opsi fast-fail Hari 3)

ppg_win_l = 10.4;      // Bukaan optik MAX30102
ppg_win_w = 7.4;

motor_dia   = 10.6;    // Diameter cerukan motor getar koin 1030 (10.0 + 0.6 clearance)
motor_depth = 0.8;     // Cerukan tipis di lantai dalam agar posisi motor terkunci
motor_x_off = 13.5;    // Jarak dari tengah ke kiri & kanan

// Jendela OLED 0.42" pada tutup atas
oled_win_l = 13.0;     // Bukaan layar OLED 0.42" (dengan clearance)
oled_win_w = 9.2;
oled_x_off = 0.0;      // Geser jika posisi ESP32-C3 sedikit off-center
oled_y_off = 0.0;

// Dudukan PCB ESP32-C3 Mini OLED di balik tutup atas (ukur fisik board ungu Anda)
esp_pcb_l = 25.2;      // 24.5 + toleransi
esp_pcb_w = 18.6;      // 18.0 + toleransi
esp_rib_h = 2.6;

// Port Samping (TP4056 USB-C di sisi -Y, Tombol & Saklar di sisi +Y)
usbc_w = 9.8;
usbc_h = 4.0;
usbc_z = floor_t + 7.2;

btn_dia = 4.4;
btn_x   = -7.0;
btn_z   = floor_t + 9.5;

sw_l    = 8.6;
sw_h    = 4.0;
sw_x    = 8.0;
sw_z    = floor_t + 9.5;

// Baut Mini M2 di 4 sudut
m2_pilot_d = 1.8;      // Lubang ulir langsung (self-tapping) di bodi bawah
m2_clear_d = 2.3;      // Lubang lolos baut di tutup atas
m2_head_d  = 4.2;      // Counterbore kepala baut M2
boss_d     = 4.8;
screw_x    = inner_l / 2 - 2.2;
screw_y    = inner_w / 2 - 2.2;

$fn = 48;

// --- Helper Bentuk Kotak Membulat ---
module rounded_box_2d(l, w, r) {
    offset(r = r)
        square([l - 2 * r, w - 2 * r], center = true);
}

module rounded_box(l, w, h, r) {
    linear_extrude(height = h)
        rounded_box_2d(l, w, r);
}

// --- Kupingan Strap 21 mm ---
module strap_lugs() {
    ear_w = lug_slot_w + 2 * 3.0; // Total lebar kupingan (27 mm)
    ext_l = lug_gap_l + lug_bar_t;
    for (sx = [-1, 1]) {
        translate([sx * (outer_l / 2 + ext_l / 2 - 1.0), 0, 0]) {
            difference() {
                rounded_box(ext_l + 2.0, ear_w, lug_h, 1.5);
                // Celah 21 mm untuk tali velcro 20 mm
                translate([-sx * (lug_bar_t / 2 - 0.5), 0, -0.5])
                    cube([lug_gap_l + 1.0, lug_slot_w, lug_h + 1.0], center = true);
            }
        }
    }
}

// --- BAGIAN 1: BODI BAWAH (BOTTOM SHELL) ---
module bottom_shell() {
    difference() {
        union() {
            // Bodi luar utama
            rounded_box(outer_l, outer_w, body_h, corner_r);
            // Kupingan strap
            strap_lugs();
        }

        // Rongga utama bagian dalam
        translate([0, 0, floor_t])
            rounded_box(inner_l, inner_w, inner_h + 1.0, max(1.5, corner_r - wall_t));

        // 2x Cerukan motor getar koin 1030 di lantai dalam
        for (mx = [-motor_x_off, motor_x_off]) {
            translate([mx, 0, floor_t - motor_depth])
                cylinder(d = motor_dia, h = motor_depth + 0.5);
        }

        // Jendela optik MAX30102 di dasar casing
        if (use_wrist_ppg_window) {
            translate([0, 0, -0.5])
                rounded_box(ppg_win_l, ppg_win_w, floor_t + 1.5, 1.2);
        }

        // Celah kabel silikon opsional (untuk opsi cincin jari MAX30102)
        if (use_finger_cable_slot) {
            translate([0, -outer_w / 2, floor_t + 2.0])
                cube([5.0, wall_t * 3, 4.0], center = true);
        }

        // Celah Port USB-C TP4056 (dinding samping -Y)
        translate([8.0, -outer_w / 2, usbc_z])
            rotate([90, 0, 0])
                linear_extrude(height = wall_t * 3, center = true)
                    rounded_box_2d(usbc_w, usbc_h, 1.4);

        // Lubang Tombol Tactile (dinding samping +Y)
        translate([btn_x, outer_w / 2, btn_z])
            rotate([90, 0, 0])
                cylinder(d = btn_dia, h = wall_t * 3, center = true);

        // Celah Saklar Geser ON/OFF (dinding samping +Y)
        translate([sw_x, outer_w / 2, sw_z])
            cube([sw_l, wall_t * 3, sw_h], center = true);
    }

    // 4 Tiang Baut M2 di sudut dalam
    for (sx = [-1, 1], sy = [-1, 1]) {
        translate([sx * screw_x, sy * screw_y, floor_t]) {
            difference() {
                cylinder(d = boss_d, h = inner_h);
                // Lubang ulir M2 dari atas ke bawah sedalam 8 mm
                translate([0, 0, inner_h - 8.5])
                    cylinder(d = m2_pilot_d, h = 9.0);
            }
        }
    }
}

// --- BAGIAN 2: TUTUP ATAS (TOP LID) ---
module top_lid() {
    lip_h = 1.6;
    lip_t = 1.2;

    difference() {
        union() {
            // Pelat tutup utama
            rounded_box(outer_l, outer_w, lid_t, corner_r);

            // Bibir pengunci (alignment lip) masuk ke dalam bodi bawah
            translate([0, 0, lid_t])
                difference() {
                    rounded_box(inner_l - 2 * tol, inner_w - 2 * tol, lip_h, max(1.0, corner_r - wall_t));
                    translate([0, 0, -0.5])
                        rounded_box(inner_l - 2 * tol - 2 * lip_t, inner_w - 2 * tol - 2 * lip_t, lip_h + 1.0, 1.0);
                    // Potong sudut bibir agar tidak menabrak 4 tiang baut M2
                    for (sx = [-1, 1], sy = [-1, 1]) {
                        translate([sx * screw_x, sy * screw_y, -0.5])
                            cylinder(d = boss_d + 1.0, h = lip_h + 1.0);
                    }
                }

            // Rel dudukan ESP32-C3 Mini OLED di balik tutup
            translate([oled_x_off, oled_y_off, lid_t]) {
                for (sy = [-1, 1]) {
                    translate([0, sy * (esp_pcb_w / 2 + 0.9), esp_rib_h / 2])
                        cube([esp_pcb_l - 4.0, 1.4, esp_rib_h], center = true);
                }
            }
        }

        // Jendela Layar OLED 0.42"
        translate([oled_x_off, oled_y_off, -0.5])
            rounded_box(oled_win_l, oled_win_w, lid_t + 2.0, 1.0);

        // 4 Lubang Baut M2 + counterbore kepala baut
        for (sx = [-1, 1], sy = [-1, 1]) {
            translate([sx * screw_x, sy * screw_y, -0.5]) {
                cylinder(d = m2_clear_d, h = lid_t + lip_h + 2.0);
                cylinder(d = m2_head_d, h = 1.0);
            }
        }
    }
}

// --- RENDER OUTPUT ---
if (part == "bottom") {
    bottom_shell();
} else if (part == "lid") {
    top_lid();
} else if (part == "assembled") {
    color([0.16, 0.16, 0.18]) bottom_shell();
    color([0.24, 0.24, 0.28])
        translate([0, 0, body_h + lid_t + 6.0])
            rotate([180, 0, 0])
                top_lid();
} else {
    // "both": tata berdampingan rata di build plate siap cetak
    translate([-outer_l / 2 - 10, 0, 0]) bottom_shell();
    translate([outer_l / 2 + 10, 0, 0]) top_lid();
}
