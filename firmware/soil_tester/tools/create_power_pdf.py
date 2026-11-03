"""Generate the 18650/J5019 addendum and combined wiring PDF.

Requires reportlab and pymupdf. Terminal labels were confirmed by the user;
protection, charge current and load performance remain unverified.
"""

import argparse
from datetime import date
from pathlib import Path

from create_wiring_pdf import (
    BOTTOM, LINE, MARGIN, MUTED, PAGE_H, PAGE_W, ROOT, WIDTH,
    WiringPdf, read_configuration, register_fonts,
)


class PowerPdf(WiringPdf):
    def finish_page(self):
        if self.max_bottom > BOTTOM:
            raise RuntimeError(f"Page {self.page} overflows: {self.max_bottom:.1f} > {BOTTOM:.1f}")
        self.c.setStrokeColor(LINE)
        self.c.line(MARGIN, 39, PAGE_W - MARGIN, 39)
        self.paragraph("DRAF DAYA | proteksi dan uji beban belum terverifikasi", MARGIN,
                       PAGE_H - 30, WIDTH - 80, 8.4, MUTED)
        self.paragraph(f"{self.page} / {getattr(self, 'total_pages', 3)}", PAGE_W - MARGIN - 50,
                       PAGE_H - 30, 50, 8.4, MUTED, align=2)
        self.c.showPage()


def generate(path: Path, created: str):
    register_fonts()
    _, version = read_configuration()
    path.parent.mkdir(parents=True, exist_ok=True)
    pdf = PowerPdf(path, version, created)
    pdf.c.setTitle("MIKIKO - Draf Daya 18650 1S + J5019")
    pdf.c.setSubject("Terminal J5019 dikonfirmasi pengguna; proteksi dan uji beban belum terverifikasi")

    top = pdf.header("Daya baterai soil tester", f"18650 satu sel + J5019 | {created}")
    top = pdf.callout("Label J5019 sudah dikonfirmasi pengguna",
                      "BAT+/BAT-, VOUT+/VOUT-, IN+/IN- dan USB-C untuk pengisian. "
                      "<b>Proteksi, arus pengisian dan kemampuan beban belum diperiksa.</b> "
                      "Cocokkan label; posisi fisik pad tidak diasumsikan.",
                      top, warning=True, size=10.5) + 15
    top = pdf.table(["Data", "Status"], [
        ["Sensor RS485 7-in-1", "4,5-30 V, dikonfirmasi pengguna"],
        ["Baterai", "18650 satu sel; kimia dan proteksi belum diketahui"],
        ["Target boost", "5,0 V; harus diukur sebelum disambungkan ke beban"],
    ], [160, WIDTH - 160], top, size=10.5) + 19
    top = pdf.section(1, "Alur daya yang direncanakan", top)
    box_width = (WIDTH - 38) / 3
    xs = [MARGIN + i * (box_width + 19) for i in range(3)]
    pdf.box(xs[0], top, box_width, 86, "18650 1S", "Sel + proteksi<br/>Li-ion: asumsi<br/>belum terverifikasi")
    pdf.box(xs[1], top, box_width, 86, "J5019", "BAT+ / BAT-: sel<br/>VOUT: target 5,0 V<br/>USB-C: pengisian")
    pdf.box(xs[2], top, box_width, 86, "Beban alat", "Sakelar utama<br/>Distribusi 5 V<br/>Regulator 3,3 V")
    for i in range(2):
        pdf.arrow(xs[i] + box_width + 2, xs[i + 1] - 2, top + 43)
    top += 103
    top = pdf.table(["Jalur", "Beban"], [
        ["5 V setelah sakelar", "Sensor +, VCC MAX485 standar, input 5V board ESP32-C3*"],
        ["3,3 V teratur", "TFT VCC/LED/RESET sesuai wiring saat ini, HW-504, buffer RS485"],
        ["GND sistem", "GND beban bersama; terhubung sisi terlindungi baterai"],
    ], [160, WIDTH - 160], top, size=10.3) + 12
    pdf.paragraph("* Verifikasi pinout board Super Mini. Input 5V board melewati regulator; "
                  "<b>5 V tidak boleh masuk pin 3V3 atau GPIO.</b> Kapasitas regulator board "
                  "untuk TFT/backlight dan seluruh beban 3,3 V perlu diuji.",
                  MARGIN, top, WIDTH, size=10.3)
    pdf.finish_page()

    top = pdf.header("Baterai dan pengisian", "Sambungan berdasarkan label terminal yang diberikan pengguna")
    top = pdf.section(2, "Proteksi sel dan terminal J5019", top)
    top = pdf.table(["Dari", "Ke / keterangan"], [
        ["Sel tanpa proteksi: + / -", "B+ / B- modul proteksi 1S common-port yang cocok"],
        ["P+ / P- proteksi 1S", "BAT+ / BAT- J5019, sesuai polaritas"],
        ["Alternatif: sel terlindungi", "+ / - sel ke BAT+ / BAT-; pastikan proteksi bawaan tersedia"],
        ["VOUT+ J5019", "Sakelar utama lalu jalur distribusi 5 V"],
        ["VOUT- J5019", "GND sistem dan negatif sensor, di sisi terlindungi sel"],
        ["USB-C J5019", "Adaptor USB 5 V untuk pengisian; IN+/IN- dibiarkan kosong"],
        ["IN+ / IN- J5019", "Alternatif masukan +5 V / GND saat USB-C tidak dipakai"],
    ], [180, WIDTH - 180], top, size=10.1, pad=6) + 12
    top = pdf.paragraph("<b>BAT untuk baterai; IN untuk masukan pengisian.</b> Jangan memakai "
                        "dua sumber melalui USB-C dan IN bersamaan. Ikuti diagram proteksi "
                        "aktual; jangan menyatukan B- sel langsung ke GND sistem karena "
                        "dapat melewati proteksi.",
                        MARGIN, top, WIDTH, size=10.3) + 15
    top = pdf.callout("Pastikan kimia dan batas pengisian sel",
                      "Draf mengasumsikan Li-ion biasa 3,6/3,7 V nominal dan 4,2 V penuh. "
                      "Ukuran 18650 sendiri tidak memastikan kimia. Cocokkan charger dan "
                      "arus pengisian dengan label/datasheet sel. Proteksi overcharge, "
                      "overdischarge dan hubung singkat harus tersedia; keberadaan charger "
                      "saja belum membuktikannya.", top, warning=True, size=10.3) + 15
    top = pdf.section(3, "Cara mengisi pada rancangan awal", top)
    top = pdf.paragraph("Matikan sakelar beban, lalu isi melalui <b>USB-C J5019 dengan adaptor "
                        "USB 5 V</b>. Biarkan IN+/IN- kosong. Pengisian sambil alat bekerja belum "
                        "dirancang karena fungsi power-path/load sharing belum diketahui. "
                        "Sakelar keluaran mematikan beban; J5019 masih terhubung ke baterai.",
                        MARGIN, top, WIDTH, size=10.6) + 15
    pdf.callout("Saat menggunakan USB ESP32 untuk unggah firmware",
                "Lepaskan sambungan daya eksternal dari pin 5V board terlebih dahulu. "
                "Jangan menggabungkan USB ESP32 dan keluaran boost tanpa rangkaian "
                "pemilih/isolasi daya yang sudah terverifikasi.", top, warning=True, size=10.3)
    pdf.finish_page()

    top = pdf.header("Pemeriksaan sebelum demo", "Target daya dan batas firmware saat ini")
    top = pdf.section(4, "Setel dan ukur bertahap", top)
    for text in [
        "<b>1.</b> Cocokkan sambungan dengan label BAT, VOUT, IN dan polaritas J5019. "
        "Periksa proteksi sel. Lepas semua beban saat pertama menyetel boost.",
        "<b>2.</b> Ukur keluaran boost dengan multimeter dan setel ke <b>5,0 V</b> "
        "sebelum memasang ESP32, MAX485 atau sensor. Jangan mengandalkan setelan pabrik.",
        "<b>3.</b> Uji beban per cabang, lalu bersamaan. Saat pengukuran, tegangan "
        "di terminal sensor harus tetap dalam 4,5-30 V; target sistem adalah 5 V stabil.",
        "<b>4.</b> Periksa jalur 3,3 V ketika TFT/backlight dan radio aktif. Jika "
        "regulator board tidak cukup, pilih regulator tambahan berdasarkan arus nyata. "
        "Jangan memparalelkan dua keluaran regulator.",
    ]:
        top = pdf.paragraph(text, MARGIN, top, WIDTH, size=10.6) + 11
    top = pdf.section(5, "Yang masih perlu dilengkapi", top + 3)
    top = pdf.table(["Bagian", "Status"], [
        ["J5019", "BAT/VOUT/IN dan USB-C sudah diketahui; proteksi, chip dan arus perlu diperiksa"],
        ["Arus dan lama pakai", "Belum dihitung; perlu arus sensor/TFT, kapasitas sel dan uji boost"],
        ["A08007 / baterai", "3012 + 7501; faktor 5,0133. ADC3 diuji pada acuan 3,27 V, koreksi 982277 ppm."],
        ["Kontrol daya sensor", "Belum ada load switch/GPIO kontrol; rancangan ini memakai sakelar manual"],
    ], [150, WIDTH - 150], top, size=10.2) + 14
    top = pdf.callout("A08007: gunakan profil dan pin baru pada halaman tambahan",
                      "Ukur <b>sisi baterai terlindungi BAT+/BAT-</b>, bukan VOUT boost. "
                      "Profil baterai: <b>S ke GPIO3, TFT CS ke GPIO8, DC ke GPIO10</b>. "
                      "CS memerlukan pull-up 4,6 kΩ ke 3,3 V. Gunakan sakelar dua kutub "
                      "untuk memutus beban dan masukan pengukuran saat ESP32 mati.",
                      top, size=10.2) + 12
    top = pdf.paragraph("<b>Acuan:</b> data sensor/jumlah sel dari pengguna; dokumen rencana "
                        "produk bagian 7. MAX485 standar memakai suplai 5 V; chip ESP32-C3 "
                        "memakai suplai 3,3 V. Datasheet chip tidak memverifikasi board J5019.",
                        MARGIN, top, WIDTH, size=9.2) + 6
    for label, url in [
        ("Analog Devices: MAX485", "https://www.analog.com/media/en/technical-documentation/data-sheets/MAX1487-MAX491.pdf"),
        ("Espressif: desain daya ESP32-C3", "https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/schematic-checklist.html"),
        ("TI: buffer SN74LVC1G125", "https://www.ti.com/lit/ds/symlink/sn74lvc1g125.pdf"),
    ]:
        top = pdf.paragraph(f'<a href="{url}" color="#136B4A">{label}</a>',
                            MARGIN, top, WIDTH, size=8.5) + 2
    pdf.finish_page()
    pdf.c.save()


def generate_battery(path: Path, created: str):
    register_fonts()
    pins, version = read_configuration("esp32c3_battery")
    ppm = pins.get("MIKIKO_BATTERY_CALIBRATION_PPM", 1000000)
    if (pins.get("MIKIKO_BATTERY_PIN"), pins.get("MIKIKO_TFT_CS_PIN"),
            pins.get("MIKIKO_TFT_DC_PIN")) != (3, 8, 10):
        raise ValueError("Update the battery wiring notes for the changed pin configuration.")
    pdf = PowerPdf(path, version, created)
    pdf.total_pages = 1
    pdf.c.setTitle("MIKIKO - A08007, status baterai dan perubahan pin TFT")
    top = pdf.header("Status baterai A08007", f"Firmware v{version} | profil esp32c3_battery | {created}")
    top = pdf.callout("Pindahkan dua kabel TFT sebelum unggah profil baterai",
                      "Matikan daya. <b>CS: GPIO10 ke GPIO8; DC: GPIO3 ke GPIO10.</b> "
                      "Pasang pull-up 4,6 kΩ dari CS GPIO8 ke 3,3 V (10 kΩ juga boleh). "
                      "Lepas DC dari GPIO3. <b>Biarkan S A08007 lepas sampai firmware baru terpasang.</b>",
                      top, warning=True, size=10.2) + 12
    top = pdf.table(["Terminal A08007", "Sambungan"], [
        ["VCC (terminal ukur)", "Positif baterai terlindungi/BAT+ melalui kutub kedua sakelar DPST"],
        ["GND (terminal ukur)", "GND sistem/VOUT- pada sisi terlindungi baterai"],
        ["S (header)", "GPIO3; dianjurkan kapasitor 100 nF dari GPIO3 ke GND dekat ESP32"],
        ["- (header)", "GND sistem; cocokkan kontinuitas dengan GND terminal ukur"],
        ["+ (header)", "Biarkan kosong untuk pembagi pasif ini; jangan diberi 5 V"],
    ], [160, WIDTH - 160], top, size=10.1, pad=6) + 12
    top = pdf.paragraph("<b>Resistor:</b> 3012 = 30.100 Ω; 7501 = 7.500 Ω. Dengan resistor "
                        "30,1 kΩ di sisi atas dan 7,5 kΩ ke GND, faktor = (30.100 + 7.500) / "
                        "7.500 = <b>5,0133</b>. Sel 4,2 V memberi S sekitar 0,838 V. "
                        "Pastikan hasil ini dengan multimeter sebelum S masuk ESP32.",
                        MARGIN, top, WIDTH, size=10.2) + 13
    top = pdf.callout("Sakelar DPST: dua pasangan kontak terpisah",
                      "Kutub 1: VOUT+ J5019 ke jalur 5 V beban. "
                      "Kutub 2: BAT+ terlindungi ke VCC ukur A08007. "
                      "<b>Jangan satukan jalur BAT+ dengan VOUT+.</b> Kedua kutub membuka "
                      "bersamaan saat OFF agar baterai tidak memberi sinyal ke ESP32 yang mati.",
                      top, warning=True, size=10.1) + 12
    top = pdf.paragraph("<b>TFT/Serial:</b> pembacaan tiap 2 detik saat idle (tertunda saat RS485), voltase + NORMAL, "
                        "RENDAH (≤3,50 V), KRITIS (≤3,30 V). Batas ini asumsi Li-ion 1S biasa, "
                        "bukan pemutus daya. Tidak ada persentase atau deteksi sedang mengisi. "
                        "Bacaan tidak masuk akal: CEK SENSOR/CEK TEGANGAN, nilai valid null. "
                        "Serial <b>b</b> membaca segera; JSON bertipe battery_status.",
                        MARGIN, top, WIDTH, size=10.2) + 10
    top = pdf.paragraph("<b>Kalibrasi:</b> PPM_baru = PPM_lama × V_multimeter / V_firmware. "
                        f"Profil board ini: <b>{ppm} ppm</b>. Uji sumber 3V3: multimeter "
                        "3,27 V; firmware sekitar 3,27 V setelah koreksi. Ini uji satu titik. "
                        "Sel sehat belum diuji; sel lama 0,11 V tidak dipakai/diisi. "
                        "Ulangi kalibrasi bila board atau modul diganti.",
                        MARGIN, top, WIDTH, size=9.7) + 8
    pdf.paragraph('<a href="https://www.koaglobal.com/product/library/resistor/marking?sc_lang=en" color="#136B4A">'
                  'KOA: kode resistor</a> · '
                  '<a href="https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html" color="#136B4A">'
                  'Espressif: ADC</a> · '
                  '<a href="https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32c3/schematic-checklist.html" color="#136B4A">'
                  'Espressif: strapping</a>', MARGIN, top, WIDTH, size=8.5)
    pdf.finish_page()
    pdf.c.save()


def combine(pin_pdf: Path, power_pdf: Path, output: Path, battery_pdf: Path):
    import pymupdf

    output.parent.mkdir(parents=True, exist_ok=True)
    with pymupdf.open() as combined:
        with pymupdf.open(pin_pdf) as pins:
            if len(pins) != 3:
                raise ValueError("Expected three pin-guide pages; update the combined PDF bookmarks.")
            combined.insert_pdf(pins)
        with pymupdf.open(power_pdf) as power:
            if len(power) != 3:
                raise ValueError("Expected three power-guide pages; update the combined PDF bookmarks.")
            combined.insert_pdf(power)
        with pymupdf.open(battery_pdf) as battery:
            combined.insert_pdf(battery)
        combined.set_metadata({
            "title": "MIKIKO - Konfigurasi Lengkap ESP32-C3, 18650 1S dan J5019",
            "author": "MIKIKO",
            "subject": "GPIO dan daya baterai; proteksi dan pengujian beban belum terverifikasi",
        })
        combined.set_toc([[1, title, i + 1] for i, title in enumerate([
            "1. Pin ESP32-C3", "2. TFT dan joystick HW-504", "3. MAX485 dan sensor",
            "4. Alur daya baterai", "5. Terminal J5019 dan pengisian", "6. Pemeriksaan sebelum demo",
            "7. A08007, status baterai dan perubahan pin TFT",
        ])])
        for i, page in enumerate(combined):
            # Replace only the original page counter, keeping all content/links.
            page.draw_rect(pymupdf.Rect(page.rect.width - 94, page.rect.height - 34,
                                       page.rect.width - 30, page.rect.height - 14),
                           color=None, fill=(1, 1, 1), overlay=True)
            page.insert_textbox(pymupdf.Rect(page.rect.width - 88, page.rect.height - 30,
                                            page.rect.width - 36, page.rect.height - 15),
                                f"{i + 1} / {len(combined)}", fontname="helv", fontsize=8.4,
                                color=(0.32, 0.40, 0.37), align=2, overlay=True)
        combined.save(output, garbage=4, deflate=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--date", default=date.today().isoformat())
    parser.add_argument("--output", type=Path,
                        default=ROOT / "docs/MIKIKO-Konfigurasi-Daya-18650-J5019-DRAF.pdf")
    parser.add_argument("--pin-pdf", type=Path,
                        default=ROOT / "docs/MIKIKO-Konfigurasi-Pin-ESP32C3-HW504-TFT-A08007-v0.5.0.pdf")
    parser.add_argument("--combined-output", type=Path,
                        default=ROOT / "docs/MIKIKO-Konfigurasi-Lengkap-ESP32C3-18650-J5019.pdf")
    args = parser.parse_args()
    generate(args.output, args.date)
    print(f"Created {args.output}")
    battery_pdf = ROOT / "docs/MIKIKO-A08007-Status-Baterai-v0.5.0.pdf"
    generate_battery(battery_pdf, args.date)
    print(f"Created {battery_pdf}")
    combine(args.pin_pdf, args.output, args.combined_output, battery_pdf)
    print(f"Created {args.combined_output}")


if __name__ == "__main__":
    main()
