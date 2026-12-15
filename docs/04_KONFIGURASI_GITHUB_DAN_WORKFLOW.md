# Panduan Konfigurasi Git, GitHub, CI/CD & Alur Rilis — `BanuaManu` Smart Layer Coop

Dokumen ini menjadi panduan lengkap pengelolaan repositori GitHub proyek **BanuaManu Smart Layer Coop (`KandangAyam`)**, mencakup struktur file konfigurasi, inisialisasi Git pertama kali, pengaturan *Branch Protection* & keamanan di GitHub, alur kerja CI/CD **GitHub Actions**, hingga publikasi rilis firmware otomatis.

---

## 1. Inventaris File Konfigurasi Git & GitHub di Repositori

Seluruh standar repositori profesional sudah disediakan secara lengkap:

| Lokasi File | Fungsi & Manfaat |
|---|---|
| [`.gitignore`](../.gitignore) | Mengabaikan file rahasia (`secrets.h`, `.env`), artefak kompilasi Arduino/ESP32/PlatformIO, file backup/lock KiCad, serta file sampah OS/IDE. |
| [`.gitattributes`](../.gitattributes) | Menjaga konsistensi line ending (`LF` untuk kode/docs/KiCad, `CRLF` untuk skrip Windows) dan menandai file biner (`.pdf`, `.zip`, `.bin`, `.hex`) agar tidak rusak oleh Git. |
| [`.editorconfig`](../.editorconfig) | Menyamakan standar indentasi (2 spasi, UTF-8, LF) di VS Code, Arduino IDE, dan editor lain. |
| [`README.md`](../README.md) | Halaman depan GitHub: ringkasan produk, badge status CI/lisensi, diagram arsitektur, peta pin, quick start, dan indeks dokumentasi. |
| [`RISET.md`](../RISET.md) | Profil riset resmi untuk portal **Inovasi & Riset UKM Robotech Tadulako** (Universitas Tadulako). |
| [`CHANGELOG.md`](../CHANGELOG.md) | Catatan riwayat perubahan tiap versi (*Keep a Changelog* + *Semantic Versioning*). |
| [`CONTRIBUTING.md`](../CONTRIBUTING.md) | Panduan kontribusi, strategi branch, standar *Conventional Commits*, dan aturan keselamatan firmware/KiCad. |
| [`SECURITY.md`](../SECURITY.md) | Kebijakan pelaporan kerentanan IoT (*Responsible Disclosure*), hardening produksi, dan peringatan keselamatan listrik AC 220V. |
| [`CODE_OF_CONDUCT.md`](../CODE_OF_CONDUCT.md) | Kode etik kolaborasi komunitas (*Contributor Covenant v2.1*). |
| [`LICENSE`](../LICENSE) | Lisensi open-source **MIT License**. |
| [`.github/CODEOWNERS`](../.github/CODEOWNERS) | Menunjuk reviewer otomatis (`@Qhiran11`) untuk setiap Pull Request pada firmware, KiCad, dokumentasi, dan CI. |
| [`.github/PULL_REQUEST_TEMPLATE.md`](../.github/PULL_REQUEST_TEMPLATE.md) | Template checklist wajib PR (kompilasi, bebas rahasia, tidak merusak pinout/fail-safe, sinkronisasi dokumentasi). |
| [`.github/ISSUE_TEMPLATE/`](../.github/ISSUE_TEMPLATE/) | 3 form Issue terstruktur (`bug_report.yml`, `hardware_issue.yml`, `feature_request.yml`) + `config.yml` (tautan ke `banuamanu.id`, panduan, & kebijakan keamanan). |
| [`.github/dependabot.yml`](../.github/dependabot.yml) | Memeriksa dan membuat PR otomatis setiap minggu untuk pembaruan versi GitHub Actions. |
| [`.github/labels.yml`](../.github/labels.yml) | Daftar 13 label standar repositori IoT (`firmware`, `hardware`, `kicad`, `api-banuamanu`, `safety-critical`, dll.). |
| [`.github/workflows/firmware-ci.yml`](../.github/workflows/firmware-ci.yml) | **CI Build Otomatis:** Mengompilasi firmware ESP32, Arduino Uno, dan Arduino Mega 2560 pada setiap push/PR menggunakan `arduino-cli`. |
| [`.github/workflows/repo-quality.yml`](../.github/workflows/repo-quality.yml) | **CI Kualitas & Keamanan:** Mengecek kebocoran kredensial, validitas YAML/JSON/CSV, tautan Markdown lokal, dan *pinout safety guards*. |
| [`.github/workflows/release.yml`](../.github/workflows/release.yml) | **CD Rilis Otomatis:** Saat tag `v*.*.*` di-push, otomatis membangun biner `.bin`/`.hex`, mengemas KiCad + BOM + `SHA256SUMS.txt`, dan menerbitkan GitHub Release. |
| [`firmware_v2/ESP32_MainController/secrets.h.example`](../firmware_v2/ESP32_MainController/secrets.h.example) | Template kredensial lokal yang disalin ke `secrets.h` (otomatis diabaikan Git). |

---

## 2. Inisialisasi Git & Push Pertama ke GitHub (Windows PowerShell)

Karena direktori lokal awalnya belum diinisialisasi sebagai repositori Git (dan default lokal Git Windows kadang masih `master`), ikuti langkah berikut di PowerShell dari direktori `d:\Qhiran\Projek\KandangAyam`:

### Langkah 1 — Buat Repositori Kosong di GitHub
1. Buka [https://github.com/new](https://github.com/new).
2. Isi **Repository name**: `IoTKandangAyam` (sesuai remote aktif `https://github.com/Qhiran11/IoTKandangAyam.git`).
3. Pilih visibilitas (**Private** selama pengembangan internal atau **Public** jika open-source).
4. **Jangan centang** *Add a README*, *Add .gitignore*, atau *Choose a license* (karena seluruh file tersebut sudah tersedia lengkap di proyek lokal Anda!).
5. Klik **Create repository**.

### Langkah 2 — Inisialisasi & Push dari Lokal
```powershell
# 1. Masuk ke folder proyek
Set-Location D:\Qhiran\Projek\KandangAyam

# 2. Inisialisasi Git dengan branch utama 'main'
git init -b main

# 3. Verifikasi identitas Git lokal (sesuaikan jika perlu)
git config user.name "Qhiran11"
git config user.email "muhammadqhiran@gmail.com"

# 4. Periksa file yang akan masuk staging (pastikan TIDAK ada secrets.h / file sampah!)
git status

# 5. Stage seluruh file & buat commit pertama
git add .
git commit -m "chore: inisialisasi repositori BanuaManu Smart Layer Coop v2.0"

# 6. Hubungkan ke remote GitHub & push branch utama (master / main)
git remote add origin https://github.com/Qhiran11/IoTKandangAyam.git
git push -u origin master
```

> **Catatan Branch:** Workflow GitHub Actions (`firmware-ci.yml` & `repo-quality.yml`) sudah dikonfigurasi mendukung branch `master`, `main`, dan `develop`. Jika suatu saat Anda mengganti branch default ke `main`, cukup perbarui tautan `blob/master` di `.github/ISSUE_TEMPLATE/`.

---

## 3. Pengaturan Wajib di Dashboard GitHub (*Repository Settings*)

Setelah push pertama berhasil, buka tab **Settings** di halaman repositori GitHub Anda dan aktifkan konfigurasi berikut:

### 3.1 General Settings
- **Features:** Aktifkan **Issues** dan (opsional) **Discussions** untuk tanya-jawab pengguna kandang rumahan.
- **Pull Requests:**
  - Aktifkan **Allow squash merging** (menjaga riwayat `main` tetap bersih satu commit per fitur).
  - Aktifkan **Automatically delete head branches** (branch fitur otomatis terhapus setelah PR di-merge).

### 3.2 Branch Protection Rules / Rulesets untuk `main`
Buka **Settings → Branches → Add branch protection rule** (atau **Rules → Rulesets**):
- **Branch name pattern:** `main`
- Centang **Require a pull request before merging**:
  - *Required approvals:* `1` (jika dikerjakan tim ≥2 orang; untuk solo developer bisa `0` sambil tetap memakai PR + CI).
  - Centang **Require review from Code Owners** (memanfaatkan `.github/CODEOWNERS`).
- Centang **Require status checks to pass before merging** & **Require branches to be up to date before merging**, lalu pilih status check wajib berikut (muncul setelah CI jalan pertama kali):
  - `Build ESP32 Main Controller`
  - `Build Arduino Relay Controller (Arduino Uno)`
  - `Build Arduino Relay Controller (Arduino Mega 2560)`
  - `Validate Docs, Config, BOM & Safety Guards`
- Centang **Do not allow bypassing the above settings** (opsional ketat untuk tim).
- Pastikan **Allow force pushes** dan **Allow deletions** dalam kondisi **NONAKTIF**.

### 3.3 Code Security & Analysis
Buka **Settings → Code security** (atau **Security & analysis**):
- Aktifkan **Private vulnerability reporting** (agar tombol pelaporan kerentanan di `SECURITY.md` langsung aktif).
- Aktifkan **Dependabot alerts** & **Dependabot security updates**.
- Aktifkan **Secret scanning** & **Push protection** (GitHub akan otomatis memblokir `git push` jika tidak sengaja mengandung token/API key!).

### 3.4 Sinkronisasi Label Standar (`.github/labels.yml`)
Jika Anda memiliki **GitHub CLI (`gh`)** dan sudah login (`gh auth login`), jalankan blok PowerShell berikut untuk menyinkronkan seluruh label standar dari `.github/labels.yml`:

```powershell
gh label create "firmware"        --color "0052CC" --description "Terkait kode ESP32 atau Arduino Relay Controller" --force
gh label create "hardware"        --color "D93F0B" --description "Terkait sensor, wiring, aktuator, catu daya, atau mekanik kandang" --force
gh label create "kicad"           --color "5319E7" --description "Terkait skema rangkaian KiCad, PCB layout, atau BOM" --force
gh label create "api-banuamanu"   --color "1D76DB" --description "Terkait REST API, payload JSON, atau integrasi dashboard banuamanu.id" --force
gh label create "safety-critical" --color "B60205" --description "Prioritas tinggi: keamanan AC 220V, watchdog, fail-safe, atau kesejahteraan ayam" --force
gh label create "documentation"   --color "0075CA" --description "Pembaruan README, panduan, spesifikasi, atau arsitektur" --force
gh label create "ci-cd"           --color "2B3137" --description "Terkait GitHub Actions, build otomatis, atau rilis" --force
gh label create "dependencies"    --color "0366D6" --description "Pembaruan library Arduino/ESP32 atau GitHub Actions" --force
gh label create "v1-legacy"       --color "CCCCCC" --description "Terkait kode prototipe lama v1.0 (Esp32_1 / ArduinoUno)" --force
gh label create "triage"          --color "FBCA04" --description "Menunggu verifikasi dan klasifikasi maintainer" --force
```

### 3.5 GitHub Secrets & Environments (Persiapan Fase Lanjut / OTA & API Testing)
Untuk saat ini, ketiga workflow bawaan **tidak memerlukan konfigurasi Secret tambahan** (cukup memakai `GITHUB_TOKEN` bawaan GitHub Actions). Namun, saat Anda mengembangkan pengujian integrasi otomatis ke server staging `banuamanu.id` atau fitur **Signed OTA Update**, simpan rahasia melalui **Settings → Secrets and variables → Actions**:

| Nama Secret (Rekomendasi) | Kegunaan (Fase Lanjut) |
|---|---|
| `BANUAMANU_STAGING_URL` | URL endpoint staging API untuk uji integrasi otomatis. |
| `BANUAMANU_TEST_API_KEY` | Bearer Token perangkat uji (*dummy device*) untuk smoke test API. |
| `OTA_SIGNING_PRIVATE_KEY` | Kunci tanda tangan kriptografi biner firmware untuk OTA aman (v3.0). |

---

## 4. Alur Kerja CI/CD GitHub Actions

```mermaid
flowchart TD
    DEV["Developer Push Branch / Buka PR<br/>(feat/*, fix/*, hw/*, docs/*)"] --> CI1
    DEV --> CI2

    subgraph CI["Automated Verification (Setiap Push & PR)"]
        CI1["firmware-ci.yml<br/>• Build ESP32 (esp32:esp32:esp32)<br/>• Build Arduino Uno (-DBOARD_ARDUINO_UNO)<br/>• Build Arduino Mega (-DBOARD_ARDUINO_MEGA)<br/>• Upload Artefak .bin & .hex"]
        CI2["repo-quality.yml<br/>• Cek Kebocoran secrets.h / Private Key<br/>• Validasi YAML, KiCad JSON & BOM CSV<br/>• Pinout & Safety Guard (RX2=16, TX2=17, DHT22)<br/>• Validasi Tautan Relatif Markdown"]
    end

    CI1 & CI2 -->|"Semua Hijau + Review @Qhiran11"| MERGE["Squash & Merge ke master / main"]
    MERGE --> TAG["Push Git Tag SemVer<br/>(contoh: v2.0.0)"]
    TAG --> REL["release.yml<br/>• Kompilasi Biner Rilis Final<br/>• Kemas KiCad ZIP + BOM CSV + SHA256SUMS.txt<br/>• Publikasi GitHub Release Otomatis"]
```

### Cara Mengunduh Biner Hasil Build dari GitHub Actions
1. Buka tab **Actions** di repositori GitHub.
2. Pilih workflow **Firmware Build CI** dan klik *run* terbaru yang berstatus hijau.
3. Gulir ke bagian **Artifacts** di bawah halaman untuk mengunduh:
   - `firmware-esp32-main-controller` (`.bin`)
   - `firmware-arduino-uno` (`.hex`)
   - `firmware-arduino-mega` (`.hex`)
4. Anda juga dapat memicu build kapan saja secara manual lewat tombol **Run workflow** (`workflow_dispatch`).

---

## 5. Manajemen Kredensial Lokal (`secrets.h`) & SOP Darurat

### 5.1 Cara Aman Menyimpan API Key & Wi-Fi di Komputer Lokal
1. Salin file template di PowerShell:
   ```powershell
   Copy-Item firmware_v2\ESP32_MainController\secrets.h.example firmware_v2\ESP32_MainController\secrets.h
   ```
2. Edit `firmware_v2/ESP32_MainController/secrets.h` dengan `DEVICE_ID`, `DEVICE_API_KEY`, dan password Wi-Fi/hotspot asli Anda.
3. File `config.h` sudah memakai `#if __has_include("secrets.h")` sehingga otomatis memuat `secrets.h` di lokal, tetapi tetap bisa dikompilasi oleh GitHub Actions tanpa perlu `secrets.h`.
4. Karena `**/secrets.h` terdaftar di `.gitignore`, file tersebut **tidak akan pernah ikut ter-commit**.

### 5.2 SOP Jika API Key / Password Terlanjur Ter-Push ke GitHub
1. **Segera anggap kredensial telah bocor!** Jangan hanya menghapusnya di commit baru karena riwayat Git tetap menyimpan commit lama.
2. **Segera *revoke* & buat ulang `DEVICE_API_KEY`** pada dashboard `https://www.banuamanu.id/` (dan ganti password Wi-Fi jika ikut ter-push).
3. Bersihkan riwayat commit lokal menggunakan `git filter-repo` atau BFG Repo-Cleaner sebelum melakukan force push (hanya jika benar-benar diperlukan), lalu pastikan `repo-quality.yml` kembali hijau.

---

## 6. Prosedur Rilis Versi Baru (*Semantic Versioning*)

Gunakan format versi `vMAJOR.MINOR.PATCH` (contoh: `v2.0.0`, `v2.1.0`, `v2.1.1`):
- **MAJOR (`v3.0.0`):** Perubahan besar yang tidak kompatibel mundur (mis. perubahan peta pin masif atau format JSON API v2).
- **MINOR (`v2.1.0`):** Penambahan fitur baru yang kompatibel mundur (mis. dukungan sensor SHT31 atau jadwal fotoperiod baru).
- **PATCH (`v2.0.1`):** Perbaikan bug atau perbaikan dokumentasi tanpa mengubah kontrak.

### Checklist & Perintah Rilis
1. Pastikan branch `main` terbaru dan seluruh CI berstatus hijau.
2. Perbarui `#define FIRMWARE_VERSION` pada [`firmware_v2/ESP32_MainController/config.h`](../firmware_v2/ESP32_MainController/config.h).
3. Pindahkan daftar perubahan di [`CHANGELOG.md`](../CHANGELOG.md) dari bagian `[Unreleased]` ke versi baru beserta tanggalnya.
4. Commit perubahan versi dan buat *annotated tag*, lalu push ke GitHub:
   ```powershell
   git add firmware_v2/ESP32_MainController/config.h CHANGELOG.md
   git commit -m "chore(release): siapkan rilis v2.0.0"
   git push origin main

   git tag -a v2.0.0 -m "Release v2.0.0 - BanuaManu Smart Layer Coop"
   git push origin v2.0.0
   ```
5. Workflow `.github/workflows/release.yml` akan otomatis berjalan dan menerbitkan halaman **GitHub Release** lengkap dengan file biner `.bin`/`.hex`, paket KiCad, BOM v2.0, serta `SHA256SUMS.txt`!
