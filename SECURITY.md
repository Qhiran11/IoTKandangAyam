# Kebijakan Keamanan & Keselamatan (`SECURITY.md`)

Proyek **BanuaManu Smart Layer Coop (`KandangAyam`)** melibatkan **dua dimensi keselamatan kritis**:
1. **Keamanan Siber & IoT** (kredensial Wi-Fi, API Key `banuamanu.id`, komunikasi HTTPS, kontrol aktuator jarak jauh).
2. **Keselamatan Kelistrikan AC 220V / DC 12V & Kesejahteraan Ternak**.

---

## 1. Versi yang Didukung Pembaruan Keamanan

| Versi | Status Dukungan | Keterangan |
|---|---|---|
| `v2.x` (`firmware_v2/`) | ✅ Didukung Aktif | Arsitektur produksi dengan Watchdog, Fail-Safe, & `secrets.h`. |
| `v1.x` (`Esp32_1/`, `ArduinoUno/`) | ❌ Tidak Didukung | Hanya arsip prototipe awal (tidak memiliki watchdog & memiliki bug pin UART). |

---

## 2. Pelaporan Kerentanan Keamanan Siber (Responsible Disclosure)

Jika Anda menemukan celah keamanan pada firmware ESP32, protokol UART, autentikasi API `banuamanu.id`, atau konfigurasi GitHub Actions:

1. **JANGAN membuat GitHub Issue publik** untuk kerentanan keamanan aktif.
2. Gunakan fitur **GitHub Security Advisories** (*Tab Security → Report a vulnerability*) di repositori ini, atau hubungi maintainer secara privat melalui email: **`muhammadqhiran@gmail.com`** dengan subjek `[SECURITY] BanuaManu KandangAyam - <Ringkasan>`.
3. Sertakan deskripsi kerentanan, dampak potensial, langkah reproduksi, dan saran mitigasi (jika ada).
4. Kami menargetkan respons awal maksimal dalam **72 jam** dan koordinasi perbaikan sebelum pengungkapan publik.

---

## 3. Praktik Wajib Keamanan IoT (Deployment Produksi)

Sebelum memasang perangkat di rumah pribadi atau lingkungan produksi, pastikan hal berikut:

- **Pisahkan Kredensial dengan `secrets.h`:** Salin `firmware_v2/ESP32_MainController/secrets.h.example` ke `secrets.h`. Jangan pernah meng-commit `secrets.h`, password Wi-Fi, atau `DEVICE_API_KEY` asli ke GitHub. Jika API Key tidak sengaja ter-push, **segera cabut (*revoke*) dan regenerasi token baru** di dashboard `banuamanu.id`.
- **Aktifkan Verifikasi Sertifikat TLS (`HTTPS_SKIP_CERT_VERIFY false`):** Pada kode default prototipe, `HTTPS_SKIP_CERT_VERIFY` diset `true` untuk memudahkan pengujian awal. Untuk **produksi**, wajib ubah ke `false` dan lengkapi sertifikat Root CA resmi (`ISRG Root X1` penuh dari Let's Encrypt) pada `config.h` guna mencegah serangan *Man-in-the-Middle (MITM)*.
- **Ganti Password Default Hotspot Setup:** Ubah `AP_SETUP_PASSWORD` dari default `banuamanu123` menjadi sandi unik per unit di `secrets.h`.
- **Token Unik Per Perangkat:** Setiap unit kandang wajib memakai `DEVICE_ID` dan `DEVICE_API_KEY` tersendiri (jangan berbagi satu token untuk banyak kandang).
- **Validasi Input Remote Config:** Backend `banuamanu.id` wajib menerapkan autentikasi Bearer Token berbasis hash, rate-limiting (maks. ~12 req/menit/device), dan validasi rentang setpoint aman sebelum menyimpannya ke database.

---

## 4. Peringatan Keselamatan Kelistrikan & Hardware (WAJIB!)

> **⚠️ BAHAYA TEGANGAN TINGGI AC 220V!**
> Proyek ini terhubung ke listrik rumah tangga AC 220V di area lembap/berair (kandang ayam). Kesalahan perakitan dapat menyebabkan **sengatan listrik fatal, kebakaran, atau kerusakan komponen**.

1. **Selalu putus daya PLN (cabut steker & turunkan MCB)** sebelum menyentuh kabel, PCB, atau terminal relay.
2. **Proteksi Arus & Kebocoran:** Wajib pasang **MCB 1P 2A** pada jalur **Fasa (L)** (verifikasi dengan tespen), dan sangat disarankan menambahkan **ELCB / RCCB 30mA** untuk pemakaian rumahan di area basah.
3. **Isolasi Fisik:** Seluruh modul elektronik (termasuk sisi bawah PCB modul relay yang beraliran 220V) wajib dipasang memakai **spacer nilon** di dalam **Box Panel Waterproof IP65** yang tertutup rapat dengan *cable gland*.
4. **Proteksi Beban Induktif:**
   - Wajib pasang **Dioda Flyback `1N5408`** paralel terbalik pada Pompa 12V DC (`R1` & `R3`).
   - Wajib pasang **RC Snubber** paralel `COM–NO` pada setiap beban AC 220V (`R2` / `R4`).
5. **Proteksi Level Tegangan 3.3V ESP32:** Wajib pasang **Voltage Divider `1kΩ / 2kΩ`** pada seluruh sinyal 5V yang masuk ke ESP32 (`Gas AO → D32`, `ECHO → D26`, `TX Arduino → D16`).
6. **Penafian (*Disclaimer*):** Pengembang menyediakan skema dan firmware ini sebagaimana adanya (*as-is*) sesuai [Lisensi MIT](LICENSE). Perakitan kelistrikan AC 220V dan keselamatan operasional di lapangan sepenuhnya menjadi tanggung jawab perakit/pengguna; konsultasikan dengan teknisi listrik berlisensi bila ragu.
