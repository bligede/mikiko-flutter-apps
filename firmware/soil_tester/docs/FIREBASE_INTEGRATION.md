# Integrasi kebun dan soil tester — firmware 0.10.0 / aplikasi 0.5.0

Alur baru: **Wi-Fi → pemasangan ke aplikasi → daftar kebun Firebase → pilih
kebun → jumlah demplot → pilih demplot → SW ukur → antrean → Firebase → aplikasi**.
Pin, kalibrasi baterai, Modbus 4800/8N1/alamat 1 dan animasi idle tetap mengikuti
perangkat yang terakhir diuji. Pengukuran memerlukan kebun yang sudah diambil
dari server dan dipilih pada sesi boot tersebut.

## Persiapan pada smartphone

1. Pasang APK 0.5.0 sebagai **pembaruan**, tanpa menghapus aplikasi/data lama.
   Firebase saat ini memakai identitas anonim yang tersimpan pada instalasi HP.
   Menghapus data aplikasi atau memasang di HP lain membuat identitas berbeda.
2. Buka kebun pada aplikasi; buat/ubah nama dan lokasi kebun yang sebenarnya.
3. Buka **Pengaturan → Perangkat Soil Tester**, atau ikon perangkat di Soil
   Tester. Kebun disinkronkan sebelum pemasangan alat diselesaikan.

## Koneksi alat, ketika siap melakukan uji

Unggah memakai profil `esp32c3_battery`; firmware tidak berisi SSID/password.
Wi-Fi belum akan dimulai pada perangkat yang belum diprovisi. Dari folder
firmware, jalankan dengan Python yang memiliki pyserial:

```powershell
& 'C:\Users\user\.platformio\penv\Scripts\platformio.exe' run -e esp32c3_battery -t upload --upload-port COM3
& 'C:\Users\user\.platformio\penv\Scripts\python.exe' tools/configure_wifi.py --port COM3 --ssid 'KUBU MAMBAL'
```

Password diminta dengan input tersembunyi. Script hanya mencetak balasan protokol
tetap. Kredensial disimpan sebagai satu blob dengan CRC dan pemeriksaan baca
ulang di namespace NVS `mikiko-net`; tidak masuk source, log, atau binary rilis.
NVS ini memakai penyimpanan standar ESP32, belum memakai enkripsi flash.
Alat akan menghubungkan ulang secara otomatis pada boot berikutnya setelah
berhasil diprovisi. ESP32-C3 membutuhkan Wi-Fi **2,4 GHz** dan akses internet.

TFT menampilkan kode 12 karakter, misalnya `ABCD EF12 3456` (contoh saja).
Masukkan kode pada aplikasi. Kode berlaku 30 menit, diperbarui saat menunggu,
dan dikonsumsi secara atomik ketika dipasang. Kode sebelumnya dicabut saat
diperbarui. Firebase Authentication membuat identitas tersendiri untuk alat;
token aplikasi tidak disalin ke ESP32. Jam jaringan disinkronkan sebelum HTTPS,
sertifikat Google diperiksa, dan token login diperbarui sebelum kedaluwarsa.

Setelah terpasang, TFT mengambil katalog dari
`users/{ownerUid}/farms/{farmId}`. Ini adalah kebun milik identitas HP yang
memasangkan alat. Batas saat ini 24 kebun, ID maksimal 31 byte, nama 63 byte;
data yang melebihi batas ditolak dengan status yang jelas. Nama Unicode belum
didukung font TFT; identitas UTF-8 tidak diubah. Daftar diperbarui berkala.

## Pengukuran dan identitas

- Atas/bawah: pindah pilihan atau ubah jumlah (1–26).
- Kanan: pilih kebun, simpan jumlah, pilih demplot/mode/menu.
- Kiri: kembali; pada JUMLAH DEMPLOT kembali ke daftar kebun.
- SW: mulai ukur **hanya** pada SIAP setelah seluruh pilihan dikonfirmasi.
- Input pertama setelah wajah robot muncul hanya membangunkan layar.

ID demplot adalah `demplot-01` sampai `demplot-26`, dengan label Demplot 1–26.
Identitas selalu pasangan **farm_id + plot_id**. Mengurangi jumlah, mengganti
kebun, atau memperbarui daftar tidak mengubah identitas hasil yang sudah ada.
Jumlah terakhir ditawarkan kembali, dan selalu perlu dikonfirmasi pengguna.
Hasil langsung disimpan ke outbox NVS sebelum pengiriman. Setelah kebun dipilih,
putusnya Wi-Fi tidak menghalangi pengukuran selama antrean belum penuh.

HTTPS dijalankan di task terpisah sehingga joystick dan animasi tetap diproses.
Antrean dibatasi 8 hasil; tidak menimpa hasil lama ketika penuh. Firmware hanya
menghapus rekaman setelah commit Firebase berhasil, atau setelah membaca hash
payload yang sama pada dokumen yang sudah ada akibat pengulangan kirim.
Identitas akun dicatat sebelum commit outbox dan tidak boleh diganti.

Status **FIREBASE OK** berbeda dari **ACK USB**. Perintah USB `q` dan
`ACK <measurement_id>` tetap tersedia untuk pemulihan/manual bridge; ACK USB
bukan bukti masuk Firebase. Status antrean TFT sekarang menunjukkan Firebase.

## Struktur dan akses data

```
soilPairing/{oneUseCode}                 # kode sementara milik identitas alat
soilDevices/{deviceUid}                 # pemasangan ownerUid ↔ deviceUid
users/{ownerUid}/farms/{farmId}          # katalog kebun yang sudah ada
users/{ownerUid}/deviceMeasurements/{measurementId}
```

Dokumen hardware memuat `source`, `deviceUid`, `ownerUid`, `farmId`,
`measurementId`, `payloadHash`, `receivedAt` (waktu server), dan `payload`.
Payload protokol 3 memuat identitas kebun/demplot, firmware, mode, RAW, status
validasi, uptime, sequence dan tegangan baterai jika valid. Timestamp pengukuran
tetap null/`clock_valid:false`; waktu di aplikasi adalah **waktu diterima server**,
bukan klaim waktu pengukuran di lapangan saat offline.

Aturan Firestore: alat terpasang dapat membaca katalog akun pemilik dan membuat
telemetri sendiri; tidak dapat mengubah kebun, menyamar sebagai alat lain,
menulis ke akun lain, atau menimpa/menghapus hasil. Pemilik dapat melihat hasil
dan mencabut pemasangan. Data simulasi aplikasi tetap berada di koleksi berbeda.
Tidak ada admin key/service account di firmware. Tidak memerlukan Cloud Functions.

Model sensor dan satuan register masih belum tervalidasi. Saat ini quality
`profile_unverified`, RAW dipertahankan tanpa mengirim satuan tebakan. Aplikasi
menampilkan RAW dan menonaktifkan rekomendasi nutrisi untuk hasil tersebut.

## Antrean dari firmware lama

Layout `outbox-v1` tidak diubah. Hasil versi lama tetap ada setelah unggah.
Hasil lama belum mempunyai cap ownerUid, sehingga **tidak dikirim otomatis atau
dipindahkan ke akun yang baru dipasangkan**. TFT menampilkan jumlah data lama;
gunakan `tools/backup_outbox.py` untuk mencadangkannya. Jangan mengirim ACK
kecuali hasil sudah disimpan dan penghapusan rekaman itu disetujui.

## Status pengujian

Build dan pengujian lokal tidak membuktikan pengiriman dari perangkat fisik.
Pemasangan, daftar kebun, pengukuran, putus/sambung jaringan dan kemunculan hasil
pada HP perlu diuji bersama pada Wi-Fi tujuan. Unggah firmware dan uji Wi-Fi
ditunda sesuai pilihan pengguna. Firmware aktif terakhir tetap 0.9.1 sampai
unggah dilakukan; jangan memakai laporan unggah versi lama sebagai bukti 0.10.0.

Referensi implementasi: [Firestore REST](https://firebase.google.com/docs/firestore/use-rest-api),
[Firebase Auth REST](https://firebase.google.com/docs/reference/rest/auth),
[Firestore Write](https://firebase.google.com/docs/firestore/reference/rest/v1/Write),
[aturan akses](https://firebase.google.com/docs/firestore/security/rules-conditions).
