# MIKIKO Smart Farming — Portable Soil Tester UI/UX v0.1

## 1. Konsep visual

### Alternatif A — Field Light (dipilih)
Latar ivory/hijau pucat, teks forest green, kartu putih, fokus hijau segar, dan peringatan warna tanah/oranye. Dipilih untuk menjaga keterbacaan di luar ruangan dan membedakan status tanpa bergantung pada warna saja.

### Alternatif B — Terra Dark
Latar forest gelap, kartu hijau tua, teks putih, aksen lime dan terracotta. Karakter teknologi lebih kuat dan cocok untuk kondisi teduh/low-light, tetapi bukan pilihan utama untuk pemakaian kebun pada siang hari.

## 2. Daftar layar

| No. | File | Fungsi |
|---|---|---|
| 01 | `01_pilih_demplot_fokus.png` | Daftar demplot; DMP-002 sedang fokus, belum dikonfirmasi |
| 02 | `02_demplot_kosong.png` | Belum ada demplot lokal; UKUR nonaktif |
| 03 | `03_siap_mengukur_7in1.png` | Siap ukur; mode 7-IN-1 dan tombol UKUR fokus |
| 04 | `04_siap_mengukur_fokus_ubah.png` | Mode NPK terpilih; fokus joystick pada UBAH DEMPLOT |
| 05 | `05_sedang_mengukur.png` | Aktivitas baca sensor tanpa persentase progres palsu |
| 06 | `06_hasil_ukur_7in1_demo.png` | Hasil 7 parameter; angka adalah data demo |
| 07 | `07_hasil_ukur_mode_npk_demo.png` | Hasil NPK; parameter lain bertanda TIDAK DIUKUR |
| 08 | `08_status_menunggu.png` | Tersimpan lokal, menunggu pengiriman |
| 09 | `09_status_mengirim.png` | Permintaan sedang dikirim; belum dianggap sukses |
| 10 | `10_status_terkirim.png` | Server telah mengonfirmasi penerimaan |
| 11 | `11_status_gagal_offline.png` | Pengiriman gagal/offline; data tetap lokal |
| 12 | `12_error_sensor_timeout.png` | Sensor timeout dan langkah pemeriksaan |
| 13 | `13_profil_sensor_raw.png` | Profil belum diverifikasi; nilai RAW tanpa satuan fisik |
| 14 | `14_peringatan_baterai_rendah.png` | Tegangan rendah; nilai volt tetap ditampilkan |
| 15 | `15_baterai_tidak_valid.png` | Pembacaan baterai tidak valid; simpan null, bukan nol |
| 16 | `16_hasil_belum_tersedia.png` | Tidak ada hasil sensor valid |
| 17 | `17_pilih_demplot_offline.png` | Daftar lokal tersedia ketika offline |
| 18 | `18_menu_tindakan_hasil.png` | Menu aksi hasil: ukur lagi, ganti demplot, status pengiriman |
| Konsep B | `concept_B_terra_dark_pilih_demplot.png` | Visual alternatif Terra Dark |

Semua file layar adalah PNG **320 × 240 px** tepat. Label `DEMO` pada header preview menandai angka voltase, angka sensor, waktu, dan ID ilustrasi sebagai data contoh; label ini dihilangkan pada firmware produksi.

## 3. Navigasi joystick

- **Atas/Bawah:** pindahkan fokus satu komponen/item. Pada daftar demplot, pindahkan baris aktif.
- **SW:** konfirmasi fokus saja. Pada daftar demplot, SW mengonfirmasi demplot lalu membuka halaman Siap Mengukur. SW baru memulai pembacaan jika fokus berada pada tombol UKUR.
- **Kiri:** kembali ke layar sebelumnya; pada konfirmasi demplot kembali ke daftar.
- **Kanan:** detail/halaman berikutnya bila tersedia (contoh hasil → status pengiriman).
- Fokus wajib terlihat dengan border 2 px hijau, aksen lime, atau fill berbeda. Komponen disabled tidak menerima aktivasi.

### Perilaku per layar

| Layar | Atas/Bawah | SW | Kiri | Kanan |
|---|---|---|---|---|
| Pilih demplot | Pindah antarbaris | Konfirmasi demplot, **tidak mengukur** | Kembali | Detail demplot bila tersedia |
| Daftar kosong | Tidak ada fokus aktif | Tidak ada aksi ukur | Kembali | Tidak ada aksi |
| Siap mengukur | Fokus berurutan: mode 7-IN-1, mode NPK, UKUR, UBAH DEMPLOT | Ubah mode / mulai ukur / buka daftar sesuai fokus | Kembali ke daftar | Detail instruksi bila tersedia |
| Sedang mengukur | Fokus dikunci | Tidak memulai ulang; SW dapat meminta pembatalan terkonfirmasi bila firmware mendukung | Minta batal dengan konfirmasi | Tidak ada aksi |
| Hasil | Navigasi area/kartu bila diperlukan | Buka menu tindakan hasil | Kembali ke siap ukur tanpa menghapus record | Buka status pengiriman |
| Menu hasil | Pilih UKUR LAGI / PILIH DEMPLOT LAIN / STATUS PENGIRIMAN | Jalankan aksi fokus | Kembali ke hasil | Detail hasil bila tersedia |
| Status menunggu | Navigasi tindakan bila ada | Coba kirim bila koneksi tersedia | Kembali ke hasil | Detail antrean |
| Status mengirim | Fokus dikunci | Tidak mengirim duplikat | Kembali ke hasil (pengiriman tetap berjalan) | Detail request bila tersedia |
| Status terkirim | Navigasi informasi ACK | Selesaikan/kembali ke siap ukur | Kembali ke hasil | Detail konfirmasi server |
| Status gagal/offline | Fokus pada retry/detail | Retry dengan measurement_id yang sama | Kembali ke hasil | Buka detail error |
| Sensor timeout | Fokus COBA LAGI / KEMBALI | Jalankan pilihan | Kembali | Detail diagnostik bila tersedia |
| Profil RAW | Navigasi nilai mentah | Buka menu hasil | Kembali | Status pengiriman |
| Baterai rendah/tidak valid | Fokus aksi yang tersedia | Acknowledge / kembali | Kembali | Detail baterai bila tersedia |
| Hasil belum tersedia | Fokus UKUR ULANG / UBAH DEMPLOT | Jalankan pilihan | Kembali | Tidak ada aksi |
| Daftar offline | Pindah hanya pada plot valid di cache | Konfirmasi plot lokal; tidak mengukur | Kembali | Detail plot bila tersedia |

Pada semua layar, arah Kanan hanya aktif bila ada halaman detail/berikutnya. Jika tidak ada tujuan, arah tersebut tidak mengubah state dan tidak boleh memicu aksi tersembunyi.

### State machine

`PILIH_DEMPLOT → SIAP_MENGUKUR → SEDANG_MENGUKUR → HASIL → STATUS_PENGIRIMAN`

Dari HASIL, tombol SW membuka menu tindakan (`18_menu_tindakan_hasil.png`): `UKUR LAGI` (kembali ke SIAP_MENGUKUR dengan plot yang sama), `PILIH DEMPLOT LAIN` (membuat pilihan untuk sesi berikutnya), atau `STATUS PENGIRIMAN`. Tidak ada transisi langsung dari PILIH_DEMPLOT ke SEDANG_MENGUKUR.

## 4. Identitas demplot dan pengukuran

- `plot_id` adalah primary identity / foreign key yang diterbitkan oleh sistem MIKIKO dan **tidak boleh dibuat ulang oleh firmware**. Nama demplot dapat berubah; `plot_id` tidak berubah.
- Saat aksi UKUR diterima, firmware membuat immutable snapshot konteks pengukuran: `measurement_id`, `device_id`, `plot_id`, `plot_name_snapshot`, `mode`, dan waktu jika sumber waktu valid.
- Seluruh hasil dan retry pengiriman menggunakan snapshot yang sama. Pemilihan demplot berikutnya tidak boleh mengubah `plot_id` pada hasil lama.
- Untuk offline, pilih hanya dari daftar demplot valid yang tersimpan pada cache lokal. Cache menyimpan minimal `plot_id`, nama terkini, status aktif/valid, dan versi sinkronisasi. Bila tidak ada entri valid, UKUR dinonaktifkan.
- Jangan mengirim hanya `plot_name`; database dan aplikasi mobile mengelompokkan hasil dengan `plot_id`. `plot_name_snapshot` hanya metadata historis/presentasi.

Contoh payload handoff (nilai hanya ilustrasi struktur, bukan hasil nyata):

```json
{
  "measurement_id": "M-<device>-<sequence>",
  "device_id": "SOIL-001",
  "plot_id": "DMP-001",
  "plot_name_snapshot": "Cabai Blok A",
  "mode": "7_IN_1",
  "measured_at": "2026-10-30T10:42:00+08:00",
  "time_valid": true,
  "results": {
    "n": {"value": 42, "unit": "mg/kg", "quality": "valid"},
    "p": {"value": 28, "unit": "mg/kg", "quality": "valid"},
    "k": {"value": 165, "unit": "mg/kg", "quality": "valid"},
    "moisture": {"value": 58, "unit": "%", "quality": "valid"},
    "temperature": {"value": 27.4, "unit": "degC", "quality": "valid"},
    "ec": {"value": 1.25, "unit": "mS/cm", "quality": "valid"},
    "ph": {"value": 6.4, "unit": "pH", "quality": "valid"}
  },
  "sensor_profile_id": "<verified-profile-id>",
  "sensor_profile_verified": true,
  "data_quality": "valid",
  "battery_voltage_v": 3.91,
  "sync_status": "pending"
}
```

Untuk tegangan baterai yang tidak valid, kirim `battery_voltage_v: null`, bukan `0`. Waktu diisi hanya bila RTC/NTP/time source valid; selain itu `measured_at: null` dan `time_valid: false` (boleh menambahkan monotonic timestamp untuk diagnostik, tetapi jangan tampilkan sebagai waktu kalender).

## 5. Status sinkronisasi

1. **MENUNGGU:** hasil sudah committed ke penyimpanan lokal; server belum menerima.
2. **MENGIRIM:** request sedang aktif; server belum memberi ACK.
3. **TERKIRIM:** hanya setelah respons server mengonfirmasi `measurement_id` diterima/dipersimpan.
4. **BELUM TERKIRIM / GAGAL:** koneksi tidak tersedia atau request gagal. Hasil tetap bisa dibaca dan retry memakai `measurement_id` yang sama.

Gunakan operasi idempotent: server memakai `measurement_id` sebagai unique key untuk mencegah duplikasi saat retry. Jangan menandai terkirim hanya karena Wi-Fi tersambung atau HTTP request telah dikirim.

## 6. Penanganan nilai dan kualitas

- Data belum tersedia: `--`, bukan `0`.
- Mode NPK: moisture, temperature, EC dan pH ditandai `TIDAK DIUKUR`.
- Profil sensor belum diverifikasi: tampilkan nilai bertanda `RAW`; jangan menambahkan satuan fisik atau interpretasi agronomi.
- Sensor timeout: jangan menampilkan data sesi sebelumnya sebagai hasil baru. Tampilkan error dan opsi ulangi.
- Hasil belum tersedia: tampilkan empty state, bukan kartu berisi nol.
- Kualitas data idealnya disimpan per parameter (`valid`, `out_of_range`, `timeout`, `not_measured`, `raw_unverified`) serta kualitas agregat sesi.
- Baterai: tampilkan simbol, tegangan aktual dan status berbasis threshold terkalibrasi. Jangan membuat persentase kapasitas tanpa model baterai/kurva yang tervalidasi; jangan menampilkan charging kecuali rangkaian memang menyediakan sinyal status charging.

## 7. Dimensi dan token visual

- Canvas: 320 × 240 px, landscape.
- Header: tinggi 28 px; footer: y=218, tinggi 22 px.
- Margin horizontal 10 px; card radius 5–7 px; jarak standar 4–6 px.
- Judul layar 13 px bold; nilai utama 14–17 px bold; teks utama 8–10 px; metadata minimal 7,5 px. Hindari label penting lebih kecil dari itu.
- Pada halaman Siap Mengukur, mode disusun vertikal agar navigasi Up/Down konsisten dengan geometri layar.
- Palet utama di `design_tokens.json`. Kontras status disertai label dan ikon.
- Ikon: stroke sederhana 2 px pada grid 24×24; aset PNG tersedia pada 24×24 dan 16×16, transparan.

## 8. Catatan implementasi ESP32-C3 + ILI9341

### Rendering
- Aset SVG adalah sumber desain; ESP32-C3 tidak perlu merender SVG/PNG runtime. Untuk firmware, convert ikon ke bitmap 1-bit mask atau RGB565 array dan simpan di flash (`PROGMEM`).
- Gunakan satu library tampilan (misalnya TFT_eSPI atau LovyanGFX) dan pin SPI yang disesuaikan dengan wiring nyata.
- Set koordinat landscape 320×240. Validasi orientasi, offset, rotasi dan urutan byte warna dengan color-bar test.
- RGB565: gunakan konversi library seperti `color565(r,g,b)`; jangan hardcode byte-swapping sampai diuji pada panel/driver. Bila bitmap RGB565 tampak bertukar warna, uji fungsi swap byte library.

### Partial redraw / flicker
- Jangan membuat full-screen framebuffer 320×240×16-bit secara default: kebutuhan mentahnya 153.600 byte (150 KiB) per buffer, belum termasuk heap dan stack.
- Gambar background/header/footer sekali per screen transition. Saat nilai sensor atau baterai berubah, bersihkan dan gambar ulang **hanya rectangle nilai** yang berubah.
- Pisahkan UI statis dan dynamic region: battery value, connection state, measurement value, sync pill, focus outline.
- Hindari `fillScreen()` dalam loop polling. Hindari animasi berat; pada loading cukup gunakan indikator sederhana yang berubah lambat atau redraw area kecil.
- Jika perlu sprite, batasi ke area kecil (mis. 146×39 px untuk satu kartu) atau line buffer. Pantau heap minimum dan fragmentasi.
- Update angka hanya bila value/status berubah; beri deadband/format tetap untuk mencegah teks berkedip akibat refresh terlalu sering.

### Joystick
- Baca analog X/Y dengan dead-zone dan hysteresis; lakukan debounce untuk SW.
- Hasilkan event `UP/DOWN/LEFT/RIGHT/SELECT` (bukan mengubah fokus pada setiap sampel ADC). Gunakan key-repeat terkontrol ketika tuas ditahan.
- Fokus UI dikelola oleh state machine; satu komponen fokus pada satu waktu.

### Logging/sync
- Commit record lengkap ke microSD/penyimpanan lokal sebelum mulai upload.
- Setelah online, kirim antrean satu per satu atau batch; hanya ubah status lokal menjadi sent setelah ACK server berisi measurement_id yang cocok.
- Retry tidak membuat record baru. Simpan cursor/jurnal sinkronisasi terpisah dari payload measurement.

## 9. Batasan sebelum firmware final

1. Pastikan model dan versi sensor RS485 7-in-1, register Modbus, baud rate, parity, scaling, unit, dan rentang valid diverifikasi dengan datasheet/vendor serta pengujian referensi. Jangan memakai angka demo pada UI sebagai kalibrasi.
2. Tetapkan sensor profile version. Unit fisik hanya diaktifkan setelah profil diverifikasi.
3. Kalibrasi voltage divider dan ADC ESP32-C3; tentukan threshold low-battery dari datasheet sel, proteksi, beban puncak dan uji lapangan.
4. Definisikan sumber waktu (RTC atau NTP). Jam tidak valid tidak boleh menghasilkan timestamp palsu.
5. Definisikan format API/ACK dengan backend MIKIKO, unique constraint measurement_id, dan aturan cache plot.

## 10. Isi paket

- `screens/`: 18 screen state PNG ukuran 320×240, ditambah satu preview konsep Terra Dark.
- `icons/svg/`: ikon vektor transparan sebagai source.
- `icons/png_24/`: ikon transparan 24×24.
- `icons/png_16/`: ikon transparan 16×16.
- `overview_utama.png`: empat layar utama dalam preview gabungan.
- `screens_contact_sheet.png`: lembar kontak seluruh 18 layar utama.
- `icons_contact_sheet.png`: pratinjau 22 ikon.
- `concept_comparison.png`: perbandingan visual Field Light dan Terra Dark.
- `design_tokens.json`: token warna, layout, dan aturan dasar.
