===================================================================
PAKET DESAIN SKEMA RANGKAIAN IoT KANDANG AYAM (KiCad 7+ Universal)
===================================================================

Isi Paket:
1. Kandang_Ayam_IoT.kicad_pro  -> File Proyek KiCad 7/8/9
2. Kandang_Ayam_IoT.kicad_sch  -> File Skema Rangkaian Lengkap (Self-Contained)
3. Kandang_Ayam_IoT_BOM.csv    -> Daftar Komponen (Bill of Materials)

Kompatibilitas Impor:
- KiCad 7, 8, atau 9 : Ekstrak ZIP -> buka langsung Kandang_Ayam_IoT.kicad_pro
- EasyEDA Pro        : File -> Import -> KiCad... -> pilih file ZIP ini langsung
- DipTrace 5.x       : Ekstrak ZIP -> Schematic Capture -> File -> Import -> KiCad Schematic -> pilih Kandang_Ayam_IoT.kicad_sch

Catatan Penting Sebelum Convert ke PCB:
- Pastikan jalur tegangan tinggi AC 220V (net AC_L_RAW, AC_L_PROT, AC_N, FAN_AC_SW, LAMP_AC_SW)
  memiliki jarak antar jalur (clearance) minimal 3 mm dan lebar jalur >= 2 mm (atau pakai kabel luar di box panel).
- Periksa ulang pemilihan Footprint tiap modul (ESP32, Mega, Relay, Buck Converter) agar sesuai fisik komponen yang Anda beli.
