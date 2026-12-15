# Panduan Kontribusi — BanuaManu Smart Layer Coop

Terima kasih atas minat Anda untuk berkontribusi pada pengembangan **BanuaManu Smart Layer Coop (`KandangAyam`)**! Dokumen ini menjelaskan standar alur kerja Git, penulisan kode firmware, revisi skema hardware, dan proses *Pull Request* agar kualitas serta **keselamatan perangkat IoT & kelistrikan** selalu terjaga.

---

## 1. Alur Kerja Git & Strategi Branch

Gunakan pola *Feature Branch Workflow*:

| Branch | Fungsi | Aturan |
|---|---|---|
| `main` | Rilis stabil & siap pakai di kandang | Dilindungi (*protected*); perubahan hanya masuk lewat Pull Request yang lolos seluruh CI checks. |
| `develop` | Integrasi fitur baru sebelum rilis *(opsional untuk tim)* | Pengujian integrasi antar fitur sebelum digabung ke `main`. |
| `feat/<nama-fitur>` | Pengembangan fitur baru (mis. `feat/sht31-support`) | Cabangkan dari `main` / `develop`. |
| `fix/<nama-bug>` | Perbaikan bug (mis. `fix/ultrasonic-median-timeout`) | Cabangkan dari `main` / `develop`. |
| `hw/<nama-revisi>` | Perubahan skema KiCad, PCB, atau BOM | Cabangkan dari `main`, sertakan catatan perubahan BOM & wiring. |
| `docs/<topik>` | Pembaruan dokumentasi & konfigurasi repo | Cabangkan dari `main`. |

### Langkah Membuat Kontribusi
1. **Fork / Clone** repositori ini lalu buat branch baru dari `main`:
   ```bash
   git checkout main
   git pull origin main
   git checkout -b feat/nama-fitur-anda
   ```
2. Lakukan perubahan kecil, terfokus, dan mudah di-review.
3. Pastikan tidak ada file kredensial (`secrets.h`, `.env`, API Key asli, password Wi-Fi) yang masuk staging (`git status` & `git diff`).
4. Commit menggunakan format **Conventional Commits**, push branch Anda, lalu buka **Pull Request** dengan mengisi seluruh checklist pada template PR.

---

## 2. Standar Pesan Commit (*Conventional Commits*)

Gunakan format:
```text
<tipe>(<scope>): <ringkasan singkat imperatif>
```

**Tipe yang digunakan:**
- `feat`: fitur baru pada firmware, API, atau hardware.
- `fix`: perbaikan bug atau regresi.
- `hw`: perubahan skema KiCad, pinout, wiring, atau BOM.
- `safety`: perbaikan terkait proteksi AC/DC, watchdog, atau fail-safe.
- `docs`: perubahan dokumentasi Markdown / panduan / diagram.
- `ci`: perubahan pada `.github/workflows/` atau konfigurasi otomatisasi.
- `refactor`: perapihan kode tanpa mengubah perilaku eksternal.
- `chore`: pemeliharaan umum (`.gitignore`, `.editorconfig`, label, dsb.).

**Contoh commit yang baik:**
```text
feat(esp32): tambahkan dukungan sensor suhu kelembapan SHT31 I2C
fix(arduino): perbaiki timer pelepasan latch pompa setelah cooldown
hw(kicad): tambahkan jalur JSN-SR04T dan dioda flyback 1N5408 pada R1/R3
docs(api): perbarui contoh payload untuk field light_schedule
ci(firmware): tambahkan cache library arduino-cli untuk build ESP32
```

---

## 3. Standar Kode Firmware (ESP32 & Arduino)

Setiap perubahan pada folder `firmware_v2/` **wajib** memenuhi aturan berikut:

1. **Non-Blocking Loop:** Hindari `delay()` panjang di dalam `loop()` agar Task Watchdog (ESP32) dan AVR Watchdog (Arduino) tidak terpicu serta respon UART/CLI tetap cepat.
2. **Offline-First & Fault-Tolerant:** Otomatisasi kipas, misting, dan pompa air minum **wajib** tetap berjalan secara mandiri walaupun Wi-Fi atau server `banuamanu.id` sedang mati. Sensor yang putus (`NaN` / `-127°C`) harus ditangani dengan aman (fallback atau *fail-safe*) dan dikirim sebagai `null` di JSON.
3. **Larangan Regresi Keselamatan & Pinout:**
   - Pertahankan `PIN_UART_RX2 = 16` dan `PIN_UART_TX2 = 17` (jangan sampai tertukar seperti bug v1.0).
   - Pertahankan `#define DHT_SENSOR_TYPE DHT22` untuk modul PCB V182.
   - Pertahankan pin analog sensor gas pada `ADC1` (`GPIO 32–39`) agar tidak bentrok dengan Wi-Fi ESP32.
   - Jangan melemahkan batas keselamatan: *RH Interlock* misting, *pump interlock* (R1 & R3), *dry-run detection*, *max pump runtime timeout*, dan *Arduino Heartbeat Fail-Safe 30 detik*.
4. **Kebersihan Kredensial:** Simpan kredensial pribadi hanya di `firmware_v2/ESP32_MainController/secrets.h` (diabaikan `.gitignore`). File `config.h` hanya boleh berisi nilai placeholder generik.
5. **Kompatibilitas Multi-Board & Library:**
   - Firmware Arduino harus bisa dikompilasi untuk **Arduino Uno** (`-DBOARD_ARDUINO_UNO`) maupun **Arduino Mega 2560** (`-DBOARD_ARDUINO_MEGA`).
   - Firmware ESP32 harus lolos kompilasi pada workflow `.github/workflows/firmware-ci.yml`.

---

## 4. Standar Kontribusi Hardware & KiCad

1. Buka dan simpan file desain menggunakan **KiCad 7.x atau lebih baru**.
2. Jangan commit file sementara/backup KiCad (`*-backups/`, `*.kicad_prl`, `*.lck`, `*.bak`) — file tersebut sudah ditangani `.gitignore`.
3. Setiap perubahan pin, nilai resistor proteksi, atau penambahan komponen **wajib**:
   - Memperbarui tabel Peta Pin di [`docs/01_ANALISIS_DAN_RENCANA_MATANG.md`](docs/01_ANALISIS_DAN_RENCANA_MATANG.md) dan [`README.md`](README.md).
   - Memperbarui [`docs/BOM_v2_Lengkap.csv`](docs/BOM_v2_Lengkap.csv) (pastikan jumlah kolom CSV tetap konsisten).
   - Mempertahankan jarak *clearance* jalur AC 220V minimal **3 mm** dan lebar jalur **≥ 2 mm** pada kelas net `AC_220V`.

---

## 5. Proses Review & Merge Pull Request

1. Pastikan seluruh pengecekan otomatis (**Firmware Build CI** dan **Repository Quality & Safety Checks**) berstatus **hijau (Passed)**.
2. Pastikan seluruh checklist pada `.github/PULL_REQUEST_TEMPLATE.md` sudah diisi jujur.
3. Maintainer (`@Qhiran11`) akan meninjau kode, keselamatan kelistrikan, serta sinkronisasi dokumentasi sebelum melakukan *Squash and Merge* ke `main`.
