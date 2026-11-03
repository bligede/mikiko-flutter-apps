# Jumlah demplot dan teks besar — v0.9.1

Alur perangkat: **JUMLAH DEMPLOT → PILIH DEMPLOT → SIAP MENGUKUR → HASIL**.
Tema Field Light, ILI9341 mendatar 320×240, pin, kalibrasi baterai dan komunikasi
sensor 4800 8N1 / slave 1 mengikuti perangkat v0.8.1.

## Mengatur jumlah dan memilih lokasi

1. Pada JUMLAH DEMPLOT, joystick **atas menambah**, **bawah mengurangi** jumlah.
2. Gerakkan joystick **kanan** untuk menyimpan jumlah dan membuka daftar demplot. Ini belum membaca sensor.
3. Atas/bawah memilih lokasi; gerakkan kanan untuk mengonfirmasi. Halaman SIAP menampilkan
   nama demplot yang dipilih dan fokus awal pada tombol **UKUR**.
4. Pilih mode bila perlu: fokuskan 7-IN-1 atau NPK dengan atas/bawah, lalu kanan.
   Memilih mode tidak memulai pembacaan.
5. Klik **SW** pada halaman SIAP untuk membaca sensor dengan mode yang sudah dipilih.
   SW berlaku dari semua fokus pada halaman SIAP dan tidak memilih menu.

Jumlah bawaan pertama adalah 3; katalog demo mendukung 1–26 lokasi, Zona A–Z.
Katalog kustom `MIKIKO_PLOT_CATALOG` tetap memakai ID aslinya dan batas jumlah
sesuai entri yang tersedia (maksimal 32). Katalog yang kosong memblokir pengukuran.

Jumlah tersimpan pada kunci NVS `mikiko-soil / plot-count`, terpisah dari antrean
pengukuran. Setelah restart, angka terakhir ditawarkan kembali, lalu operator
mengonfirmasi jumlah dan lokasi. Nilai tersimpan di luar batas katalog diabaikan.
Jika jumlah gagal disimpan/read-back, alat tetap memblokir pengukuran.

Untuk mengubah jumlah lagi, dari daftar PILIH DEMPLOT gerakkan joystick **kiri**.
Jumlah tidak melingkar melewati batas 1 atau batas katalog. Daftar lokasi sendiri
tetap dapat melingkar dari lokasi pertama ke terakhir dan sebaliknya.

## Tampilan yang lebih terbaca

- Teks kecil/footer: 11 px; isi: 13 px; label tebal: 15 px; judul: 20 px.
- Angka hasil: 28 px; angka jumlah demplot: 48 px.
- Daftar lokasi menampilkan tiga kartu per halaman dengan nama besar dan fokus hijau.
- Halaman hasil **1/2** memuat N, P, K; **2/2** memuat kelembapan, suhu, EC dan pH.
  Joystick atas/bawah mengganti halaman. Mode NPK hanya memiliki satu halaman.
- Gerakkan kanan pada hasil untuk membuka menu UKUR LAGI / PILIH DEMPLOT / STATUS KIRIM.
  Kiri kembali ke halaman sebelumnya. Pada SIAP, pilih MENU ALAT dengan kanan
  untuk membuka hasil terakhir, antrean atau info/baterai. Antrean memiliki pilihan
  KIRIM USB dan INFO ALAT yang dijalankan dengan kanan; SW tidak mengirim data.
- Profil sensor tetap `profile_unverified`; angka RAW tidak diubah ke satuan
  yang belum divalidasi. Tidak ada hasil contoh yang dikirim sebagai pengukuran.

Wajah robot tetap muncul setelah 60 detik tanpa input. Input pertama hanya
membangunkan dan mengembalikan halaman, jumlah draft, fokus dan lokasi sebelumnya.
Input bangun tidak sekaligus menyimpan jumlah, memilih menu atau memulai pengukuran.

## Identitas dan data lama

Setiap hasil membekukan `farm_id`, `plot_id`, `plot_name` pada saat UKUR dimulai.
Zona A/B/C mempertahankan ID sebelumnya. Mengurangi jumlah lokasi tidak mengubah
atau menghapus rekaman lama, termasuk rekaman dari lokasi yang kini disembunyikan.
Ukur ulang hasil lokasi di luar jumlah aktif diarahkan kembali ke pemilihan lokasi;
alat tidak menggantinya diam-diam dengan lokasi lain.

Format dan layout NVS rekaman tetap kompatibel dengan v0.6.0–v0.8.1. Antrean
maksimal 8 hasil masih menunggu ACK bridge yang cocok. Pengaturan jumlah di alat
tidak membuat dokumen demplot di Firebase. Transport pengiriman aplikasi/cloud
belum diimplementasikan di firmware ini.

Jika antrean mencapai 8 hasil, pengukuran baru diblokir agar data lama tidak
tertimpa. `python tools/backup_outbox.py --port COM3 --output cadangan-baru.json`
mencadangkan semua hasil ke JSON dan CSV, melakukan read-back, dan tetap
mempertahankan antrean. Cadangan ini disimpan di komputer, bukan Firebase.
Pengosongan antrean adalah tindakan terpisah; pencadangan tidak mengirim ACK.

## Verifikasi pengembangan

`python tools/test_logic.py` menguji batas jumlah, konfirmasi dua tahap, pemulihan
konfigurasi, perubahan jumlah sesudah hasil, retry lokasi yang disembunyikan,
pemisahan halaman, serta aturan identitas/antrean/idle sebelumnya.

`python tools/preview_ui.py` merender 38 halaman dari `display.cpp` asli, termasuk
jumlah maksimum, lokasi terakhir, angka RAW 65535 dan suhu negatif. Callback
memeriksa bahwa gambar tidak melewati batas layar 320×240. Preview memakai
data simulasi dan bukan tangkapan layar perangkat.

`python tools/verify_plot_setup_serial.py --port COM3 --output plot-setup.log`
menguji alur di board, perubahan jumlah sementara, pemulihan setelah restart,
pemulihan jumlah awal, halaman hasil lama, dan waktu idle nyata satu menit.
Biarkan joystick netral dan SW terlepas selama tes. Skrip secara bawaan tidak memulai pengukuran
dan tidak mengirim ACK penghapusan antrean. Opsi `--read-sensor` pada
`verify_controls_serial.py` menambahkan tepat satu pembacaan 7-in-1 melalui SW
untuk menguji pemisahan tombol ukur dari pilihan kanan. Jumlah sementara dikembalikan juga
jika tes gagal dan konsol masih dapat diakses.
