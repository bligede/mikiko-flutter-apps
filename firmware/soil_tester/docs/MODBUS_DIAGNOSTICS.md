# Diagnostik Modbus lewat USB (v0.8.1)

Gunakan ketika suplai sensor sudah diukur tetapi pembacaan mengalami timeout.
Wiring, antarmuka Field Light, dan animasi idle mengikuti v0.8.0.

Perintah USB, satu baris diakhiri newline:

```
PROBE 4800 1 0 1 N
```

Urutan parameter: baud rate, alamat slave, alamat register, jumlah register,
paritas `N` / `E` / `O`. Angka desimal; 8 data bit dan 1 stop bit.
Baud yang diterima: 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200.
Alamat slave 1–247 (tanpa broadcast); jumlah register 1–7.

- Fungsi dikunci ke `03` (Read Holding Registers). Tidak ada penulisan register.
- Setiap permintaan memiliki batas tunggu 2 detik dan buffer RX 96 byte.
- Balasan JSON `modbus_probe` memuat byte TX/RX heksadesimal, CRC/frame valid,
  exception, jumlah byte, pemotongan buffer, dan level digital RX sebelum/sesudah.
- Balasan dengan slave, jumlah byte, atau CRC salah tidak dianggap ditemukan.
  Echo TX tidak dianggap sebagai jawaban sensor.
- UART kembali ke pengaturan firmware setelah setiap permintaan. Tidak ada
  pengukuran, identitas baru, antrean NVS, ACK, atau pengiriman cloud.
- Jika wajah idle aktif, perintah pertama hanya membangunkan. Kirim `d` dahulu.
  Diagnostik diblokir selama menunggu ACK pengiriman.
- Joystick yang ditahan selama permintaan harus dilepas sebelum aksi berikutnya.

Contoh pencarian terbatas dari komputer (memerlukan Python + pyserial):

```
python tools/probe_modbus.py --port COM3 --output diagnostics-baud.log
python tools/probe_modbus.py --port COM3 --baud 4800 9600 --slave 1 --parity E O --output diagnostics-parity.log
```

Skrip membatasi maksimal 64 permintaan per eksekusi dan berhenti saat ada satu
balasan valid. Exception yang CRC-nya valid membuktikan adanya endpoint Modbus
yang menjawab, bukan validasi peta register atau satuan sensor. Tidak ditemukannya
balasan dalam pencarian terbatas tidak membuktikan sensor rusak.

## Pembagi RO MAX485 sementara

Pada rangkaian uji ini MAX485 memakai 5 V. RO tidak boleh langsung masuk GPIO4.
Pembagi sementara: RO → 1 kΩ → 330 Ω → titik X → GPIO4; X → 1 kΩ → 1 kΩ → GND.
Hasil multimeter sebelum GPIO4 terhubung: VCC 4,99 V, X 2,976 V.

Ini hanya untuk uji meja. HIGH minimum yang dijamin MAX485 dapat menjadi terlalu
rendah setelah pembagi; keberhasilan komunikasi tidak menjamin semua kondisi
tegangan/suhu. Untuk rangkaian akhir gunakan transceiver RS485 yang kompatibel
dengan logika 3,3 V atau penerjemah level yang sesuai. Pertahankan GND bersama;
DE dan /RE disatukan ke GPIO6 dan tidak dihubungkan langsung ke GND saat GPIO6
dipakai sebagai keluaran.

Referensi protokol: [Modbus specifications](https://www.modbus.org/modbus-specifications).
Referensi level: [MAX485 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX1487-MAX491.pdf).

Catatan awal uji perangkat 2026-11-01: suplai di sambungan sensor dilaporkan 4,98 V;
label tidak mencantumkan model, baud, alamat maupun peta register. Pengukuran statis ini belum
memverifikasi stabilitas suplai saat pengiriman atau ketepatan data tanah.

## Hasil pencarian dan perbaikan perangkat terpasang

- 9600 8N1, slave 1: tidak ada frame jawaban valid.
- **4800 8N1, slave 1**: balasan CRC valid pada register 0. Dilanjutkan lima
  pembacaan bergantian blok register 0–6 dan NPK 4–6; semuanya CRC valid.
- Diagnostik menemukan prefiks `00` sebelum frame sensor. Saat baud saja diganti,
  pembacaan normal mereproduksi `wrong_slave_id` (`0xE0`). Dengan /RE dinonaktifkan
  selama TX, RO MAX485 berimpedansi tinggi dan pembagi menarik RX ke GND; UART
  dapat merekam byte lokal saat pengiriman.
- `afterTransmission()` kini menunggu TX selesai lalu membersihkan RX **sebelum**
  DE+/RE menjadi LOW. Balasan sensor tidak dibersihkan setelah penerima diaktifkan.
  Mode transceiver arah otomatis (`DIR=-1`) tetap memakai flush TX saja.
- Sesudah perbaikan, pembacaan normal NPK dan 7-in-1 berhasil pada percobaan
  pertama. Dua rekaman tersimpan durabel di NVS, beridentitas demo `farm-a` /
  `Zona A`, berstatus `profile_unverified` dan `pending_bridge_ack`.
- Contoh RAW blok register 0–6 saat uji: `[0, 324, 0, 68, 0, 0, 0]`. Nilai ini
  adalah sampel uji meja; tidak membuktikan satuan, kalibrasi atau kondisi tanah.

Pengaturan **4800** ditetapkan di `platformio.ini` hanya untuk `esp32c3_battery`.
Alamat sensor tidak ditulis ulang. Profil lain tetap mengikuti konfigurasi contoh.

## Uji probe ditancapkan ke tanah (2026-11-01)

Pengguna melaporkan N=4, P=7, K=17, lembap=237, suhu=306, EC=106 dan tulisan
pH yang awalnya terbaca `7b`. Ekspor USB dari rekaman tersimpan memastikan nilai
pH sebenarnya **78**, dan keenam nilai lain cocok dengan laporan pengguna.
Rekaman `soil-tester-01-6c52c4d4db1c-e33c62b7c903ccf6-3` beridentitas `farm-a` /
`Zona A`, berhasil pada percobaan pertama dan tersimpan durabel di NVS.

Pembacaan diagnostik terpisah sesudahnya menghasilkan register 0–6
`[238, 298, 106, 61, 4, 7, 17]`, dengan CRC valid. Ini bacaan berbeda dari rekaman
sebelumnya; jangan mengganti pH 78 pada rekaman lama dengan pH 61 dari bacaan baru.
Penyebab perubahan dan kestabilan pengukuran belum diuji.

Antrean tetap tiga rekaman sesudah inspeksi USB. Tidak ada ACK penghapusan atau
pengiriman Firebase. Pengukuran di tanah membuktikan register dapat dibaca dalam
kondisi tersebut; nama parameter, satuan, skala, kalibrasi dan ketepatan agronomis
tetap belum tervalidasi. Firmware tetap `profile_unverified` / RAW.
