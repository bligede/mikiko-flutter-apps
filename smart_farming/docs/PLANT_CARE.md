# MIKIKO v0.4.0 — nutrisi tanah dan pemeriksaan daun

Versi ini menambahkan dua fitur pada aplikasi Android. Buka **Nutrisi Tanaman**
atau **Foto Daun** dari dasbor, atau melalui menu **Rekomendasi Nutrisi** dan
**Kesehatan Tanaman**. Di hasil Soil Tester juga ada **Lihat rekomendasi nutrisi**.

## Rekomendasi nutrisi

1. Pilih hasil soil tester pada lahan aktif.
2. Lihat indikasi N/P/K terhadap target pembanding, beserta pH, EC, dan kelembapan.
3. Sesuaikan target melalui **Atur target pembanding** berdasarkan metode uji,
   tanaman, dan kondisi lahan. Target tersimpan per lahan, termasuk ke Firebase.
4. Ikuti urutan pemeriksaan. EC yang melewati ambang pembanding menahan saran
   penambahan pupuk; pH di luar rentang memicu pemeriksaan ketersediaan hara.
5. Untuk unsur di bawah target, aplikasi menyebut pilihan sumber N, fosfat,
   atau kalium. Unsur di atas target tidak disarankan untuk ditambah lagi
   tanpa konfirmasi kebutuhan.

**Target awal 80/30/120 mg/kg, pH 6–7 dan EC 2000 µS/cm adalah contoh UI**,
bukan ambang agronomi universal untuk suatu tanaman. Kategori di layar berarti
perbandingan terhadap target tersebut. Metode ekstraksi dan kalibrasi sensor
mempengaruhi arti hasil uji. Pengukuran aplikasi yang dibuat lewat tombol demo
tetap ditandai `simulated`; penambahan fitur ini tidak menghubungkan ESP32 secara
otomatis. `profile_unverified` juga bukan pembacaan terverifikasi.

Kalkulator pupuk terpisah memakai **kebutuhan hara kg/ha yang dimasukkan pengguna**,
luas aktual m², dan kadar hara pada label produk. Rumus jumlah produk:

`kebutuhan hara (kg/ha) × luas (m²) / 10000 / (kadar label / 100)`

Contoh hitung: kebutuhan N 100 kg/ha untuk 100 m² dengan kadar N 46% menghasilkan
sekitar 2,17 kg produk. Ini contoh matematika, bukan rekomendasi dosis untuk
tanaman tertentu. P/K elemental dalam data tanah berbeda dari P₂O₅/K₂O pada
label pupuk. Nilai probe mg/kg tidak dipakai langsung sebagai kebutuhan kg/ha.
Jadwal, pembagian aplikasi, efisiensi, dan kombinasi pupuk tetap mengikuti
rencana budidaya yang sudah ditetapkan.

## Foto daun dan analisis Gemini

1. Tekan **Ambil foto daun** atau **Galeri**.
2. Isi jenis tanaman, fase pertumbuhan, serta gejala/kondisi lapangan bila ada.
3. Pilih apakah hasil soil tester terbaru disertakan. Data simulasi diberi
   label pada konteks AI dan tidak boleh dipakai sebagai bukti kondisi nyata.
4. Tekan **Kirim foto & analisis AI**. Foto dan konteks dikirim ke Gemini
   melalui Firebase AI Logic, bukan dianalisis dengan aturan warna lokal.
5. Hasil berisi gejala visual, sampai tiga dugaan masalah, tindakan perawatan,
   serta pemeriksaan lanjutan. Foto buram atau objek bukan daun diminta diulang.

Hasil merupakan **skrining visual**, bukan diagnosis pasti atau pengukuran kadar
nutrisi dari gambar. Keyakinan rendah/sedang/tinggi adalah penilaian kualitatif
AI, bukan persentase akurasi. Daun tanpa gejala jelas tidak menjamin seluruh
tanaman sehat. Konfirmasi lapangan diperlukan sebelum penanganan kimia.
Prompt tidak meminta resep campuran atau dosis pestisida/pupuk dari foto.

Pembatalan kamera tidak menghasilkan laporan. Kegagalan jaringan, App Check,
kuota, atau respons yang tidak valid menampilkan error dan mempertahankan foto
agar bisa dicoba lagi. Tidak ada fallback diagnosis simulasi. Hasil valid
disimpan dalam riwayat lahan; laporan bisa dihapus dari layar detail.

## Penyimpanan dan backend

- Project: `mikiko-smart-farming-q9n33a`.
- Provider: Gemini Developer API melalui Firebase AI Logic.
- Model default: `gemini-3.5-flash-lite`, dapat diganti dengan dart define
  `MIKIKO_AI_MODEL`. Model ini dipilih dari daftar model resmi yang mendukung
  input gambar tanpa mewajibkan billing. Batas kuota layanan tetap berlaku.
- Firebase Authentication anonim diperlukan pada backend AI.
- App Check ditegakkan untuk AI Logic. Nama resource App Check layanan ini
  adalah **`firebaseml.googleapis.com`**, sedangkan API inferensinya adalah
  `firebasevertexai.googleapis.com`.
- Riwayat: `users/{uid}/leafReports/{id}`, hanya dapat diakses UID pemilik.
  Wrapper dokumen memakai `mode: assessment`, bukan `simulation` atau `hardware`.
- Target pembanding berada pada payload `settings/app` per pengguna.
- Foto analisis dikompresi menjadi JPEG dengan sisi terpanjang maksimal
  1600 px. Riwayat menyimpan thumbnail JPEG maksimal 400 px bersama laporan;
  foto resolusi penuh tidak disimpan di Firestore atau Cloud Storage oleh aplikasi.
- Riwayat dan target memakai cache lokal serta antrean sinkronisasi Firestore.
  Analisis AI tetap memerlukan internet. Identitas tamu tetap per instalasi.
- Batas riwayat aplikasi: 50 laporan daun. Penghapusan laporan disinkronkan
  ke cloud saat online. Thumbnail disimpan bersama laporan yang bersangkutan.

## Build APK demo dan konfigurasi produksi

```powershell
# Dari smart_farming; path konfigurasi berisi kredensial App Check demo privat.
.\tools\build-demo.ps1 -AiConfig 'D:\Wahyu\.tools\mikiko-ai-demo.env.json'
```

Hasil: `dist/MIKIKO-Smart-Farming-v0.4.0-firebase.apk`.
File konfigurasi demo dibuat di luar repo dan **tidak boleh di-commit**.
Token App Check debug ditanam pada APK demo ini untuk sideload privat ke
smartphone pengguna; perlakukan APK tersebut sebagai build pengembangan privat.
Kredensial tersebut dapat dicabut melalui Firebase Console → App Check →
aplikasi Android/web → Manage debug tokens. Tidak ada Gemini API key rahasia
yang ditulis ke kode aplikasi.

Build tanpa `-AiConfig` memakai provider Play Integrity pada Android. Sebelum
distribusi publik, daftarkan konfigurasi App Check produksi, package ID dan
sertifikat signing yang benar. Web produksi memerlukan provider App Check web
yang sesuai. Build demo tidak dimaksudkan untuk diunggah sebagai APK produksi.
Paket `image_picker` memakai aktivitas kamera/pemilih foto Android; tidak perlu
meminta akses seluruh penyimpanan. iOS memiliki deskripsi izin kamera/galeri,
tetapi pengujian dan artefak pada pekerjaan ini difokuskan pada Android.

## Validasi

Pemeriksaan meliputi kalkulasi dosis dan satuan, penahanan saran pupuk saat EC
tinggi, asal data simulasi, migrasi snapshot lama, persistensi laporan/target,
penolakan respons AI yang tidak valid, kompresi gambar sebenarnya, serta alur
foto berhasil/batal/gagal di ukuran layar 320 dan 390 px. Tes keamanan menguji
bahwa laporan hanya dapat diakses pemiliknya dan tidak dapat ditulis dengan
mode sensor. Tes inferensi menggunakan foto asli dari dataset PlantVillage
hanya untuk memeriksa jalur gambar → Gemini → respons; bukan benchmark
akurasi diagnosis tanaman.

## Referensi

- [Firebase AI Logic: mulai menggunakan Flutter](https://firebase.google.com/docs/ai-logic/get-started)
- [Model yang didukung Firebase AI Logic](https://firebase.google.com/docs/ai-logic/models)
- [App Check untuk Firebase AI Logic](https://firebase.google.com/docs/ai-logic/app-check)
- [Resource enforcement App Check](https://firebase.google.com/docs/reference/appcheck/rest/v1/projects.services)
- [Interpretasi uji tanah dan rekomendasi pupuk — University of Missouri Extension](https://extension.missouri.edu/programs/soil-and-plant-testing-laboratory/spl-soil-analysis/spl-soil-test-procedures-results)
- [Urea — Petrokimia Gresik](https://petrokimia-gresik.com/product/pupuk-urea-non-subsidi)
- [SP-36 — Petrokimia Gresik](https://petrokimia-gresik.com/product/pupuk-sp-36)
- [Dataset foto uji PlantVillage](https://github.com/spMohanty/PlantVillage-Dataset)
