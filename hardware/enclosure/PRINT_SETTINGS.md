# Panduan Cetak 3D Casing Gelang ASHA (FDM)

File desain di folder ini:
- **`asha_case.scad`** — Sumber CAD parametrik (OpenSCAD). Semua ukuran bisa diubah lewat variabel di bagian atas file jika ukuran fisik komponen hasil ukur jangka sorong berbeda.
- **`asha_case_bottom.stl`** — Bodi bawah gelang (kupingan strap `21 mm`, jendela optik `MAX30102`, cerukan 2x motor koin `1030`, lubang USB-C `TP4056`, lubang tombol, celah saklar ON/OFF, dan 4 tiang baut M2).
- **`asha_case_top_lid.stl`** — Tutup atas (jendela OLED 0.42", bibir pengunci, rel dudukan `ESP32-C3`, dan 4 lubang baut M2).

## Dimensi Casing
- **Ruang Dalam (Cavity):** `42,0 × 30,0 × 15,8 mm` *(disesuaikan dari target 16 mm luar pada spek awal agar tumpukan 3 lapis nyata: motor 1030 3 mm + LiPo 500mAh ~6 mm + ESP32-C3 5,2 mm + kabel benar-benar muat dan tutup bisa rapat).*
- **Dimensi Luar Bodi:** `46,0 × 34,0 × 19,2 mm` *(+ kupingan strap 21 mm untuk tali nylon velcro 20 mm).*
- **Toleransi FDM:** `+0,35 mm` pada jendela OLED, port USB-C, tombol, saklar, dan sambungan tutup.

## Pengaturan Slicer yang Disarankan (Cura / PrusaSlicer / Bambu Studio)
| Parameter | Nilai Disarankan |
| :--- | :--- |
| **Material** | PLA+ Hitam *Matte* atau PETG Hitam |
| **Nozzle / Layer Height** | `0,4 mm` / `0,20 mm` |
| **Wall Loops (Perimeters)** | `3–4` (terutama agar palang strap `3,2 mm` kuat) |
| **Infill** | `40% – 50%` (Gyroid atau Grid) |
| **Orientasi Cetak** | **Bottom:** lantai bawah menempel bed. **Top Lid:** permukaan luar tutup menempel bed (rel & bibir menghadap atas). |
| **Support** | **Top Lid:** tanpa support. **Bottom:** `Touching Buildplate` ringan untuk bagian bawah kupingan strap / lubang samping (opsional, *bridging* kecil umumnya sudah aman). |

## Checklist Wajib Sebelum Cetak Final
1. Ukur panjang, lebar, dan tebal **baterai LiPo 500mAh** aktual yang datang. Jika panjang > `41 mm` atau lebar > `29 mm`, ubah `inner_l` / `inner_w` di `asha_case.scad`.
2. Cek hasil tes PPG Hari 3: jika memakai **cincin jari** untuk `MAX30102`, celah kabel di sisi `-Y` sudah tersedia (`use_finger_cable_slot = true`).
3. Cetak *test-fit* v1 dulu, masukkan semua komponen tanpa lem, pastikan posisi OLED, USB-C `TP4056`, tombol, dan saklar sejajar sebelum revisi/cetak final.
