# MIKIKO Soil Tester — ESP32-C3 + RS485 7-in-1 + TFT 2,2 inci + HW-504

Firmware v0.10.0 untuk ESP32, satu probe RS485/Modbus, TFT SPI ILI9341
240×320, dan joystick HW-504 lima pin sebagai pengganti push button terpisah.
Layar dipakai mendatar (320×240).

**Baru v0.10.0:** koneksi Wi-Fi dan pemasangan alat ke aplikasi MIKIKO; ambil
daftar kebun Firebase sebelum jumlah/pilihan demplot; simpan dan kirim hasil
secara otomatis dengan identitas akun/kebun/demplot yang tetap. Data RAW sensor
fisik ditampilkan terpisah dari simulasi. [Panduan integrasi](docs/FIREBASE_INTEGRATION.md).
Unggah dan uji Wi-Fi fisik dijadwalkan bersama pengguna; firmware aktif terakhir
tetap v0.9.1 sampai proses unggah dilakukan.

**Baru v0.9.1:** atas/bawah untuk navigasi, kiri untuk kembali, kanan untuk
memilih/mengonfirmasi. **SW khusus mulai ukur pada halaman SIAP**, memakai mode
yang sudah dipilih. Konfirmasi jumlah dan demplot memakai kanan. MENU ALAT pada
SIAP membuka hasil terakhir, antrean dan info/baterai, termasuk sebelum pengukuran.
Ukuran teks tetap besar.

**v0.9.0:** atur jumlah demplot di alat → pilih demplot → UKUR. Jumlah
disimpan di NVS dan ditawarkan kembali saat boot; konfirmasi jumlah dan lokasi
tetap diperlukan. Katalog bawaan menyediakan Zona A–Z (1–26 demplot), dengan
identitas Zona A/B/C yang sama seperti sebelumnya. Huruf utama 15–20 px, angka
hasil 28 px, dan angka jumlah 48 px. Hasil 7-in-1 dibagi halaman NPK dan lingkungan.
[Panduan jumlah demplot dan teks besar](docs/PLOT_COUNT_LARGE_TEXT.md).

**v0.8.1:** profil perangkat terpasang `esp32c3_battery` memakai **4800 baud,
8N1, slave 1**, sesuai balasan sensor dengan CRC valid. Pembersihan RX sebelum
MAX485 beralih menerima mencegah byte lokal `00` mengacaukan alamat balasan.
Pembacaan NPK dan 7-in-1 lewat alur normal telah berhasil dan tersimpan di NVS;
satuan/skala tetap belum dikonfirmasi, sehingga hasil tetap RAW. Tersedia
[diagnostik USB baca-saja](docs/MODBUS_DIAGNOSTICS.md).

**v0.8.0:** wajah robot animasi setelah 60 detik tanpa input. Input pertama
hanya membangunkan layar dan memulihkan halaman sebelumnya. [Panduan mode wajah](docs/IDLE_ROBOT_FACE.md).

**Baru v0.7.0:** Field Light dari kit UI/UX, font bitmap, ikon asli, mode vertikal
dan menu tindakan hasil. Fitur demplot v0.6.0 tetap tersedia: pilih demplot sebelum ukur, UI berikon, identitas lokasi pada
JSON, dan antrean flash delapan hasil. [Panduan UI, demplot dan protokol USB](docs/TFT_UI_DEMPLOT.md).
Pin profil baterai dan kalibrasi tetap sama; PDF v0.5.0 tetap menjadi acuan kabel.

**Panduan pin lama v0.4.0, tanpa A08007:** [ESP32-C3 + HW-504 + TFT + MAX485](docs/MIKIKO-Konfigurasi-Pin-ESP32C3-HW504-TFT-v0.4.0.pdf)
berisi tiga halaman tabel GPIO, koneksi daya, dan diagram buffer RS485.

**Panduan gabungan pin dan daya:** [PDF lengkap ESP32-C3 + 18650 + J5019](docs/MIKIKO-Konfigurasi-Lengkap-ESP32C3-18650-J5019.pdf)
mencakup GPIO, TFT, joystick, MAX485, sensor, baterai, sakelar dan pengisian.
PDF gabungan sekarang memakai **profil `esp32c3_battery` v0.5.0**: pindahkan
TFT CS GPIO10→GPIO8, DC GPIO3→GPIO10, lalu A08007 S→GPIO3. Pasang pull-up
4,6 kΩ dari CS ke 3,3 V (10 kΩ juga boleh). Lihat halaman 7 untuk sambungan DPST dan kalibrasi.

**Tambahan daya baterai (draf):** [PDF 18650 1 sel + J5019](docs/MIKIKO-Konfigurasi-Daya-18650-J5019-DRAF.pdf)
dan [catatan rancangan daya](docs/POWER_18650_J5019.md). Sensor telah dikonfirmasi
menerima 4,5–30 V; target boost 5,0 V. Label BAT+/BAT-, VOUT+/VOUT-, IN+/IN-
dan USB-C dikonfirmasi pengguna; proteksi dan kemampuan arus belum terverifikasi.

**Voltage sensor A08007:** [sambungan, status dan kalibrasi](docs/VOLTAGE_SENSOR_A08007.md).
Resistor 3012/7501 memberi faktor nominal 5,0133. Profil `esp32c3_battery`
menampilkan voltase, NORMAL/RENDAH/KRITIS dan JSON `battery_status`, tanpa
persentase/charging. Profil default `esp32c3` mempertahankan tata pin lama dan
tidak membaca baterai. Firmware baterai telah diunggah dan TFT dikonfirmasi
normal. Modul A08007 pengganti/ADC sudah diuji pada sumber 3V3: multimeter
3,27 V dan hasil firmware sekitar 3,27 V setelah koreksi satu titik
982277 ppm. Pengukuran sel sehat belum diuji; sel lama dilaporkan 0,11 V
dan tidak digunakan/diisi.

Kanan memilih jumlah, demplot, mode dan menu. SW memulai pengukuran hanya
pada halaman SIAP setelah demplot dikonfirmasi. Hasil berhasil masuk antrean NVS
yang bertahan setelah restart sampai diterima penghubung USB.
Pin RS485 dan input SW tetap sama. **Wiring TFT ESP32-C3 berubah dari v0.3.0**
untuk menyediakan dua input analog joystick: SCK GPIO0 → GPIO20,
MOSI GPIO1 → GPIO21, dan RESET GPIO20 → 3,3 V (reset melalui perintah SPI).

Setelah memilih demplot, klik UKUR untuk membaca ketujuh parameter.
Perintah `n` memilih mode NPK, `a` memilih 7-in-1, lalu `m` memulai pembacaan
hanya pada halaman siap dengan demplot terkonfirmasi. Koneksi membaca register tanpa mengubah
alamat, baud rate, atau kalibrasi probe.

Pengguna mengonfirmasi **ESP32-C3** dan **sensor RS485 7-in-1**. Pin awal mengikuti
board **ESP32-C3 Super Mini** pada rancangan MIKIKO. Target kedua tersedia
untuk **ESP32 DevKit / WROOM-32 tanpa PSRAM**. Pilih target sesuai chip dan pin
board yang benar. Target ini belum mencakup ESP32-S3 atau ESP32-C6.

## Status spesifikasi sensor

Pengguna mengonfirmasi modul **MAX485 TTL-to-RS485**. Kode model sensor,
manual, tegangan suplai probe, dan bentuk/pin modul MAX485 belum dikonfirmasi.
Nama 7-in-1 hanya menyebut jumlah parameter; alamat register dan faktor skala
tetap harus dicocokkan dengan probe yang dibeli. Dua contoh tersedia:

| Parameter | Contoh berurutan (default) | Contoh terpisah / JXBS-style |
|---|---|---|
| Kelembapan tanah | `0x0000`, ×0,1 % | `0x0012`, ×0,1 % |
| Suhu, signed 16-bit | `0x0001`, ×0,1 °C | `0x0013`, ×0,1 °C |
| EC | `0x0002`, ×1 µS/cm | `0x0015`, ×1 µS/cm |
| pH | `0x0003`, ×0,1 | `0x0006`, ×0,01 |
| N | `0x0004`, ×1 mg/kg | `0x001E`, ×1 mg/kg |
| P | `0x0005`, ×1 mg/kg | `0x001F`, ×1 mg/kg |
| K | `0x0006`, ×1 mg/kg | `0x0020`, ×1 mg/kg |

Contoh berurutan merujuk peta register WoMaster ES107-Soil; contoh terpisah
merujuk manual JXBS-3001-TR. Keduanya memakai contoh slave `1`, `9600 baud`,
`8N1`, function `0x03`. **Ini bukan identifikasi otomatis sensor pengguna.**
Parameter lain unsigned 16-bit; suhu memakai two's complement. Layout, baud,
dan skala dapat berbeda antar model atau revisi manual.

Khusus profil `esp32c3_battery`, `platformio.ini` mengganti baud menjadi **4800**
berdasarkan uji perangkat 2026-11-01. Balasan register `0x0000`–`0x0006` telah
terbaca, tetapi kecocokan nama parameter, satuan dan kalibrasi belum diverifikasi.
Jangan menandai profil tervalidasi hanya karena komunikasi sudah berhasil.

Firmware tetap dapat mencoba membaca profil contoh, tetapi hasil diberi
`quality: "profile_unverified"` dan hanya ditampilkan sebagai **RAW**. Cocokkan
manual/label sensor sebelum mengaktifkan satuan mg/kg. Firmware ini belum
mendukung nilai float 32-bit atau register multiword.

## Wiring

Tabel berikut untuk modul **MAX485 standar 5 V** dengan pin `RO`, `DI`, `DE`,
`/RE` yang dikendalikan manual. **RO tidak disambungkan langsung ke ESP32-C3.**
Pasang buffer/level shifter 5 V → 3,3 V pada jalur RO. Modul berbasis MAX3485
3,3 V mempunyai wiring suplai berbeda; jangan menganggapnya identik dengan MAX485.

| Sambungan | ESP32-C3 Super Mini | ESP32 DevKit / WROOM-32 |
|---|---|---|
| MAX485 `RO` → buffer 5 V→3,3 V → UART RX | GPIO4 | GPIO16 |
| RS485 `DI` ← UART TX | GPIO5 | GPIO17 |
| RS485 `DE` dan `/RE` disatukan | GPIO6 | GPIO18 |
| HW-504 `SW` (pengganti push button) | GPIO7 | GPIO19 |
| HW-504 `GND` | GND | GND |
| GND transceiver | GND | GND |
| `VCC` MAX485 | 5 V sesuai spesifikasi modul | 5 V sesuai spesifikasi modul |

Untuk MAX485 standar, sinyal 3,3 V dari TX ESP32 dan direction GPIO memenuhi
level HIGH input `DI`/`DE`/`/RE` pada datasheet. Jalur balik **RO** dapat berlevel
5 V sehingga perlu penyesuaian sebelum masuk RX ESP32. Memberi suplai 3,3 V
ke chip MAX485 standar tidak sesuai rentang operasi normalnya.

Contoh buffer penerima: **SN74LVC1G125**, dengan VCC 3,3 V, GND bersama,
input `A` dari RO MAX485, output `Y` ke RX GPIO4, dan `/OE` LOW untuk aktif.
Gunakan bypass 100 nF dekat VCC/GND. Input chip ini menerima sampai 5,5 V dan
output mengikuti VCC. Perhatikan nama pin/fungsi sesuai paket IC atau modul
buffer yang dipakai; nomor kaki fisiknya tidak diasumsikan di sini.

```text
MAX485 RO ──→ A [buffer 5 V→3,3 V] Y ──→ GPIO4 ESP32-C3
ESP32-C3 GPIO5 ─────────────────────────→ MAX485 DI
ESP32-C3 GPIO6 ─────────────────────────→ MAX485 DE + /RE
ESP32-C3 GPIO7 ←── SW HW-504 (klik menghubungkan SW ke GND)
MAX485 VCC ──→ 5 V; buffer VCC ──→ 3,3 V; seluruh GND nonisolated bersama
```

- SW HW-504 memakai `INPUT_PULLUP` dan aktif LOW. Klik joystick menghubungkan
  SW ke GND; tidak diperlukan tombol UKUR terpisah.
- Terminal sensor `A` → RS485 `A`, dan sensor `B` → RS485 `B`. Identifikasi
  fungsi kabel melalui label/manual; warna kabel tidak dijadikan acuan di sini.
- Catu sensor memakai **tegangan sesuai label sensor**, terpisah dari GPIO.
  Jangan memilih 5 V atau 12 V sebelum mengetahui rentang suplai probe.
  Untuk transceiver nonisolated, satukan GND catu sensor dan GND ESP32.
  Modul isolated harus mengikuti wiring referensi modulnya sendiri.
- Untuk transceiver yang otomatis berganti arah, set
  `MIKIKO_RS485_AUTO_DIRECTION 1` di konfigurasi lokal dan jangan pasang kabel
  direction GPIO. Cocokkan pin `TXD/RXD` dengan definisi pada manual modul;
  tabel `RO/DI` di atas menjelaskan arah sinyal, bukan label semua jenis modul.
  Konfirmasi rangkaian pembatas/penyesuai level pada modul otomatisnya juga.
- Kabel pendek di meja cukup untuk uji awal. Bias dan terminasi bus mengikuti
  topologi serta rangkaian yang sudah ada pada sensor/modul; jangan menambahkan
  resistor tanpa memeriksa terminasi bawaan.

GPIO0/1 dipakai sebagai ADC1 joystick, GPIO4–7 untuk RS485/SW, dan GPIO20/21
untuk SPI layar. USB GPIO18/19 dan strapping GPIO2/8/9 tetap tidak digunakan
oleh rangkaian eksternal ini. Gunakan nomor **GPIO**, bukan urutan kaki fisik.

### Joystick HW-504 lima pin

| Pin HW-504 | ESP32-C3 Super Mini | ESP32 DevKit / WROOM-32 |
|---|---|---|
| `GND` | GND bersama | GND bersama |
| `+5V` / `VCC` | **3,3 V** | **3,3 V** |
| `VRx` | GPIO0 (ADC1) | GPIO32 (ADC1) |
| `VRy` | GPIO1 (ADC1) | GPIO33 (ADC1) |
| `SW` | GPIO7 | GPIO19 |

Walaupun pin daya modul sering dicetak `+5V`, pada rangkaian ini berikan
**3,3 V** supaya output analog dan pull-up SW tetap sesuai level ESP32.
Jangan sambungkan catu 5 V ke HW-504 pada wiring ini. VRx/VRy adalah output
analog, bukan I2C atau tombol digital. Cocokkan nama pin pada modul;
urutan fisik konektor tidak diasumsikan.

Biarkan joystick di tengah dan tidak ditekan saat alat dinyalakan. Firmware
merata-ratakan sampel pusat pada startup; nilai di luar 1350–1950 mV memakai
pusat cadangan 1650 mV. Input tetap harus kembali ke tengah sebelum aktif,
termasuk setelah transaksi Modbus. Gerakan perlu stabil 60 ms, dengan ambang
aksi 450 mV dari pusat dan zona pelepasan 200 mV. Posisi miring yang ditahan
tidak mengulang navigasi; kembalikan ke tengah untuk aksi berikutnya.

Sumbu menggunakan `analogReadMilliVolts()` dengan attenuation 11 dB, sehingga
ambang tidak mengasumsikan tegangan 3,3 V selalu sama dengan raw ADC 4095.
Pada gerakan diagonal, hanya sumbu yang paling jauh dari pusat menghasilkan aksi.
Jika orientasi pemasangan berbeda, atur `include/config_local.h` lalu upload ulang:

```cpp
#define MIKIKO_JOYSTICK_SWAP_AXES 0 // 1 jika fungsi X/Y tertukar
#define MIKIKO_JOYSTICK_INVERT_X 0  // 1 jika kiri/kanan terbalik
#define MIKIKO_JOYSTICK_INVERT_Y 0  // 1 jika atas/bawah terbalik
```

### TFT SPI ILI9341 2,2 inci

Driver **ILI9341, 240×320** sudah dikonfirmasi pengguna. Bus SPI ditentukan
secara eksplisit melalui GPIO matrix, sehingga tidak mengambil GPIO4–7 yang
sudah dipakai RS485/tombol. Pemetaan bawaan SPI di contoh library berbeda;
ikuti tabel ini untuk firmware MIKIKO.

| Pin modul TFT | ESP32-C3 Super Mini | ESP32 DevKit / WROOM-32 |
|---|---|---|
| `SCK` / `CLK` | GPIO20 (bisa berlabel `RX`) | GPIO14 |
| `SDA` / `SDI` / `MOSI` | GPIO21 (bisa berlabel `TX`) | GPIO13 |
| `CS` | GPIO10 | GPIO27 |
| `DC` / `A0` / `RS` | GPIO3 | GPIO26 |
| `RESET` / `RST` | **3,3 V**, bukan GPIO | GPIO25 |
| `GND` | GND bersama | GND bersama |
| `SDO` / `MISO` | Tidak disambungkan | Tidak disambungkan |
| `VCC` | Sesuai spesifikasi modul TFT | Sesuai spesifikasi modul TFT |
| `LED` / `BL` | Sesuai rangkaian backlight modul | Sesuai rangkaian backlight modul |

Pada C3, RESET layar ditahan HIGH pada 3,3 V dan driver ILI9341 melakukan
software reset saat startup (`MIKIKO_TFT_RST_PIN=-1`). Jangan biarkan RESET
mengambang atau tetap terhubung ke GPIO20 yang sekarang menjadi SCK.
GPIO21 dapat mengeluarkan log UART saat boot; tambahkan pull-up 10 kΩ dari
CS layar ke 3,3 V agar layar tidak terpilih sebelum firmware berjalan.

Semua **sinyal logika TFT memakai 3,3 V**. Tegangan VCC harus mengikuti label
atau skema modul: papan yang mempunyai regulator dan papan tanpa regulator
dapat memerlukan suplai berbeda. Jangan memberikan 5 V ke pin sinyal.
Hubungkan LED/BL sesuai spesifikasi papan; LED tanpa resistor/pengatur arus
memerlukan pembatas arus. Firmware tidak mengendalikan backlight melalui GPIO.
Layar tidak memakai MISO, touchscreen, atau microSD. `SDA` di sini adalah data
SPI, bukan I2C. Jika ada pin SD/touch terpisah, jangan menghubungkannya ke tabel ini.

Gunakan kabel pendek untuk SPI (awali sekitar 10 cm), GND yang baik, dan catu
yang mencukupi ESP32 + layar. Di `include/config_local.h`:

```cpp
#define MIKIKO_TFT_ENABLED 1
#define MIKIKO_TFT_ROTATION 1      // 3 untuk membalik landscape 180 derajat
#define MIKIKO_TFT_SPI_HZ 20000000UL // coba 10000000UL jika tampilan terganggu
```

Pin berada di `platformio.ini`. Konflik pin layar, joystick, UART, dan SW ditolak
saat kompilasi. `MIKIKO_TFT_ENABLED 0` menyediakan mode Serial tanpa layar.

### Alur joystick dan layar

Lihat [panduan UI terbaru](docs/PLOT_COUNT_LARGE_TEXT.md). Boot dimulai pada
JUMLAH DEMPLOT. Atas/bawah menyesuaikan jumlah atau fokus, kanan memilih,
kiri kembali. Konfirmasi jumlah dan lokasi dengan kanan, lalu SW pada SIAP
memulai pembacaan. Kanan pada hasil membuka menu tindakan. MENU ALAT pada SIAP
membuka hasil terakhir, antrean dan info/baterai tanpa memulai pembacaan.
RAW tetap diberi label RAW. Mode NPK hanya menampilkan halaman nutrisi;
parameter lingkungan yang tidak diukur tetap null pada JSON. Hasil gagal
tidak menghapus antrean sebelumnya.

Paket terbaru `dist/MIKIKO-Soil-Tester-v0.9.1-HW504-TFT-ILI9341.zip` berisi source,
panduan, preview UI, dan binary ketiga profil. `firmware.bin` adalah **image aplikasi**,
bukan image seluruh flash; gunakan perintah upload PlatformIO di bawah.
Source ZIP tidak memuat `include/config_local.h` milik pengguna. Untuk
membuat paket lagi setelah build kedua target, jalankan
`python tools/package_firmware.py`.

## Konfigurasi sensor

1. Cocokkan manual sensor. Salin `include/config_local.example.h` (berurutan)
   atau `include/config_scattered.example.h` (terpisah) ke `include/config_local.h`.
2. Isi baud, serial format, slave ID, function `0x03`/`0x04`, serta register
   ketujuh parameter sesuai manual. Alamat memakai **offset Modbus zero-based**, bukan
   nomor referensi seperti `40031` (pada contoh tersebut offset-nya `0x001E`).
3. Jika register N/P/K tidak berurutan atau sensor hanya menerima satu register
   per permintaan, set `MIKIKO_READ_AS_BLOCK 0`.
4. Verifikasi encoding dan seluruh faktor konversi `MIKIKO_*_PER_COUNT`.
   Hanya jika seluruh register, encoding, dan satuan dikonfirmasi, set
   `MIKIKO_PROFILE_VERIFIED 1`. Suhu negatif dikonversi dari signed 16-bit.
5. Ubah jeda pemanasan `kSensorWarmupMs` di `include/config.h` sesuai sensor.
   Nilai awal 2 detik adalah jeda startup firmware, bukan jaminan probe stabil.
6. Build dan upload ulang sesudah mengubah konfigurasi.

`MIKIKO_READ_FULL_SENSOR 1` memilih mode awal seluruh tujuh parameter;
set `0` jika ingin mulai dari NPK saja. Perintah Serial `n` memilih
NPK saja, sedangkan `a` memilih seluruh tujuh parameter; keduanya tidak langsung mengukur.
Untuk layout berurutan, firmware membaca tujuh register dalam satu permintaan
jika `MIKIKO_READ_AS_BLOCK 1`. Untuk layout terpisah, NPK dibaca sebagai blok
atau satu-satu, lalu empat parameter lainnya diminta satu per satu.

`config_local.h` diabaikan Git. Contoh konfigurasi tetap tersedia di repo.
Untuk mengganti GPIO, edit build flags target yang sesuai di `platformio.ini`.

## Build, upload, dan Serial Monitor

Buka folder **`firmware/soil_tester`** sebagai proyek PlatformIO di VS Code.
Platform Espressif32 `7.1.1` dan ModbusMaster `2.0.1` dikunci agar build konsisten.
PlatformIO akan mengunduh paket yang diperlukan saat build pertama.

```powershell
# Jalankan dari firmware/soil_tester. Ganti COM7 dengan port board Anda.
pio device list

# ESP32-C3 dengan wiring A08007 aktif (CS8, DC10, ADC3)
pio run -e esp32c3_battery
pio run -e esp32c3_battery -t upload --upload-port COM3

# ESP32-C3 dengan wiring lama TANPA A08007 (CS10, DC3)
pio run -e esp32c3
pio run -e esp32c3 -t upload --upload-port COM7
pio device monitor -e esp32c3 --port COM7

# ESP32 DevKit / WROOM-32 (pilih ini jika chip bukan C3)
pio run -e esp32dev
pio run -e esp32dev -t upload --upload-port COM7
pio device monitor -e esp32dev --port COM7
```

Jika `pio` belum dikenali di PowerShell komputer ini:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32c3
```

Serial Monitor berjalan pada **115200 baud**, terpisah dari baud sensor.
Untuk C3 yang gagal masuk mode upload otomatis, tahan BOOT, tekan/lepas RESET,
lalu lepas BOOT dan coba upload. Tutup Serial Monitor sebelum upload. Jika
teks startup terlewat, kirim `c` untuk menampilkan konfigurasi.

## Penggunaan dan hasil

1. Nyalakan rangkaian dengan suplai yang sudah dikonfirmasi; lepas joystick
   agar posisi tengah dapat dibaca saat startup.
2. Atur JUMLAH DEMPLOT dengan atas/bawah, lalu kanan untuk menyimpan.
   Pada PILIH DEMPLOT, pilih lokasi dengan atas/bawah, lalu kanan untuk konfirmasi.
3. Tempatkan probe sesuai manual dan tunggu stabil.
4. Pilih baris 7-IN-1 atau NPK dengan atas/bawah lalu kanan bila perlu.
   Klik SW pada SIAP untuk mulai ukur; fokus menu tidak mengubah mode yang sudah dipilih.
5. Lihat kartu hasil atau pesan gagal. Pengukuran selanjutnya meminta
   persiapan ukur lagi pada demplot yang sama, atau konfirmasi demplot baru.
   Antrean USB menyimpan maksimal delapan hasil.

Debounce SW 40 ms menghasilkan satu pengukuran per klik pada SIAP. SW yang ditahan
tidak mengulang pengukuran dan harus dilepas stabil sebelum dapat memicu lagi,
termasuk bila sudah ditekan saat boot. Klik dan gerakan arah selama transaksi
berjalan diabaikan; kembalikan joystick ke tengah dan lepas SW setelahnya.

Format JSON v2, identitas demplot, ACK USB dan batas integrasi aplikasi
dijelaskan di [panduan protokol](docs/TFT_UI_DEMPLOT.md#kontrak-penghubung-database).

Setelah profil dikonfirmasi, `quality` menjadi `sensor_read`, dan JSON memuat
`n_mg_kg`, `p_mg_kg`, serta `k_mg_kg`. Pembacaan penuh juga memuat
`soil_moisture`, `soil_temperature`, `ec_us_cm`, dan `ph` setelah faktor skala
diterapkan. Konfirmasi profil menyatakan pemetaan data
sesuai manual; hal itu tidak menggantikan validasi akurasi sensor.

Timestamp masih `uptime_ms` sejak boot, bukan waktu kalender. `sequence` juga
kembali dari awal setelah restart. Tahap ini menampilkan hasil di TFT dan Serial;
antrean NVS delapan hasil tersedia, sedangkan pengiriman ESP-NOW/Firebase
dan penerimaan data nyata di aplikasi belum diterapkan.

## Menangani kegagalan

ModbusMaster memeriksa CRC, slave ID, dan function respons. Timeout pustaka
adalah 2 detik **per permintaan**; firmware mencoba maksimal dua kali untuk
gangguan komunikasi. Pada pembacaan terpisah terdapat hingga tujuh permintaan
per percobaan. Exception dari sensor tidak diulang otomatis.

| Pesan | Yang diperiksa |
|---|---|
| `timeout` / `0xE2` | Suplai probe, A/B, ground, baud/parity, ID, arah transceiver |
| `crc_error` / `0xE3` | Noise, sambungan longgar, baud, terminasi, kabel |
| `illegal_register` / `0x02` | Alamat dan jumlah register; cocokkan manual atau baca terpisah |
| `illegal_function` / `0x01` | Apakah sensor memakai function `0x03` atau `0x04` |
| `wrong_slave_id` / `0xE0` | Alamat sensor atau perangkat lain pada bus |
| `wrong_function` / `0xE1` | Function/protokol yang dikembalikan sensor |
| TFT putih/gelap | VCC dan backlight sesuai modul, GND, CS/DC/RST, driver ILI9341 |
| TFT bergaris/acak | Kabel SPI pendek, GND, suplai stabil; turunkan clock ke 10 MHz |
| TFT terbalik | Gunakan `MIKIKO_TFT_ROTATION 3`, lalu build/upload ulang |
| Joystick tidak bernavigasi | Daya 3,3 V, VRx/VRy ke pin ADC yang benar, lepas ke tengah, cek pusat ADC pada INFO/Serial `c` |
| Arah joystick tertukar | Atur SWAP_AXES / INVERT_X / INVERT_Y sesuai pemasangan |
| Klik SW tidak membaca | SW ke GPIO7 dan GND bersama; lepas stabil sebelum klik berikutnya |

Jika komunikasi gagal, firmware mengeluarkan `soil_error` atau `npk_error`; nilai nol atau hasil
pengukuran sebelumnya tidak diterbitkan sebagai pengukuran baru. Jika hanya
sebagian N/P/K berhasil dibaca, keseluruhan pengukuran tetap dinyatakan gagal.

## Referensi

- [Driver resmi Adafruit ILI9341](https://github.com/adafruit/Adafruit_ILI9341)
  dan [Adafruit GFX](https://github.com/adafruit/Adafruit-GFX-Library).
- [SPI Arduino ESP32: pemetaan pin eksplisit](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/spi.html).
- [HW-504 dengan suplai 3,3 V — contoh resmi VEGA/CDAC](https://vegaprocessors.in/blog/hw-504-joystick-with-aries-v2-0-board/).
- [ADC Arduino ESP32: pembacaan millivolt dan attenuation](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html).

- [ESP32-C3 hardware checklist — GPIO strapping dan USB](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/schematic-checklist.html)
- [UART Arduino ESP32](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/serial.html)
- [Peta register WoMaster ES107-Soil, halaman 3](https://www.womaster.eu/download_file_1_724.htm)
- [Manual JXBS-3001-TR, salinan dokumen produsen pada distributor](https://robu.in/wp-content/uploads/2025/02/R211460-JXBS-3001-TR-RS485-Soil-Multi-parameter-sensor-1-1.pdf)
- [ModbusMaster 2.0.1](https://github.com/4-20ma/ModbusMaster/tree/v2.0.1)
- [Spesifikasi Modbus](https://www.modbus.org/modbus-specifications)
- [Datasheet MAX485 — suplai 5 V dan level logika](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX1487-MAX491.pdf)
- [Datasheet SN74LVC1G125 — buffer input 5,5 V](https://www.ti.com/lit/ds/symlink/sn74lvc1g125.pdf)

## Pemeriksaan logika di komputer

```powershell
python tools/test_logic.py
```

Runner memakai LLVM Android NDK yang sudah tersedia di komputer pengembangan
Windows, atau `g++`/`clang++` pada Linux/macOS. Lokasi LLVM alternatif dapat
ditentukan lewat `--llvm-bin`. Pemeriksaan menjalankan header firmware yang
sebenarnya untuk dua layout sensor: debounce SW, klik ditahan, pelepasan sebelum
ukur ulang, rollover `millis()`, konversi suhu negatif, serta pemetaan/skala register.
Suite joystick memeriksa zona netral, jitter, posisi miring yang ditahan,
gerakan diagonal, kalibrasi, pembalikan arah, rollover, navigasi halaman, dan
pemilihan mode. Guard kompilasi menolak konflik GPIO, input analog pada pin
non-ADC1, serta rotasi portrait yang tidak didukung tampilan.
Stub Arduino hanya menyediakan tipe/konstanta untuk pengujian di komputer;
UART dan komunikasi dengan probe fisik tetap perlu diuji pada rangkaian.
