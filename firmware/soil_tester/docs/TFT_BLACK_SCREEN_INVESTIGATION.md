# Pemeriksaan TFT hitam — 31 Oktober 2026

Status: **selesai — masalah kabel ditemukan pengguna; halaman UKUR sudah terlihat**.

## Bukti yang sudah dikumpulkan

- Pengguna menyatakan wiring mengikuti PDF firmware v0.4.0, termasuk TFT
  RESET ke 3,3 V, SCK ke GPIO20, MOSI ke GPIO21, CS GPIO10, dan DC GPIO3.
  VCC dan LED diberikan 3,3 V; backlight menyala tetapi gambar tetap hitam.
- Pengguna tidak melihat regulator pada PCB. Ini belum mengidentifikasi
  model PCB, driver, atau rentang suplai modul.
- ESP32-C3 di COM3 merespons perintah Serial firmware v0.4.0 dengan pin yang
  sesuai. Identitas ESP32-C3 QFN32 revisi v0.4 dikonfirmasi esptool.
- Restart saat TFT sudah diberi daya tidak menghasilkan gambar, menurut pengguna.
- Program diagnostik khusus TFT berhasil dikompilasi, diunggah, dan diverifikasi
  hash-nya. Program mengirim pola merah/hijau/biru/putih/hitam tanpa transaksi sensor.
- Dengan SPI 20 MHz, pengguna tetap melihat hitam sepanjang tes.
- Dengan SPI 1 MHz, pin dan suplai tidak berubah; pengguna tetap melihat hitam.
- Serial menunjukkan inisialisasi kembali dan pengiriman frame pada 1 MHz.
  MISO tidak terhubung; log pengiriman tidak membuktikan respons controller LCD.

## Program yang sedang berjalan

ESP32 sudah dikembalikan ke firmware soil tester normal **v0.4.0** di COM3.
Mode uji warna tidak lagi berjalan. Frekuensi SPI kembali ke konfigurasi
normal **20 MHz**, dengan pemetaan pin yang sama seperti PDF.

Firmware utama tidak memerlukan perubahan kode. Perintah pemulihan yang dipakai:

```powershell
pio run -e esp32c3 -t upload --upload-port COM3
```

## Hasil akhir

- Pengguna menyatakan TFT berhasil terhubung setelah masalah kabel ditemukan.
  Jalur atau bentuk kerusakan kabel tidak dijelaskan.
- Upload firmware normal berhasil; hash flash diverifikasi esptool.
- Perintah Serial `c` mengonfirmasi firmware soil tester v0.4.0 dan GPIO yang sesuai.
- Pengguna mengonfirmasi halaman **UKUR**, dengan pilihan **7-IN-1 / NPK**, sudah terlihat.
- Tidak ada perubahan tegangan VCC atau pemetaan GPIO yang dilakukan oleh firmware.
- Gerakan fisik joystick dan hasil probe belum dikonfirmasi; profil sensor masih RAW.

Kasus ini tidak memerlukan penggantian driver atau peningkatan VCC.
Log pemulihan: `mikiko-soil-restore-after-cable-fix.log` dan
`mikiko-soil-restored-normal-serial.log`, dalam `D:/Wahyu/.tools/`.

Log pemeriksaan berada di `D:/Wahyu/.tools/` dengan awalan `mikiko-tft-`.
