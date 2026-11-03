# Wajah robot saat idle — v0.8.0

Kontrol firmware terbaru v0.9.1: atas/bawah navigasi, kiri kembali, kanan pilih,
SW khusus ukur pada SIAP. Lihat [panduan terbaru](PLOT_COUNT_LARGE_TEXT.md).

Setelah **60 detik tanpa input UI**, TFT beralih ke wajah robot cyan pada latar
hitam dengan bingkai neon, mengikuti referensi pengguna. Wajah memenuhi layar;
header, kartu pengukuran, dan indikator baterai tidak ditimpa ke atas animasi.

Gerakan otomatis mencakup pandangan mata, kedipan, gerakan naik-turun halus,
dan sembilan ekspresi dalam siklus sekitar 30 detik: netral, senang, wink,
penasaran, fokus, kaget, lelah, sedih, dan ceria. Ekspresi ini hanya animasi;
tidak menyatakan kondisi sensor, baterai, penyakit tanaman atau status kirim.

## Kembali ke aplikasi

- Gerakkan joystick atau klik SW. **Input pertama hanya membangunkan layar**,
  tanpa berpindah menu, mengukur, atau mengirim data.
- Halaman, fokus, mode, dan pilihan demplot sebelumnya tetap tersimpan.
- Lepaskan SW dan kembalikan joystick ke tengah sebelum memberi input berikutnya.
- SW/tuas yang terus ditahan dianggap masih menerima input; layar tidak masuk
  mode idle sampai tidak ada input selama satu menit.
- Noise ADC di dalam dead zone tidak dianggap input.

Selama pembacaan sensor atau penantian ACK, layar tidak beralih ke wajah.
Setelah transaksi selesai, pengguna mendapatkan waktu untuk melihat hasil.
Antrean pengukuran, parser ACK, dan pembacaan baterai tetap bekerja.

## Rendering

- Target animasi maksimal 20 frame/detik; tidak memakai delay panjang.
- Wajah digambar secara vektor ke buffer 272×176 piksel, dua bit per piksel.
  Dua buffer memakai total **23.936 byte RAM**; tidak ada framebuffer RGB565
  seluruh layar atau alokasi berulang setiap frame.
- Renderer membandingkan frame lalu mengirim hanya run piksel yang berubah.
  Bingkai dan logo digambar sekali saat masuk idle.
- Bitmap memakai empat warna: hitam, cyan, putih, dan cyan redup untuk glow.

## Diagnostik dan pengujian

Serial `c` menampilkan `IDLE_FACE active=... idle_ms=... timeout_ms=60000 frames=...`.
Saat beralih, log memuat `IDLE_ENTER`; saat bangun `IDLE_WAKE ... wake_only=1`.
Perintah diagnostik `c`, `j`, `b`, `h` dan ACK mesin tidak mereset waktu idle.
Perintah UI (`s`, arah, mode, ukur, ekspor, redraw, reinit) dihitung sebagai input;
perintah pertama ketika idle juga hanya membangunkan layar.

`python tools/test_logic.py` memeriksa batas 59.999/60.000 ms, overflow `millis`,
input bangun tanpa aksi, input ditahan, transaksi sibuk, penjagaan buffer, kedipan,
serta variasi frame. `python tools/preview_ui.py` menghasilkan PNG ekspresi dan
GIF `dist/ui-preview/MIKIKO-Robot-Face.gif` langsung dari kode renderer.
Preview komputer belum membuktikan kualitas gerakan pada TFT fisik.

Pin, kalibrasi baterai 982277 ppm, struktur antrean NVS dan protokol data v2
tetap kompatibel dengan firmware v0.7.0. Tidak ada data demo yang dikirim.
