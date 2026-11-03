# TFT putih setelah joystick digunakan — 31 Oktober 2026

Status: **penyebab belum terkonfirmasi; sedang diuji dengan pencatatan UI**.
Kasus sebelumnya (layar hitam) sudah dilaporkan pengguna sebagai masalah kabel.

## Gejala dan batas bukti awal

Pengguna melihat layar putih setelah memainkan joystick, tetapi tidak ingat
gerakan pemicunya. Pengguna sudah reset/cabut daya setelah kejadian; alasan
reset yang memicu gejala awal tidak dapat disimpulkan dari sesi berikutnya.
Saat diperiksa, firmware soil tester v0.4.0 masih merespons Serial.

## Firmware pencatat

Firmware soil tester v0.4.0 sekarang memiliki penanda `UI_TRACE=v1`:

- Log alasan reset, uptime, halaman, input joystick, serta awal/akhir render.
- Log sumber permintaan pengukuran: Serial atau SW.
- `<` / `>` berpindah halaman; `+` / `-` memilih mode pada halaman UKUR.
- `j` membaca sumbu dalam mV serta status SW; `c` menampilkan konfigurasi.
- `d` menggambar ulang halaman; `r` menginisialisasi ulang TFT lalu menggambar
  halaman saat ini. Pemulihan tidak dijalankan otomatis agar gejala tidak tertutupi.

Pemetaan GPIO, frekuensi SPI **20 MHz**, dan algoritma pengukuran tidak diubah.
Ini penambahan observasi, **bukan perbaikan layar yang telah terbukti**.

## Bukti pengujian

1. Pergantian halaman/mode lewat USB: 22 render dimulai dan 22 selesai
   (20 perintah USB, ditambah dua gerakan joystick yang diakui pengguna).
   Heap tetap 307684 byte; uptime meningkat dari 77326 ke 90669 ms.
   Pengguna mengonfirmasi seluruh halaman terlihat normal.
2. Pengguna mengonfirmasi gerakan kiri/kanan/atas/bawah tetap menampilkan UI
   normal saat PCB joystick dipegang agar kabel tidak tertarik.
   Perekaman terpisah selama 90 detik tidak memuat gerakan `UI_NAV`, sehingga
   laporan visual ini tidak dianggap sebagai kejadian yang tertangkap dalam log tersebut.
3. Perekaman netral: 84 sampel, X 1770–1818 mV, Y 1717–1765 mV; tidak ada
   disconnect Serial atau restart yang teramati selama jendela perekaman.
4. Perintah Serial `m` pada mode NPK menghasilkan dua timeout `0xE2` dari
   sensor. Render halaman kegagalan selesai dalam 132 ms, heap tetap 307684 byte,
   uptime tetap meningkat. Pengguna mengonfirmasi halaman BACA GAGAL terlihat normal.
   Pengguna melaporkan klik SW tidak memulai pengukuran. Perekaman terpisah
   berisi 289 sampel `sw=0` dan tidak memuat `UI_MEASURE source=sw`; klik singkat
   atau aksi di luar jendela perekaman belum dapat disingkirkan pada tes awal itu.
   Pada tes tekan-tahan 3 detik berikutnya, pengguna melaporkan tidak ada
   perubahan layar. Perekaman 217,4 detik berisi 204 sampel `sw=0`, tanpa
   `sw=1` atau `UI_MEASURE`. GPIO7 belum teramati menjadi LOW; penyebab pada
   kabel, kontak SW, atau jalur GPIO belum dapat dibedakan.
5. Delapan pemeriksaan host (logika tombol/joystick/navigasi dan guard konfigurasi)
   tetap lulus setelah penambahan pencatatan.

Timeout sensor belum mengidentifikasi masalah wiring, suplai, baud, ID atau
register sensor. Profil tetap RAW; tidak ada hasil ukur pengganti yang dibuat.

## Merekam ulang

Gunakan Python PlatformIO yang sudah memiliki pyserial:

```powershell
C:/Users/user/.platformio/penv/Scripts/python.exe tools/capture_ui_trace.py --port COM3 --duration 300 --output D:/Wahyu/.tools/mikiko-ui-trace.log
```

Alat hanya mengirim `c` dan `j`, tanpa mengambil pengukuran atau mengganti
halaman. Buat berkas dengan nama yang sama berakhiran `.stop` untuk menutup
perekaman lebih awal. Jangan reset perangkat sebelum log gejala diperiksa.

Log pengujian berada di `D:/Wahyu/.tools/` dengan awalan `mikiko-tft-white-`.

Pada `UI_INPUT`, `sw` adalah status logis tombol: `sw=1` berarti GPIO7 LOW
(ditekan), sedangkan `sw=0` berarti tidak ditekan. Ini bukan pembacaan level
GPIO mentah. GPIO7 memakai INPUT_PULLUP dan debounce 40 ms.
Log tes tahan tombol: `D:/Wahyu/.tools/mikiko-hw504-sw-hold-test.log`.

## Langkah berikutnya: bypass SW

Perekaman `D:/Wahyu/.tools/mikiko-hw504-gpio7-bypass-test.log` disiapkan
selama maksimal 900 detik. Pengguna diminta mematikan daya, melepas kabel SW
dari GPIO7, lalu menyalakan perangkat dengan GPIO7 bebas terlebih dahulu.
Setelah UI siap, hubungkan GPIO7 berlabel `7` ke GND sekitar 1 detik lalu
lepas. Jangan menghubungkan pin suplai. Belum ada hasil tes ini.

Jika `UI_MEASURE source=sw` muncul pada bypass, pembacaan GPIO dan jalur
firmware bekerja sehingga pemeriksaan beralih ke kabel/kontak HW-504.
Jika tidak, periksa identitas pin fisik dan level GPIO sebelum mengubah
konfigurasi. Tidak ada perubahan polaritas atau pemetaan pin pada tahap ini.
