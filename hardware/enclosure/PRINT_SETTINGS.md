# ASHA casing — desain final (kotak, versi M)

Casing kotak 52,5 × 48,2 × 20,7 mm (tanpa kaki tali), tutup geser masuk dari sisi siku dengan klik pengunci, tanpa baut, tanpa sekat. Komponen dipasang pakai lem tembak.

## Isi folder `hardware/`

| File | Isi |
|---|---|
| `enclosure/asha_case_print_plate.3mf` / `.stl` | badan + tutup dalam satu plat, siap cetak |
| `enclosure/asha_case_body.step` | badan casing (file CAD) |
| `enclosure/asha_case_lid.step` | tutup geser (file CAD) |
| `enclosure/images/asha_case_body_top.png`, `asha_case_body_bottom.png` | render badan casing dari atas dan bawah. Dibuat sebelum lubang USB-C dilebarkan; file `.3mf`/`.stl`/`.step` adalah versi final. |
| `enclosure/images/asha_component_layout.png` | tata letak komponen (opsi A2) |
| `wiring/asha_wiring_guide.pdf` | panduan wiring lengkap (gabungan 3 gambar di bawah) |
| `wiring/asha_wiring_1_placement.png` | peta penempatan komponen dan jalur kabel per lapis |
| `wiring/asha_wiring_2_schematic.png` | skema rangkaian |
| `wiring/asha_wiring_3_checklist.png` | daftar 20 sambungan + urutan pasang |
| `cad/asha_case.py` | sumber CAD casing (build123d) |
| `cad/asha_wiring.py` | pembuat gambar wiring (matplotlib) |
| `cad/asha_component_layout.py` | pembuat gambar tata letak (matplotlib) |

## Cetak

- Badan: lantai di bawah, support "on build plate only" untuk bantalan sensor.
- Tutup: muka di bawah, tanpa support.
- PETG, layer 0,2 mm, infill 20%.

## Ukuran penting

- Celah komponen 0,8 mm per sisi; celah tutup geser 0,4 mm.
- Sensor MAX30102: papan 21 (searah tali) × 16 (searah lengan), lubang chip 4,3 × 6,6, bantalan 1 mm.
- Motor Ø10: lubang tembus Ø8,4 dengan bibir penahan 0,6 mm.
- Dinding sisi tangan: lubang push button Ø4,4, celah saklar, lubang USB-C (cas TP4056) dengan celah 0,8 mm.
- Dinding di depan push button dan saklar ditipiskan jadi 1 mm.
- Layar OLED: jendela 9 × 12,5 di tengah tutup.

## Ubah desain

Parameter ada di bagian atas `hardware/cad/asha_case.py` (`fit`, `pocket_clearance`, `motor_hole_d`, dll.).
Build ulang dengan CLI `cad` (build123d): `cad run asha_case.py`.

## Status

Sudah lolos cek tabrakan komponen, cek cetak (FDM PETG), dan simulasi geser tutup. **Belum dicetak.**
Posisi titik pin di gambar wiring masih perkiraan: solder berdasarkan tulisan di papan.
