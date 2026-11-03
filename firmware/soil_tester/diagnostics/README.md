# Pemeriksaan TFT yang menyala tetapi tidak menampilkan gambar

Program ini hanya menguji jalur tampilan. Susunan GPIO, software reset dan
frekuensi SPI tetap mengikuti firmware soil tester; tidak ada transaksi sensor.

```powershell
pio run -c platformio-tft-diagnostic.ini -e esp32c3_tft_diagnostic
pio run -c platformio-tft-diagnostic.ini -e esp32c3_tft_diagnostic -t upload --upload-port COM3
```

Layar seharusnya berganti merah, hijau, biru, putih, dan hitam setiap 2,5 detik,
dengan tulisan MIKIKO TFT TEST. Serial 115200 mengeluarkan `SPI_FRAME_SENT`.
Log itu menyatakan frame telah dikirim oleh ESP32, bukan bukti panel menerimanya.
MISO tidak terhubung sehingga firmware tidak dapat mengidentifikasi driver
atau mengonfirmasi respons panel secara otomatis.

Perintah Serial: `c` menampilkan konfigurasi; `p` menghentikan/melanjutkan pola;
`n` atau klik SW berpindah warna; `r` mengulang inisialisasi dengan konfigurasi
yang sama.

Perintah `s` mengulang inisialisasi pada SPI 1 MHz, dengan pin dan suplai tetap
sama, untuk menguji satu variabel komunikasi. `f` mengembalikan frekuensi
normal (20 MHz pada konfigurasi ini). Perubahan hanya berlaku sampai reboot.

Kembalikan firmware soil tester normal dengan:

```powershell
pio run -e esp32c3 -t upload --upload-port COM3
```

Jika layar tetap hitam setelah restart dengan daya terpasang, masih diperlukan
pemeriksaan tegangan panel, label driver/modul, dan jalur CS/DC/SCK/MOSI/RESET.
Tegangan VCC mengikuti spesifikasi PCB modul. Jangan menganggap seluruh modul
ILI9341 boleh diberi VCC 5 V; LED/backlight menyala tidak membuktikan suplai
internal panel atau komunikasi SPI sudah benar.
