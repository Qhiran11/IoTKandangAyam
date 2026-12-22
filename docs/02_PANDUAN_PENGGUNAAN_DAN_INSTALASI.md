# Panduan Instalasi, Kalibrasi, Penggunaan & Pemeliharaan — Smart Layer Coop (`BanuaManu.id` v2.1)

Dokumen ini merupakan panduan praktis langkah demi langkah untuk konfigurasi terbaru (**4x DHT11 + 1x DS18B20 Waterproof + Gas MQ + Ultrasonik**) lengkap dengan **Monitoring Lokal lewat Browser HP (`http://192.168.4.1`)**. Referensi visual gambar rangkaian tersedia di folder [`hardware/schematics/`](../hardware/schematics/).

---

## Bagian A — Panduan Perakitan & Wiring Hardware (Teknisi / Pengembang)

### A.1 Aturan Keselamatan Listrik (WAJIB DIPATUHI!)
1. **Pastikan kabel PLN 220V dicabut** saat merakit atau mengubah kabel apa pun.
2. **Putus jalur Fasa (L), bukan Netral (N):** Cek dengan tespen kabel mana yang berarus (menyala), masukkan jalur Fasa ke **MCB 1P 2A**, baru disebar ke Adaptor 12V dan terminal `COM` relay beban AC 220V.
3. **Setel Buck Converter 12V → 5V sebelum menyambung ESP32/Arduino:** Nyalakan adaptor 12V saja, ukur output Buck Converter dengan multimeter, putar trimpot hingga tepat **5.00V DC** (jangan >5.2V!).
4. **Pasang Dioda Flyback pada kedua Pompa 12V DC (`R1` Mist & `R3` Air Minum):**
   ```text
   (+) Pompa 12V (dari NO Relay) ----+---- [Katoda / Garis Putih Dioda 1N5408]
                                     |                     |
   (-) Pompa 12V (ke GND 12V)   -----+---- [Anoda Dioda 1N5408]
   ```
   > **Peringatan:** Pastikan garis putih (katoda) dioda menghadap ke kutub **positif (+12V)**! Jika terbalik, adaptor akan korsleting saat relay menyala.
5. **Pasang RC Snubber paralel pada `COM–NO`** untuk setiap beban AC 220V (Kipas AC / Lampu AC).
6. **Common Ground (GND):** Satukan semua jalur GND (PSU 12V, Buck 5V, ESP32, Arduino, Modul Relay, semua sensor).
7. **Box Panel IP65 & Spacer Nilon:** Bagian bawah PCB modul relay terbuka dan beraliran 220V! Wajib pasang spacer plastik dan simpan seluruh kontroler di dalam box kedap percikan air.

### A.2 Rangkaian Pengaman Logika (3 Jalur Voltage Divider + 1 Jalur Pull-Up DS18B20)

*(Lihat ilustrasi detail pada [`hardware/schematics/03_Rangkaian_Proteksi_Daya_Relay_v2.1.png`](../hardware/schematics/03_Rangkaian_Proteksi_Daya_Relay_v2.1.png).)*

1. **1x Sensor Suhu Waterproof DS18B20 (`D4`) — Pull-Up Dicabang (BUKAN Diseri!):**
   ```text
   Merah  -> +3.3V ESP32
   Hitam  -> GND
   Kuning --------+-------- Pin D4 ESP32
                  |
             [Resistor 4.7kΩ]
                  |
               +3.3V ESP32
   ```
2. **3x Jalur Pembagi Tegangan 5V → 3.33V (`1 kΩ` & `2 kΩ`):**
   Terapkan rangkaian identik di bawah ini untuk **tiga jalur**:
   - **Jalur 1:** `AO` Sensor Gas MQ → Pin `D32` ESP32
   - **Jalur 2:** `ECHO` Sensor Ultrasonik (jika VCC 5V / HC-SR04) → Pin `D26` ESP32
   - **Jalur 3:** `TX` Arduino (`Pin 18` Mega / `Pin 11` Uno) → Pin `D16 (RX2)` ESP32
   ```text
   Sinyal 5V (AO / ECHO / TX Arduino) --[ 1 kΩ ]--+-- Pin Input ESP32 (D32 / D26 / D16)
                                                  |
                                               [ 2 kΩ ]
                                                  |
                                                 GND
   ```
3. **4x Sensor DHT11 (`D33, D18, D19, D21`):**
   - `DHT11 #1` (Zona Kiri) → `D33` | `DHT11 #2` (Tengah) → `D18` | `DHT11 #3` (Kanan) → `D19` | `DHT11 #4` (Atas/Luar) → `D21`.
   - Semua VCC ke `+3.3V` ESP32 dan GND ke Common GND.
   - **Perhatian Modul PCB V182:** Urutan pin PCB hitam V182 adalah **`+` = 3.3V** (pinggir), **`out` = DATA** (tengah), **`-` = GND** (pinggir satunya). Jika terbaca `1.50°C / 24.1%`, ubah `DHTx_TYPE` sensor tersebut di `config.h` menjadi `DHT22`.
   - Panjang kabel DHT11 pada 3.3V sebaiknya **≤ 1.5–2 meter**, dan lindungi dari semprotan embun langsung dengan rumah plastik/jaring berventilasi hadap bawah.
4. **Sensor Ultrasonik JSN-SR04T (`D25 TRIG`, `D26 ECHO`):**
   - Pasang probe di tengah tutup tangki air minum menghadap lurus ke permukaan air.
   - **Kritis (Blind Spot):** Sisakan jarak kosong minimal **25 cm** antara muka probe dan batas permukaan air tertinggi (*100% penuh*). Jika tangki pendek, tambahkan pipa ekstensi PVC 10–15 cm di atas tutup tangki tempat probe dipasang!
   - Beri sedikit kemiringan pada tutup tangki atau oles tipis lapisan hidrofobik di tepi casing agar tetesan embun tidak menggenang tepat di membran sensor.
5. **Magnetic Float Switch (Opsional Sangat Disarankan, `D27`):**
   - Pasang di ketinggian ~2 cm di bawah bibir lubér tangki air minum.
   - Sambungkan 1 kabel ke `GND`, 1 kabel ke `D27`, lalu ubah `#define USE_FLOAT_SWITCH true` di `config.h`.

---

## Bagian B — Instalasi Software & Upload Kode Program

### B.1 Persiapan Arduino IDE & Library (Hanya 4 Library Eksternal!)
1. Pasang **Arduino IDE 2.x** dan tambahkan Board Manager **ESP32 by Espressif Systems** (mendukung versi 2.x maupun 3.x).
2. Buka **Library Manager** (`Ctrl+Shift+I`) lalu instal **4 library** berikut:
   - `OneWire` by Paul Stoffregen
   - `DallasTemperature` by Miles Burton
   - `DHT sensor library` by Adafruit (+ terima instalasi `Adafruit Unified Sensor`)
   - `ArduinoJson` by Benoit Blanchon (v6 atau v7 — kode otomatis kompatibel keduanya!)
   - *(Catatan v2.1: Tidak perlu lagi `WiFiManager`! Local Web Server HP, Captive Portal DNS, dan halaman pengaturan Wi-Fi sudah dibangun memakai library bawaan ESP32.)*

### B.2 Upload Firmware 1 — Arduino Relay Safety Controller
1. Buka file `firmware_v2/Arduino_RelayController/Arduino_RelayController.ino`.
2. Pada baris 33–34, pilih board yang Anda pakai:
   - Untuk **Arduino Mega 2560**: aktifkan `#define BOARD_ARDUINO_MEGA` dan beri komentar pada `BOARD_ARDUINO_UNO`.
   - Untuk **Arduino Uno**: biarkan `#define BOARD_ARDUINO_UNO` aktif (UART menggunakan `Pin 10` & `Pin 11`, sehingga kabel USB tidak perlu dicabut saat upload!).
3. Pilih Board & Port COM yang sesuai → klik **Upload**.
4. **Uji Cepat Arduino:** Buka Serial Monitor (`115200 bps`, Line Ending `Newline`), ketik `SET:0,1,0,0` lalu Enter → pastikan Relay 2 (Kipas) berbunyi *klik* dan LED IN2 menyala, lalu ketik `ALL:0` untuk mematikan kembali.

### B.3 Upload Firmware 2 — ESP32 Main Controller (v2.1)
1. **Siapkan Kredensial Lokal secara Aman (Disarankan untuk Pengguna Git/GitHub):**
   - Salin `firmware_v2/ESP32_MainController/secrets.h.example` menjadi `firmware_v2/ESP32_MainController/secrets.h`.
   - Isi `DEVICE_ID`, `DEVICE_API_KEY` (dari dashboard `banuamanu.id`), serta `LOCAL_AP_PASSWORD` unik di dalam `secrets.h`. File ini otomatis diabaikan `.gitignore` agar kredensial tidak bocor ke GitHub.
2. Buka file `firmware_v2/ESP32_MainController/ESP32_MainController.ino` di Arduino IDE — seluruh tab modul (`01_system_storage.ino` s.d. `08_local_web_server.ino`, `config.h`, `web_ui.h`, dan `secrets.h`) akan otomatis terbuka dan digabung saat kompilasi.
3. Sesuaikan nilai non-rahasia di tab `config.h`:
   - `DHT1_TYPE` s/d `DHT4_TYPE` (`DHT11`, atau ubah ke `DHT22` khusus modul biru PCB V182).
   - `GMT_OFFSET_SEC`: `25200` untuk **WIB (+7)**, `28800` untuk **WITA (+8)**, `32400` untuk **WIT (+9)**.
   - `DEFAULT_TANK_FULL_CM` & `DEFAULT_TANK_EMPTY_CM` sesuai ukuran fisik tangki air minum Anda.
   - Untuk produksi komersial, ubah `#define HTTPS_SKIP_CERT_VERIFY false` dan lengkapi sertifikat Root CA (lihat [`SECURITY.md`](../SECURITY.md)).
4. Pilih Board **ESP32 Dev Module** & Port COM ESP32 → klik **Upload**.
5. **Uji Langsung di Browser HP:** Sambungkan Wi-Fi HP ke **`BanuaManu-Coop-001`** → buka Chrome/Safari → ketik **`http://192.168.4.1`**! (Anda juga tetap bisa mengetik `STATUS` atau `JSON` di Serial Monitor `115200 bps`.)

---

## Bagian C — Prosedur Kalibrasi Sebelum Dipasang ke Kandang

### C.1 Kalibrasi 4x DHT11 & 1x DS18B20 Waterproof
1. Letakkan keempat modul DHT11 dan 1 probe DS18B20 berdekatan di ruangan yang sama selama 5 menit.
2. Buka **`http://192.168.4.1`** di browser HP (atau ketik `STATUS` di Serial Monitor ESP32).
3. Pastikan keempat DHT11 dan 1 DS18B20 terbaca normal:
   - Jika ada DHT11 yang terbaca `1.5°C / 24%`, berarti modul tersebut memakai protokol 16-bit PCB V182 → ubah `DHTx_TYPE` sensor tersebut menjadi `DHT22` di `config.h`.
   - Jika DS18B20 terbaca `TIDAK TERDETEKSI`, cek resistor pull-up `4.7 kΩ` pada Pin `D4` ke `+3.3V`.
4. Beri label fisik di kabel masing-masing sensor (`DHT1-KIRI`, `DHT2-TENGAH`, `DHT3-KANAN`, `DHT4-ATAS`, `DS18-AIR`).

### C.2 Kalibrasi Sensor Gas MQ-135 / MQ-137
1. Nyalakan sistem di **udara luar yang bersih dan terbuka** selama minimal **5–10 menit** (idealnya *burn-in* pertama kali selama 24 jam jika sensor masih baru dari pabrik).
2. Amati nilai `ADC` pada Serial Monitor (`STATUS`). Biasanya udara bersih berada di rentang **300 – 800**.
3. Catat nilai baseline udara bersih tersebut (`B`). Atur ambang batas awal di `config.h` atau web:
   - `GAS_SAFE_ADC` ≈ `B + 400`
   - `GAS_WARN_ADC` ≈ `B + 700` (pemicu kipas exhaust)
   - `GAS_DANGER_ADC` ≈ `B + 1500` (pemicu alarm bahaya web)
4. Uji respons dengan mendekatkan kain lembap yang diberi sedikit cairan amonia/pembersih kaca beramonia (atau uji asap tipis untuk MQ-135) — pastikan nilai ADC melonjak dan kipas (`R2`) otomatis menyala.

### C.3 Kalibrasi Tangki Air Minum (Ultrasonik)
1. Pasang probe ultrasonik di tutup tangki dalam posisi final.
2. Saat tangki **kosong** (pada batas minimal air layak minum), ketik `STATUS` dan catat angka `Jarak: XX.X cm` → masukkan ke `DEFAULT_TANK_EMPTY_CM` (misal `55.0`).
3. Isi tangki hingga **penuh maksimal** (pastikan tetap ≥25 cm dari muka probe JSN-SR04T), catat `Jarak: YY.Y cm` → masukkan ke `DEFAULT_TANK_FULL_CM` (misal `25.0`).
4. Uji simulasi **Air Habis**: turunkan level air di bawah 25% → pastikan Relay 3 (`Pompa Minum`) menyala dan otomatis mati ketika air mencapai 85%.
5. Uji simulasi **Fail-Safe Anti-Kering**: cabut selang masuk pompa lalu picu pengisian → pastikan dalam ≤25 detik (atau 60 detik timeout) pompa otomatis terkunci mati (`NO_LEVEL_RISE_DRY_RUN`)! Ketik `RESET_FAULT` (atau tekan Reset di web) untuk membuka kunci setelah diperbaiki.

---

## Bagian D — Panduan Penggunaan untuk Pemilik Rumah (*End-User Guide*)

### D.1 Monitoring Awal Langsung dari Browser HP (Tanpa Internet & Tanpa Aplikasi!)
1. Letakkan kandang di area teduh/semi-terbuka, pastikan tangki sumber air terisi, lalu nyalakan listrik & naikkan **MCB 2A**.
2. Ambil HP Anda (Android atau iPhone) → buka Pengaturan Wi-Fi → sambungkan ke **`BanuaManu-Coop-001`** (password: **`banuamanu123`**). *(Jika HP menampilkan "Tidak ada internet, tetap terhubung?", pilih **Tetap Terhubung / Keep Wi-Fi**.)*
3. Buka Chrome atau Safari di HP → ketik **`http://192.168.4.1`** (atau ketuk notifikasi Captive Portal yang muncul otomatis).
4. **Dashboard Lokal Real-Time langsung terbuka!** Pantau 4x DHT11, 1x DS18B20, Gas MQ, Level Air Minum, THI, serta ubah mode **AUTO / MANUAL** untuk menguji tiap relay langsung dari layar HP.

### D.2 Menghubungkan ke Wi-Fi Rumah & Website `https://www.banuamanu.id/` (Saat Siap Online)
1. Pada halaman **`http://192.168.4.1`** di browser HP, ketuk tab **`Pengaturan & Wi-Fi`**.
2. Masukkan **Nama Wi-Fi Rumah (SSID)** dan **Password Wi-Fi Rumah**.
3. Centang **`Aktifkan kirim data otomatis ke banuamanu.id`**, lalu masukkan **Device ID** dan **API Key** Anda.
4. Anda juga dapat mengatur jarak penuh/kosong tangki (`cm`) dan ambang batas suhu di halaman yang sama, lalu klik **`Simpan Pengaturan ke ESP32`**.
5. Setelah tersambung ke Wi-Fi rumah, selain dipantau jarak jauh lewat `https://www.banuamanu.id/`, dashboard lokal tetap bisa dibuka dari rumah lewat **`http://banuamanu.local`** maupun via Wi-Fi AP `http://192.168.4.1`.
6. **Reset Wi-Fi Rumah:** Tahan tombol Reset (`GPIO 14`) selama **5 detik** untuk menghapus kredensial Wi-Fi rumah dan kembali ke mode lokal.

### D.3 Membaca Status di Dashboard Lokal & Website `https://www.banuamanu.id/`
- **Status Termal (`NYAMAN` / `WASPADA` / `HEAT_STRESS`):**
  - Hijau (`NYAMAN`): Suhu < 28°C dan THI < 72. Kondisi ideal ayam bertelur.
  - Kuning (`WASPADA`): Suhu 28–30°C atau THI 72–75. Kipas otomatis aktif.
  - Merah (`HEAT_STRESS`): Suhu > 30°C atau THI ≥ 76. Kipas + Embun intermiten aktif. Cek ketersediaan air minum dan berikan vitamin/elektrolit (Vita Stress) bila berlangsung lama!
- **Status Udara / Amonia (`AMAN` / `WASPADA` / `BAHAYA`):**
  - Jika sering masuk `WASPADA`/`BAHAYA` meski kipas menyala, segera bersihkan baki kotoran di bawah kandang dan taburi zeolit/sekam kering!
- **Status Air Minum (`0–100%` & `Pump Fault`):**
  - Jika muncul peringatan **`Pump Fault (Dry-Run/Timeout)`**, berarti tangki sumber air habis, selang terlepas, atau pompa tersumbat. Isi ulang tangki sumber lalu klik tombol **Reset Pompa** di dashboard web.
- **Mode `AUTO` vs `MANUAL`:**
  - Disarankan selalu menggunakan mode **`AUTO`**. Gunakan mode **`MANUAL`** hanya saat pengujian atau pembersihan kandang.

---

## Bagian E — Checklist Pra-Penyalaan & Matriks Troubleshooting

### E.1 Checklist Pra-Penyalaan (Pre-Power Audit v2.1)
- [ ] Kabel Fasa (L) PLN sudah dicek dengan tespen dan melewati MCB 2A.
- [ ] RC Snubber terpasang paralel pada `COM–NO` untuk semua beban AC 220V.
- [ ] Dioda Flyback `1N5408` terpasang paralel terbalik (garis putih ke `+12V`) pada Pompa Mist & Pompa Air Minum.
- [ ] Output Buck Converter sudah diukur multimeter tepat **5.00V DC**.
- [ ] Ketiga Voltage Divider (`1kΩ & 2kΩ`) terpasang pada: `Gas AO -> D32`, `ECHO -> D26`, dan `TX Arduino -> D16`.
- [ ] 1x Resistor Pull-Up `4.7 kΩ` untuk DS18B20 (`D4`) sudah terpasang dicabang ke `+3.3V` (bukan diseri).
- [ ] Keempat sensor DHT11 (`D33, D18, D19, D21`) mendapat VCC `+3.3V`, urutan pin sesuai PCB, dan terlindung dari semprotan embun langsung.
- [ ] Seluruh GND terhubung menjadi satu Common Ground.
- [ ] Pengujian putus kabel UART: dalam 30 detik Arduino mematikan `R1` & `R3` serta menyalakan `R2` (Kipas).

### E.2 Matriks Troubleshooting Lapangan
| Gejala | Kemungkinan Penyebab | Solusi |
|---|---|---|
| DS18B20 terbaca `nan` / `-127°C` | Resistor 4.7kΩ dipasang seri (salah), belum terpasang, atau kabel data putus. | Cabang resistor 4.7kΩ dari pin Data (`D4`) ke `+3.3V`, cek sambungan kabel kuning. |
| DS18B20 terbaca `85.00°C` terus | Kabel VCC/GND longgar atau daya 3.3V drop. | Perkuat sambungan kabel merah/hitam, cek tegangan 3.3V ESP32. |
| Salah satu DHT11 terbaca `1.50°C` / `24.1%` | Modul tersebut menggunakan protokol 16-bit PCB V182, sementara `config.h` masih `DHT11`. | Ubah `DHTx_TYPE` sensor tersebut di `config.h` menjadi `DHT22`. |
| DHT11 terbaca `PUTUS` / `nan` | Pin PCB tertukar (`+`, `out`, `-`) atau kabel terlalu panjang (>2 m pada 3.3V). | Cek urutan pin PCB, perpendek kabel, atau tambah resistor pull-up `4.7 kΩ` ke `+3.3V`. |
| HP tidak mau membuka `http://192.168.4.1` | HP otomatis beralih ke data seluler karena Wi-Fi AP tidak punya internet. | Matikan sementara Data Seluler HP (atau pilih *"Tetap terhubung ke Wi-Fi ini"*), pastikan mengetik `http://` (bukan `https://`). |
| ESP32 restart saat pompa/kipas mati | Tidak ada Dioda Flyback pada pompa DC atau RC Snubber pada kipas AC, atau PSU 12V < 5A. | Pasang Dioda `1N5408` di pompa DC, RC Snubber di kipas AC, dan gunakan PSU 12V 5A–10A. |
| Pembacaan Ultrasonik `nan` atau selalu 100% | Jarak air terlalu dekat (<20 cm *blind spot* JSN-SR04T) atau ada tetesan embun di muka sensor. | Naikkan posisi probe ≥25 cm di atas permukaan air maks; lap muka sensor & beri kemiringan tutup. |
| Arduino terus masuk mode Fail-Safe (Kipas nyala terus) | Pin UART RX/TX tertukar, Common GND putus, atau baudrate tidak 9600. | Pastikan `ESP32 D17 (TX2) -> Arduino RX` dan `Arduino TX -> Divider -> ESP32 D16 (RX2)`, cek GND bersama. |
| Misting tidak menyala padahal suhu >30°C | Kelembapan udara (RH) sudah ≥ 75% (proteksi anti-sauna aktif) atau sedang masa cooldown 3 menit. | Ini **normal dan disengaja** demi kesehatan ayam petelur tropis! Kipas tetap bekerja untuk pendinginan angin. |

---

## Bagian F — SOP Pemeliharaan Berkala (Rumahan)
- **Harian:** Ambil telur, cek sekilas dashboard `banuamanu.id`, pastikan pakan cukup dan nipple drinker menetes normal saat disentuh.
- **Setiap 2–3 Hari:** Tarik baki kotoran, buang kotoran ke komposter/kantong, taburi ulang sedikit sekam kering/zeolit agar bau amonia tetap nol.
- **Mingguan:** Bersihkan filter air inline misting & periksa apakah ada nozzle mampet; lap permukaan probe ultrasonik & kasa jaring kipas dari debu bulu.
- **Bulanan:** Kuras & sikat tangki header air minum agar tidak berlumut; cek kekencangan terminal baut listrik di box panel; periksa baseline sensor gas MQ di udara segar.
