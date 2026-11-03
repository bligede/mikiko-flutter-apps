# Tambahan voltage sensor A08007

Status 1 November 2026: **label VCC/GND dan S/+/−, resistor 3012 dan 7501
dikonfirmasi pengguna**. Firmware v0.5.0 dengan profil `esp32c3_battery` sudah
diunggah ke ESP32-C3 COM3; empat segmen flash dan konfigurasi runtime lulus
verifikasi. Pengguna mengonfirmasi halaman UKUR dan BAT tampil normal.
Modul pengganti dan pembacaan ADC sudah diuji dengan sumber ESP32 3V3:
multimeter 3,27 V, lalu hasil firmware sesudah koreksi sekitar 3,27 V.
Ini kalibrasi satu titik terhadap multimeter pengguna; pengukuran sel baterai
sehat belum diuji. Sel lama dilaporkan 0,11 V dan tidak digunakan/diisi.

[PDF khusus A08007](MIKIKO-A08007-Status-Baterai-v0.5.0.pdf) ·
[PDF lengkap tujuh halaman](MIKIKO-Konfigurasi-Lengkap-ESP32C3-18650-J5019.pdf).

## Fungsi yang direncanakan

Modul ditujukan untuk membaca tegangan baterai satu sel, pada sisi terlindungi
yang masuk BAT+/BAT- J5019. Membaca VOUT J5019 hanya menunjukkan keluaran
boost yang diregulasi sekitar 5 V, bukan tegangan sel.

Jika terdapat proteksi 1S terpisah, pengukuran dan GND sistem memakai sisi
P+/P-, bukan membuat sambungan yang melewati B- proteksi. Kimia dan batas
pengisian sel 18650 masih harus mengikuti label/datasheet baterai aktual.

## Nilai resistor dan rasio

- `3012` = 301 × 10² = **30.100 Ω**, bukan 30.000 Ω.
- `7501` = 750 × 10¹ = **7.500 Ω**.
- Dengan 30,1 kΩ di sisi atas dan 7,5 kΩ ke GND, faktor = **5,013333**.

Dokumentasi produsen modul belum ditemukan; perhitungan mengikuti kode yang
diberikan pengguna dan topologi pembagi pasif. Pastikan S terhadap GND memakai
multimeter sebelum memasang S ke ESP32:

```text
V_sinyal = V_baterai × 7500 / (30100 + 7500)
V_baterai = V_sinyal × 5,013333
Contoh: sel 4,2 V menghasilkan sinyal ideal sekitar 0,838 V.
```

Contoh tersebut bukan hasil ukur modul pengguna. Label ukur
25 V pada modul pembagi generik tidak berarti keluarannya aman untuk ADC
ESP32-C3 pada seluruh rentang tersebut. Pada rancangan pembagi pasif ini pin +
header dibiarkan kosong, tanpa catu 5 V. Periksa kontinuitas/fungsi header modul
aktual jika hasil ukur tidak sesuai.

## Profil pin baterai

| GPIO ADC1 ESP32-C3 | Pemakaian layout aktif |
| --- | --- |
| GPIO0 | HW-504 VRx |
| GPIO1 | HW-504 VRy |
| GPIO2 | Belum dipakai; pin strapping, perlu pertimbangan kondisi reset |
| GPIO3 | A08007 S, hanya pada `esp32c3_battery` |
| GPIO4 | RS485 RX |

Matikan daya sebelum memindahkan dua kabel TFT dari susunan lama:

| Sambungan | Lama (`esp32c3`) | Baru (`esp32c3_battery`) |
| --- | --- | --- |
| TFT CS | GPIO10 | **GPIO8 + pull-up 4,6 kΩ ke 3,3 V** |
| TFT DC | GPIO3 | **GPIO10** |
| A08007 S | Tidak terhubung | **GPIO3** |

GPIO8 adalah strapping; CS layar merupakan input sehingga pull-up dapat
menjaganya HIGH saat reset/download. GPIO2/9 tetap tidak digunakan untuk
pengukuran. GPIO3 tidak boleh sekaligus terhubung ke DC TFT dan S A08007.
Semua sinyal lain mengikuti konfigurasi sebelumnya.

Pengguna memiliki resistor 4,6 kΩ; nilai ini dipakai untuk pull-up CS.
10 kΩ yang disebut pada panduan sebelumnya juga sesuai. GPIO8 tetap terhubung
langsung ke CS TFT; resistor menghubungkan titik GPIO8/CS tersebut ke 3,3 V,
bukan disisipkan seri antara GPIO8 dan CS. Saat LOW, arus pull-up sekitar
3,3/4.600 = 0,72 mA. Pilihan ini berdasar kondisi GPIO/strapping pada datasheet
ESP32-C3, bukan hasil uji fisik rangkaian pengguna.

**Biarkan S A08007 terlepas sampai firmware profil baterai selesai diunggah**;
firmware lama masih memakai GPIO3 sebagai keluaran DC TFT. Matikan daya
kembali sebelum menyambungkan S dan rangkaian baterai.

| A08007 | Sambungan |
| --- | --- |
| VCC terminal ukur | BAT+ terlindungi melalui kutub kedua sakelar DPST |
| GND terminal ukur | GND sistem/VOUT- pada sisi terlindungi |
| S header | GPIO3; dianjurkan kapasitor 100 nF dari GPIO3 ke GND |
| − header | GND sistem |
| + header | Kosong pada rancangan pembagi pasif ini |

Rangkaian harus memutus jalur pengukuran atau mengisolasi sinyal
ketika ESP32 tidak mendapat daya, agar baterai tidak terus memberikan tegangan
ke pin MCU yang mati. Salah satu pilihan untuk pembagi pasif adalah sakelar
utama **DPST dengan dua pasangan kontak terpisah**: kutub pertama memutus
VOUT+ 5 V menuju beban, kutub kedua memutus positif baterai terlindungi ke VCC
pengukuran. Jangan menyatukan BAT+ dan VOUT+. Sakelar 3 pin SPDT biasa tidak
menyediakan dua kutub terpisah tersebut.

## Fitur firmware dan pengujian

- Header TFT menampilkan voltase dan NORMAL/RENDAH/KRITIS; halaman INFO juga
  menampilkan nilai mV. Nilai diperbarui setiap dua detik saat idle (dapat
  tertunda selama transaksi RS485), setelah rata-rata
  16 konversi `analogReadMilliVolts` dengan atenuasi ADC 2,5 dB.
- RENDAH ≤3.500 mV, KRITIS ≤3.300 mV. Ini batas peringatan awal untuk Li-ion
  1S biasa; sesuaikan dengan sel aktual. Firmware tidak memutus daya.
- Di bawah 2.000 mV, di atas 4.250 mV, atau ADC mendekati batas ukur: periksa
  sensor/tegangan. JSON `voltage_mv` bernilai `null` jika tidak valid.
- Serial `b` membaca segera; JSON terpisah bertipe `battery_status`, sedangkan
  hasil soil measurement juga menyertakan voltase/status dan waktu sampelnya.
- Persentase, status charging, dan kapasitas tersisa tidak disimpulkan dari
  voltase. Peringatan ini juga bukan pengganti proteksi sel.

Build/unggah setelah rangkaian baru selesai dan sesuai PDF:

```powershell
C:/Users/user/.platformio/penv/Scripts/platformio.exe run -e esp32c3_battery
# Lepaskan daya eksternal pin 5V board sebelum memasang USB untuk upload.
C:/Users/user/.platformio/penv/Scripts/platformio.exe run -e esp32c3_battery -t upload --upload-port COM3
```

Bandingkan voltase dengan multimeter. Untuk koreksi, atur
`MIKIKO_BATTERY_CALIBRATION_PPM = 1000000 × V_multimeter / V_firmware` pada
`config_local.h` atau build flags, lalu build ulang. Nilai default 1.000.000
menggunakan rasio resistor nominal. Profil board pengguna saat ini memakai
**982.277 ppm**, dari median 3.329 mV sebelum koreksi terhadap acuan 3.270 mV.
Ini koreksi satu titik untuk board dan A08007 pengganti yang diuji; lakukan
kalibrasi ulang bila modul/board diganti. Untuk mengoreksi kalibrasi yang sudah
aktif, gunakan `PPM_baru = PPM_lama × V_multimeter / V_firmware`.
Pengujian host rasio, batas status, nilai
invalid dan benturan GPIO telah lulus; hasil ukur baterai fisik belum ada.

## Uji USB setelah unggah

Log unggah: `D:/Wahyu/.tools/mikiko-battery-upload-v050.log`.
Log awal: `D:/Wahyu/.tools/mikiko-battery-post-upload.log`.
Input S yang terlepas terbaca di luar rentang dan ditandai `check_voltage`
dengan `voltage_mv: null`; nilai itu tidak dianggap tegangan baterai.

Perekaman `D:/Wahyu/.tools/mikiko-battery-a08007-live-test.log` disiapkan
untuk tes berikutnya. Selama ESP32 mendapat USB, VOUT+ J5019 harus tetap
terlepas dari pin 5V board. Pasang ground bersama dan terminal ukur dahulu;
S dipasang terakhir setelah ESP32 menyala. Jika jalur ukur belum memakai
sakelar/isolation, lepas S sebelum mematikan ESP32.

## Acuan

- Pin aktif: `platformio.ini`, environment `esp32c3`.
- [Espressif: GPIO ESP32-C3 dan ADC](https://docs.espressif.com/projects/esp-idf/en/v4.4.2/esp32c3/api-reference/peripherals/gpio.html).
- [Espressif: strapping dan kondisi suplai](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/schematic-checklist.html).
- [KOA: kode resistor empat digit](https://www.koaglobal.com/product/library/resistor/marking?sc_lang=en).
- [Espressif: pembacaan ADC Arduino](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html).

Sumber Espressif menjelaskan chip ESP32-C3, bukan spesifikasi A08007.

## Temuan 1 November: multimeter BAT 1,69 V

Pengguna melaporkan 1,69 V pada BAT+/BAT- J5019, USB-C J5019 tidak
tersambung pengisi, dan TFT menampilkan BAT --.-- V / CEK TEGANGAN.
Log yang direkam tetap menunjukkan ADC 1123 mV (batas atas), status
check_voltage dan voltage_mv null. Ini bukan nilai baterai terkalibrasi.
Sambungan S belum dikonfirmasi secara terpisah; log juga memuat putus/sambung
USB sehingga tidak dipakai untuk menetapkan penyebab reset.

Jika masukan pembagi benar 1.690 mV, sinyal ideal sekitar 337 mV.
Karena titik sel terisolasi dan label kimia belum diketahui, tidak ada
perubahan firmware atau faktor kalibrasi. Pengguna diminta melepas S,
melepas sel dari rangkaian/holder, menahan pengisian, lalu mengukur sel
langsung pada mode DC dan menyampaikan label baterai. Penyebab belum
dipastikan antara kondisi sel, kontak/holder, dan jalur pengukuran.

### Pengukuran sel terlepas: 0,11 V

Pengguna kemudian melaporkan 0,11 V saat sel sudah dilepas dari holder/rangkaian.
Label baterai belum diberikan. Pemakaian dan pengisian sel ini dihentikan
selama pemeriksaan. Angka ini belum membuktikan apakah sel mengalami
overdischarge, proteksi memutus keluaran, atau ada masalah meter/kontak.
Jangan mencoba memulihkan sel melalui boost atau bypass proteksi.

Tes berikutnya menggunakan referensi ESP32 3V3 terhadap GND (ESP32 dari USB,
sel dan J5019 tetap dilepas) untuk memeriksa pembacaan multimeter. Pengujian
A08007 dengan sumber referensi baru dilakukan setelah nilai referensi jelas.
Kalibrasi firmware tidak berubah; belum ada hasil baterai fisik yang valid.

### Referensi multimeter ESP32: 3,27 V

Pengguna mengukur 3V3 terhadap GND ESP32 (daya USB, baterai terlepas)
sebesar 3,27 V. Ini masuk akal sebagai pemeriksaan kewajaran multimeter,
bukan sertifikasi kalibrasi. Baterai yang sebelumnya dilaporkan 0,11 V
tetap tidak dipakai/diisi; penyebab kondisi sel atau proteksinya belum dipastikan.

Tes selanjutnya: A08007 dipisahkan dari J5019, VCC terminal ukur ke 3V3 ESP32,
GND terminal/header minus ke GND, header plus kosong, S tetap lepas dari GPIO3.
Pasang kabel dengan USB mati lalu nyalakan kembali. Pengguna diminta mengukur
VCC-GND dan S-GND pada modul. Dengan pembagi 30.100/7.500 ohm, masukan
3,27 V diperkirakan menghasilkan S sekitar 0,652 V. Hasil transfer modul
belum diberikan; firmware dan faktor kalibrasi tidak berubah.

### Uji transfer A08007: masukan 3,27 V, keluaran S 3,27 V

Pengguna melaporkan VCC-GND 3,27 V dan S-GND 3,27 V pada uji sumber ESP32
3V3, dengan instruksi S terlepas dari GPIO3. Perkiraan pembagi adalah
0,652 V sehingga transfer modul belum sesuai. Kondisi ini sudah dilaporkan
pada pengukuran multimeter sebelum jalur ADC; tidak digunakan untuk mengubah
faktor kalibrasi firmware. Pin, ground, hubungan jalur atau kerusakan resistor
masih perlu dibedakan. S diminta tetap terlepas dari GPIO3.

Tes berikutnya memakai modul tanpa seluruh kabel/daya: ukur resistansi
S terhadap header minus (perkiraan 7,5 kΩ) dan VCC terminal ukur terhadap S
(perkiraan 30,1 kΩ), pada mode Ω. Hasil belum diberikan. Foto depan/belakang
modul dan label pin dapat membantu memastikan titik ukur. Baterai 0,11 V
tetap tidak digunakan atau diisi.

### Hubungan header S dengan + dilaporkan pengguna

Pengguna melaporkan S dan + terhubung, tanpa angka Ω atau kepastian apakah
ini hubungan langsung mendekati nol atau melalui resistor. Fungsi + tidak
dianggap NC terkonfirmasi. Pin + tetap dibiarkan kosong, tanpa catu.
Hubungan tersebut sendiri belum menetapkan alasan S sama dengan tegangan
masukan pada tes sebelumnya.

Diminta nilai resistansi modul tanpa seluruh kabel/daya: S-ke-plus,
S-ke-minus, serta VCC terminal ukur-ke-S. Foto depan/belakang modul dapat
memastikan label dan jalur PCB. Belum ada perubahan sambungan ADC, firmware
atau faktor kalibrasi.

### Modul pengganti: masukan 3,27 V, S 0,64 V

Pengguna mengganti A08007 dan mengonfirmasi pengukuran pada mode V DC:
VCC-GND 3,27 V, S-GND 0,64 V, sumber dari 3V3 ESP32, baterai/J5019
tetap dilepas. Keluaran ini masuk akal untuk pembagi sekitar 5:1;
rasio tepat/resistor modul baru dan pembacaan ADC belum diverifikasi.
Jangan menganggap modul lama sudah dipastikan rusak: belum ada hasil
resistansi atau foto yang membedakan komponen dari sambungan/titik ukur.

Perekaman `D:/Wahyu/.tools/mikiko-battery-a08007-replacement-reference.log`
dimulai maksimal 900 detik. Pengguna diminta mematikan USB, menghubungkan
S ke GPIO3, lalu menyalakan USB dan melaporkan BAT/status pada TFT.
Header plus tetap kosong; baterai lama tidak dipasang atau diisi.
Uji ini menggunakan sumber referensi, bukan pengukuran sel baterai.
Firmware v0.5.0 dan faktor kalibrasi masih sama.

### ADC dan koreksi satu titik pada modul pengganti

Pengguna mengonfirmasi TFT 3,32 V / RENDAH dan resistor modul pengganti
tetap 3012/7501. Sebelum koreksi, 20 sampel valid terakhir menunjukkan
ADC 663–665 mV, estimasi 3.324–3.334 mV dengan median 3.329 mV.
Acuan multimeter pada masukan modul adalah 3.270 mV.

`esp32c3_battery` kini memakai `MIKIKO_BATTERY_CALIBRATION_PPM=982277`.
Uji host tambahan memeriksa pasangan ADC 664 mV menghasilkan 3.270 mV dan
status KRITIS sesudah koreksi. Seluruh 14 pemeriksaan host lulus.
Firmware berhasil diunggah dan empat segmen flash terverifikasi.
Konfigurasi runtime juga melaporkan 982277 ppm.

Log pascakoreksi: `D:/Wahyu/.tools/mikiko-battery-calibrated-reference.log`.
Pembacaan valid sekitar 3.270–3.275 mV, status `critical`, sesuai batas
≤3.300 mV. Uji ini hanya memvalidasi sumber referensi 3V3, bukan kapasitas,
persentase, charging, atau tegangan sel baterai yang sehat. Verifikasi ulang
ketika baterai sehat tersedia; jangan gunakan/isi sel lama yang dilaporkan 0,11 V.
