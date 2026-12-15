## Ringkasan Perubahan
<!-- Jelaskan secara singkat apa yang diubah dan mengapa perubahan ini dibutuhkan -->

## Issue Terkait
<!-- Contoh: Closes #12 atau Relates to #15 -->
- Closes #

## Jenis Perubahan
<!-- Beri tanda [x] pada opsi yang sesuai -->
- [ ] 🐛 Bug Fix (perbaikan bug tanpa mengubah kontrak API/hardware)
- [ ] ✨ Fitur Baru (penambahan fitur firmware, sensor, atau integrasi `banuamanu.id`)
- [ ] ⚡ Perubahan Hardware / Skema KiCad / Peta Pin / BOM
- [ ] 🛡️ Peningkatan Keamanan Listrik / Watchdog / Fail-Safe
- [ ] 📝 Dokumentasi (README, panduan, spesifikasi API, konfigurasi GitHub)
- [ ] 🔧 Chore / CI-CD / Refactoring

## Target Komponen yang Terdampak
- [ ] `firmware_v2/ESP32_MainController` (ESP32 Dev Module)
- [ ] `firmware_v2/Arduino_RelayController` (Arduino Mega 2560 / Uno)
- [ ] `3dDesign/Kandang_Ayam_IoT_KiCad` (Skema & BOM KiCad)
- [ ] `docs/` (Dokumentasi & Kontrak API `banuamanu.id`)
- [ ] `.github/` (Workflow CI/CD & Konfigurasi Repositori)

## Pengujian yang Sudah Dilakukan
<!-- Jelaskan hasil uji bench / uji kompilasi / log Serial Monitor -->
- [ ] Kompilasi ESP32 (`esp32:esp32:esp32`) berhasil tanpa error
- [ ] Kompilasi Arduino Uno & Mega 2560 berhasil tanpa error
- [ ] Uji bench / lapangan pada perangkat nyata (sertakan log atau foto bila relevan)
- [ ] Perubahan hanya dokumentasi / konfigurasi (tidak menyentuh firmware/hardware)

## Checklist Keselamatan & Kebersihan Kode (WAJIB)
- [ ] **Tidak ada kredensial asli** (`DEVICE_API_KEY`, password Wi-Fi, token, atau file `secrets.h`) yang ikut ter-commit.
- [ ] **Pinout & Proteksi Terjaga:** Tidak menukar kembali pin UART (`RX2=16`, `TX2=17`), tetap menggunakan `#define DHT_SENSOR_TYPE DHT22` untuk modul V182, serta tidak melemahkan proteksi Voltage Divider / Flyback / Watchdog.
- [ ] **Fail-Safe Terjaga:** Perubahan kontrol pompa/misting tetap mempertahankan hysteresis, RH interlock, max pump runtime timeout, dan Arduino heartbeat fail-safe.
- [ ] **Dokumentasi Sinkron:** Perubahan pin, parameter `config.h`, atau payload JSON sudah diperbarui di `docs/`.

## Catatan Tambahan / Screenshot / Log Serial
<!-- Tempelkan potongan log Serial Monitor, tangkapan layar KiCad, atau catatan review di sini -->
