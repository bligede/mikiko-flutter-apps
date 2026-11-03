# TFT dan demplot — v0.7.0 / Field Light

Kontrol firmware terbaru v0.9.1: atas/bawah navigasi, kiri kembali, kanan pilih,
SW khusus ukur pada SIAP. Lihat [panduan terbaru](PLOT_COUNT_LARGE_TEXT.md).

ILI9341 320×240 mengikuti konsep **Field Light** pada folder
`MIKIKO_Soil_Tester_UIUX_v0_1`: latar krem, header forest green, kartu putih,
fokus hijau/lime, dan ikon 16 px asli dari paket desain. Font bitmap Vera
8/9/10/13/17 px disimpan di flash, beserta lisensinya pada `docs/licenses`.
Pin dan kalibrasi A08007
982277 ppm pada profil `esp32c3_battery` tetap sama.

## Penggunaan

1. Boot selalu membuka **PILIH DEMPLOT**. Atas/bawah memilih; SW mengonfirmasi.
   Klik ini belum mengukur.
2. Pada **SIAP MENGUKUR**, atas/bawah memilih **7-IN-1**, **NPK**, **UKUR** atau
   **Ubah demplot**. Klik baris mode memilihnya, tanpa membaca. Klik UKUR membaca
   sensor hanya setelah demplot dikonfirmasi.
3. **MEMBACA** menampilkan demplot dan nomor percobaan, tanpa persentase buatan.
   Lepaskan SW dan netralkan joystick.
4. Hasil menampilkan tujuh kartu. Mode NPK menampilkan `--` pada empat nilai
   yang tidak diukur. Profil belum terverifikasi menampilkan **RAW**.
5. SW pada hasil membuka **MENU HASIL**: **Ukur Lagi**, **Pilih Demplot Lain**,
   atau **Status Pengiriman**. Ukur Lagi kembali ke SIAP MENGUKUR pada demplot
   hasil tersebut; pengguna tetap harus klik UKUR. Pilih Demplot Lain meminta
   konfirmasi lokasi baru. Hasil lama mempertahankan identitas aslinya.
6. Kiri kembali; kanan menuju antrean/info sesuai halaman. SW pada antrean
   mengekspor ulang data lewat Serial USB. Pengiriman dikunci selama menunggu
   ACK, lalu menjadi BELUM TERKIRIM jika tidak ada ACK dalam 10 detik. Data
   tetap tersimpan dan pengiriman ulang memakai ID yang sama.
7. Dari daftar: kanan membuka INFO ALAT; SW membuka STATUS BATERAI.
   Dari INFO ALAT, kanan membuka antrean, termasuk sesudah pembacaan gagal.

Baterai menampilkan voltase/status, tanpa persentase atau klaim charging.
Sumber uji 3V3 ESP32 yang sebelumnya dipakai pada A08007 bukan sel baterai.
Pada uji USB v0.6.0 ADC membaca sekitar 3 mV dan status unreadable; masukan
tegangan saat ini belum valid. Firmware menampilkan `--`, tanpa menebak voltase.

## Katalog

Pilihan bawaan mengikuti aplikasi: `Zona A`, `Zona B`, `Zona C`, pada kebun
demo awal `farm-a`. TFT menandainya **Katalog demo / farm-a**. Katalog belum
diunduh dari Firebase dan tidak mengikuti pergantian kebun di aplikasi.
Sesuaikan dengan lokasi sebenarnya sebelum penggunaan nyata.

`plot_id` adalah identitas tetap; `plot_name` adalah salinan nama saat mengukur.
Jangan mengganti ID karena nama tampilan berubah. Edit `include/config_local.h`:

```cpp
// Gunakan ID yang benar-benar dipakai aplikasi/database.
#define MIKIKO_PLOT_CATALOG \
  {"farm-a", "Zona A", "Bedengan Cabai"}, \
  {"farm-a", "Zona B", "Bedengan Tomat"}
#define MIKIKO_PLOT_CATALOG_LABEL "Kebun percobaan / farm-a"
```

Maksimal 32 demplot; ID kebun maksimal 31 byte, ID/nama demplot 39 byte.
Identitas kosong/terlalu panjang ditolak sebelum membaca sensor.
Definisi `#define MIKIKO_PLOT_CATALOG` tanpa isi membuat katalog kosong dan
menonaktifkan pengukuran. Font TFT paling sesuai nama ASCII; gunakan nama
tampilan ASCII bila ID database memakai Unicode.

## Record dan antrean

Saat UKUR, firmware menyalin lokasi, mode, identitas perangkat, versi dan
sampel baterai. Perubahan pilihan berikutnya tidak mengubah record sebelumnya.
`measurement_id` berisi ID perangkat, MAC, nonce boot acak 64-bit dan urutan.
Gunakan ID tersebut untuk deduplikasi; urutan/uptime kembali dari awal saat boot.

Hasil berhasil disimpan pada antrean flash NVS berkapasitas **8 record** dengan
versi struktur dan CRC. Penulisan dibaca ulang untuk verifikasi. Antrean pulih
saat restart; pembacaan gagal tidak menghapus hasil lama. Antrean penuh memblokir
pengukuran baru sampai ada ACK. Hasil yang telah di-ACK hanya bertahan di RAM;
antrean ini bukan arsip historis seluruh hasil.

Jika penyimpanan gagal, hasil baru tetap di RAM dan keluar lewat USB dengan
`durable:false`; pengukuran selanjutnya diblokir. `q` mengekspor antrean dan
hasil RAM. Jangan matikan alat sebelum hasil RAM disalin. Blob tidak dikenal
atau rusak tidak dihapus otomatis. Ekspor antrean sebelum upgrade yang mengubah
struktur record internal.

## Kontrak penghubung database

**Belum ada transport langsung ke Firebase/ESP-NOW.** Flutter masih mempunyai
alur pengukuran demo. JSON USB v2 belum otomatis diterima aplikasi; integrasi
gateway/penghubung dan penerimaan data nyata di aplikasi masih diperlukan.

Serial USB 115200 menghasilkan JSON satu baris:

| Field | Arti |
|---|---|
| `protocol_version` | `2` |
| `measurement_id`, `device_id`, `firmware_version` | Sumber/deduplikasi |
| `farm_id`, `plot_id`, `plot_name` | Lokasi yang dikunci saat mulai |
| `mode`, `sequence`, `attempts` | `7in1`/`npk`, urutan, percobaan |
| `uptime_ms`, `started_uptime_ms` | Waktu relatif boot asal record |
| `timestamp`, `clock_valid` | `null`, `false`; belum ada RTC/NTP |
| `quality`, `raw` | `profile_unverified`/`sensor_read`, register asli |
| `n_mg_kg`, `p_mg_kg`, `k_mg_kg`, dll. | Hanya bila profil terverifikasi |
| `battery_voltage_mv`, `battery_status`, `battery_sample_uptime_ms` | Sampel awal; voltase invalid `null` |
| `durable`, `sync_status` | Flash/RAM; `pending_bridge_ack` |

Mode NPK memberi RAW moisture/temperature/EC/pH `null`, bukan nol.
Modbus gagal menghasilkan `soil_error`/`npk_error` dengan identitas lokasi.

Penghubung harus memvalidasi versi/quality, menyimpan secara idempoten berdasarkan
`measurement_id`, lalu mengirim `ACK <measurement_id>` diakhiri LF (`\n`).
Kirim satu baris lengkap dalam dua detik. ACK hanya menghapus ID yang cocok
setelah perubahan antrean berhasil disimpan. ACK asing/rusak/terlalu panjang
diabaikan. TFT menampilkan **DITERIMA VIA USB**, bukan klaim commit Firebase.
Perangkat mempercayai penghubung USB dan tidak memverifikasi cloud sendiri.

Penerima mengisi waktu penerimaan sebenarnya di server; jangan menganggap uptime
sebagai waktu kalender. Model Flutter saat ini membutuhkan timestamp dan semua
nilai fisik; RAW/NPK parsial memerlukan jalur penerimaan tersendiri, tanpa
mengisi parameter yang tidak diukur dengan nol.

## Diagnostik

| Serial | Fungsi |
|---|---|
| `s` | Klik SW sesuai halaman |
| `+`, `-`, `<`, `>` | Bawah, atas, kiri, kanan |
| `m` | Ukur hanya setelah konfirmasi, fokus UKUR |
| `n`, `a` | Pilih NPK/7-in-1, tidak langsung mengukur |
| `q` | Ekspor ulang antrean/hasil RAM |
| `c`, `j`, `b` | Konfigurasi, joystick, baterai |
| `d`, `r`, `h` | Gambar ulang, reinit TFT, bantuan |

`python tools/test_logic.py` menguji input, konfirmasi, salinan identitas,
kapasitas antrean, ACK, pemulihan/korupsi blob dan penjagaan pin.
`python tools/preview_ui.py` merender panggilan asli `src/display.cpp` dengan
shim GFX. Gambar `dist/ui-preview/MIKIKO-TFT-preview.png` memakai **data simulasi
khusus preview**, tidak dikirim ke perangkat/database. Preview bukan bukti
sambungan layar fisik sudah bekerja.

## Implementasi desain

- Header 28 px, footer y=218 dengan tinggi 22 px; konten 320×240 mendatar.
- Mode vertikal sesuai arah joystick, fokus border dua piksel dan aksen lime.
- Kartu hasil mengikuti susunan 3+2+2; EC terverifikasi ditampilkan dalam
  mS/cm (nilai uS/cm dibagi 1000 hanya untuk tampilan). JSON tetap uS/cm.
- Profil RAW mempunyai halaman tersendiri; satuan fisik tidak ditampilkan.
- Tidak ada framebuffer seluruh layar. Pindah fokus memperbarui kartu lama/baru;
  baterai diperbarui hanya jika format voltase/status berubah.
- Tombol Serial `d` memaksa gambar ulang; `r` menginisialisasi ulang panel.
- Struktur antrean NVS tetap sama dengan v0.6.0; update UI tidak menghapus antrean.
- Nama tanaman/ID DMP dan nilai dari mockup tidak dimasukkan sebagai data alat.
  Katalog aktual tetap farm-a / Zona A,B,C sampai disesuaikan pengguna.
- Tidak ada label DEMO pada firmware. Angka ilustrasi hanya berada pada
  tool preview komputer, bukan pada sensor, firmware produksi, atau database.

Aset dapat dibuat ulang dengan `python tools/generate_ui_assets.py` (Pillow
dan ReportLab). Build PlatformIO memakai header yang sudah dihasilkan dan
tidak memerlukan kedua paket tersebut. Sumber ikon/token disertakan dalam paket.
