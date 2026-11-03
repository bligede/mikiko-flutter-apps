"""Generate the Indonesian ESP32-C3 wiring PDF from the actual build pin map.

Requires reportlab. Example: python tools/create_wiring_pdf.py --date 2026-10-31
"""

import argparse
import configparser
from datetime import date
import json
from pathlib import Path
import re

from reportlab.lib import colors
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen import canvas
from reportlab.platypus import Paragraph, Table, TableStyle


ROOT = Path(__file__).resolve().parents[1]
PAGE_W, PAGE_H = A4
MARGIN = 36
WIDTH = PAGE_W - MARGIN * 2
BOTTOM = PAGE_H - 53
INK = colors.HexColor("#17332D")
GREEN = colors.HexColor("#136B4A")
MUTED = colors.HexColor("#52675F")
PALE = colors.HexColor("#EDF6F1")
LINE = colors.HexColor("#D7E4DC")
GOLD = colors.HexColor("#FFF2D8")
GOLD_INK = colors.HexColor("#78521D")
WHITE = colors.white


def register_fonts():
    options = [
        (Path("C:/Windows/Fonts/arial.ttf"), Path("C:/Windows/Fonts/arialbd.ttf")),
        (Path("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"),
         Path("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf")),
    ]
    for regular, bold in options:
        if regular.is_file() and bold.is_file():
            pdfmetrics.registerFont(TTFont("Body", str(regular)))
            pdfmetrics.registerFont(TTFont("Body-Bold", str(bold)))
            pdfmetrics.registerFontFamily("Body", normal="Body", bold="Body-Bold")
            return
    raise SystemExit("Install Arial or DejaVu Sans to generate this PDF.")


def read_configuration(environment="esp32c3"):
    ini = configparser.ConfigParser(interpolation=None)
    ini.read(ROOT / "platformio.ini", encoding="utf-8")
    pins = {name: int(value) for name, value in re.findall(
        r"-D(MIKIKO_\w+)=(-?\d+)", ini["env:" + environment]["build_flags"])}
    version = re.search(r'kFirmwareVersion\[\] = "([^"]+)"',
                        (ROOT / "include/config.h").read_text(encoding="utf-8"))[1]
    return pins, version


class WiringPdf:
    def __init__(self, path, version, created):
        self.c = canvas.Canvas(str(path), pagesize=A4, pageCompression=1)
        self.c.setTitle(f"MIKIKO - Konfigurasi Pin ESP32-C3 HW-504 TFT v{version}")
        self.c.setAuthor("MIKIKO")
        self.c.setSubject("Wiring ESP32-C3, joystick HW-504, ILI9341, MAX485 dan sensor tanah 7-in-1")
        self.version = version
        self.created = created
        self.page = 0
        self.max_bottom = 0

    def paragraph(self, text, x, top, width, size=11.2, color=INK,
                  bold=False, leading=None, align=0):
        style = ParagraphStyle("local", fontName="Body-Bold" if bold else "Body",
                               fontSize=size, leading=leading or size * 1.32,
                               textColor=color, alignment=align)
        p = Paragraph(text, style)
        _, height = p.wrap(width, PAGE_H)
        p.drawOn(self.c, x, PAGE_H - top - height)
        self.max_bottom = max(self.max_bottom, top + height)
        return top + height

    def header(self, title, subtitle):
        self.page += 1
        self.max_bottom = 0
        self.c.setFillColor(GREEN)
        self.c.roundRect(MARGIN, PAGE_H - 55, 75, 21, 5, fill=1, stroke=0)
        self.paragraph("MIKIKO", MARGIN, 37, 75, 11.2, WHITE, True, align=TA_CENTER)
        self.paragraph("PANDUAN WIRING  /  ESP32-C3", MARGIN + 88, 39,
                       WIDTH - 88, 9.3, MUTED, True)
        self.paragraph(title, MARGIN, 72, WIDTH, 23, INK, True)
        return self.paragraph(subtitle, MARGIN, 106, WIDTH, 10.5, MUTED) + 18

    def section(self, number, title, top):
        self.c.setFillColor(GREEN)
        self.c.circle(MARGIN + 10, PAGE_H - top - 10, 10, fill=1, stroke=0)
        self.paragraph(str(number), MARGIN, top + 2, 20, 10.5, WHITE, True, align=TA_CENTER)
        self.paragraph(title, MARGIN + 30, top, WIDTH - 30, 13.3, INK, True)
        return top + 29

    def table(self, headings, rows, widths, top, size=11.1, pad=7):
        base = ParagraphStyle("cell", fontName="Body", fontSize=size,
                              leading=size * 1.26, textColor=INK)
        head = ParagraphStyle("head", parent=base, fontName="Body-Bold", textColor=WHITE)
        cells = [[Paragraph(v, head) for v in headings]]
        cells.extend([[Paragraph(v, base) for v in row] for row in rows])
        t = Table(cells, colWidths=widths, hAlign="LEFT")
        t.setStyle(TableStyle([
            ("BACKGROUND", (0, 0), (-1, 0), GREEN),
            ("ROWBACKGROUNDS", (0, 1), (-1, -1), [WHITE, PALE]),
            ("LINEBELOW", (0, 0), (-1, 0), 0.6, GREEN),
            ("LINEBELOW", (0, 1), (-1, -1), 0.35, LINE),
            ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
            ("LEFTPADDING", (0, 0), (-1, -1), 9),
            ("RIGHTPADDING", (0, 0), (-1, -1), 9),
            ("TOPPADDING", (0, 0), (-1, -1), pad),
            ("BOTTOMPADDING", (0, 0), (-1, -1), pad),
        ]))
        _, height = t.wrap(WIDTH, PAGE_H)
        t.drawOn(self.c, MARGIN, PAGE_H - top - height)
        self.max_bottom = max(self.max_bottom, top + height)
        return top + height

    def callout(self, title, body, top, warning=False, size=11):
        background = GOLD if warning else PALE
        color = GOLD_INK if warning else INK
        style = ParagraphStyle("measure", fontName="Body", fontSize=size,
                               leading=size * 1.32)
        p = Paragraph(body, style)
        _, height = p.wrap(WIDTH - 26, PAGE_H)
        total = 15 + 20 + height + 12
        self.c.setFillColor(background)
        self.c.roundRect(MARGIN, PAGE_H - top - total, WIDTH, total, 7, fill=1, stroke=0)
        self.paragraph(title, MARGIN + 13, top + 11, WIDTH - 26, size + 0.3, color, True)
        self.paragraph(body, MARGIN + 13, top + 33, WIDTH - 26, size, color)
        return top + total

    def finish_page(self):
        if self.max_bottom > BOTTOM:
            raise RuntimeError(f"Page {self.page} overflows: {self.max_bottom:.1f} > {BOTTOM:.1f}")
        self.c.setStrokeColor(LINE)
        self.c.line(MARGIN, 39, PAGE_W - MARGIN, 39)
        self.paragraph(f"MIKIKO Soil Tester  |  Firmware v{self.version}",
                       MARGIN, PAGE_H - 30, WIDTH - 100, 8.4, MUTED)
        self.paragraph(f"{self.page} / 3", PAGE_W - MARGIN - 50,
                       PAGE_H - 30, 50, 8.4, MUTED, align=2)
        self.c.showPage()

    def arrow(self, x1, x2, top, color=GREEN):
        y = PAGE_H - top
        self.c.setStrokeColor(color)
        self.c.setFillColor(color)
        self.c.setLineWidth(1.6)
        self.c.line(x1, y, x2 - 5, y)
        p = self.c.beginPath()
        p.moveTo(x2, y)
        p.lineTo(x2 - 7, y + 4)
        p.lineTo(x2 - 7, y - 4)
        p.close()
        self.c.drawPath(p, fill=1, stroke=0)

    def box(self, x, top, width, height, title, body):
        self.c.setFillColor(PALE)
        self.c.setStrokeColor(LINE)
        self.c.roundRect(x, PAGE_H - top - height, width, height, 6, fill=1, stroke=1)
        self.paragraph(title, x + 8, top + 11, width - 16, 10.5, INK, True, align=TA_CENTER)
        self.paragraph(body, x + 8, top + 32, width - 16, 10.2, MUTED, align=TA_CENTER)


def generate(path, pins, version, created):
    pdf = WiringPdf(path, version, created)
    gp = lambda name: f"GPIO{pins['MIKIKO_' + name + '_PIN']}"
    # This document's software-reset note applies to the uploaded C3 layout.
    if pins["MIKIKO_TFT_RST_PIN"] != -1:
        raise SystemExit("Update the document's TFT reset notes for this changed configuration.")

    # Page 1: a quick scan from the MCU side.
    top = pdf.header("Konfigurasi pin ESP32-C3",
                     f"Soil Tester · HW-504 · ILI9341 2,2 inci · RS485 7-in-1<br/>"
                     f"Firmware v{version}  |  {created}")
    battery_enabled = bool(pins.get("MIKIKO_BATTERY_ENABLED", 0))
    top = pdf.callout("Baca nomor GPIO pada board",
                      "Nomor berikut adalah <b>GPIO</b>, bukan nomor urut kaki fisik. "
                      + ("Profil <b>esp32c3_battery</b>: ubah kabel TFT sebelum unggah."
                         if battery_enabled else "Profil <b>esp32c3</b>, tanpa pembacaan baterai."),
                      top, size=10.8) + 18
    top = pdf.section(1, "Peta seluruh sinyal", top)
    rows = [
        (gp("JOYSTICK_X"), "Joystick HW-504", "VRx — sumbu kiri/kanan"),
        (gp("JOYSTICK_Y"), "Joystick HW-504", "VRy — sumbu atas/bawah"),
        (gp("TFT_DC"), "TFT ILI9341", "DC / A0 / RS"),
        (gp("RS485_RX"), "MAX485 → ESP32", "RO <b>melalui buffer 5 V → 3,3 V</b>"),
        (gp("RS485_TX"), "ESP32 → MAX485", "DI — data kirim"),
        (gp("RS485_DIR"), "ESP32 → MAX485", "DE dan /RE <b>disatukan</b>"),
        (gp("BUTTON"), "Joystick HW-504", "SW — klik joystick untuk UKUR"),
        (gp("TFT_CS"), "TFT ILI9341", "CS — pemilih layar"),
        (gp("TFT_SCK"), "TFT ILI9341", "SCK / CLK — clock SPI"),
        (gp("TFT_MOSI"), "TFT ILI9341", "SDA / SDI / MOSI — data SPI"),
    ]
    if battery_enabled:
        rows.append((gp("BATTERY"), "Voltage sensor A08007", "S — sinyal pembagi tegangan baterai"))
    rows.sort(key=lambda row: int(row[0].replace("GPIO", "")))
    top = pdf.table(["ESP32-C3", "Komponen", "Sambungkan ke"],
                    [[f"<b>{a}</b>", b, c] for a, b, c in rows],
                    [79, 137, WIDTH - 216], top, size=10.6, pad=6) + 15
    top = pdf.callout("Perubahan untuk profil baterai" if battery_enabled else "Perubahan TFT dari firmware v0.3.0",
                      (f"<b>CS: GPIO10 → {gp('TFT_CS')} · DC: GPIO3 → {gp('TFT_DC')}.</b><br/>"
                       f"Tambahkan pull-up 4,6 kΩ dari CS {gp('TFT_CS')} ke 3,3 V. "
                       f"S A08007 → {gp('BATTERY')}. RESET TFT tetap 3,3 V."
                       if battery_enabled else
                      f"<b>SCK → {gp('TFT_SCK')} · MOSI → {gp('TFT_MOSI')} · RESET → 3,3 V.</b><br/>"
                      f"{gp('JOYSTICK_X')} dan {gp('JOYSTICK_Y')} sekarang dipakai joystick. "
                      f"Lepaskan kabel RESET TFT lama dari {gp('TFT_SCK')}."), top, warning=True, size=10.6) + 15
    pdf.paragraph("<b>Tidak dipakai untuk sambungan eksternal:</b> GPIO18/19 (USB), "
                  + ("GPIO2/9. GPIO8 dipakai CS dengan pull-up agar HIGH saat reset.<br/>"
                     if battery_enabled else "GPIO2/8/9 (strapping). Jangan gunakan GPIO flash internal.<br/>") +
                  "Rincian daya ada di halaman 2–3. Seluruh sinyal ESP32 memakai level 3,3 V.",
                  MARGIN, top, WIDTH, 10.7, MUTED)
    pdf.finish_page()

    # Page 2: connector labels, including all power and unused display pins.
    top = pdf.header("Joystick dan layar",
                     "Sambungan berdasarkan label pin modul. Urutan fisik konektor dapat berbeda.")
    top = pdf.section(2, "Joystick HW-504 — lima pin", top)
    top = pdf.table(["Pin HW-504", "Ke ESP32-C3", "Keterangan"], [
        ["GND", "GND", "Ground bersama"],
        ["VCC / +5V", "<b>3,3 V</b>", "Pada rangkaian ini suplai modul dengan 3,3 V"],
        ["VRx", f"<b>{gp('JOYSTICK_X')}</b>", "Input analog ADC1"],
        ["VRy", f"<b>{gp('JOYSTICK_Y')}</b>", "Input analog ADC1"],
        ["SW", f"<b>{gp('BUTTON')}</b>", "Klik aktif LOW; pull-up sudah di firmware"],
    ], [112, 108, WIDTH - 220], top, size=10.9, pad=5.5) + 12
    top = pdf.paragraph("<b>Meski tercetak +5V, berikan 3,3 V pada HW-504.</b> "
                        "Biarkan joystick di tengah dan tidak ditekan saat alat dinyalakan.",
                        MARGIN, top, WIDTH, 11, GOLD_INK) + 18
    top = pdf.section(3, "TFT SPI ILI9341 — 240 × 320", top)
    top = pdf.table(["Pin TFT", "Sambungan", "Keterangan"], [
        ["SCK / CLK", f"<b>{gp('TFT_SCK')}</b>", "Sebagian board C3 memberi label RX"],
        ["SDA / SDI / MOSI", f"<b>{gp('TFT_MOSI')}</b>", "Sebagian board C3 memberi label TX"],
        ["CS", f"<b>{gp('TFT_CS')}</b>", "Tambahkan pull-up 4,6 kΩ ke 3,3 V"],
        ["DC / A0 / RS", f"<b>{gp('TFT_DC')}</b>", "Pemilih data / perintah"],
        ["RESET / RST", "<b>3,3 V</b>", "Bukan GPIO; firmware memakai software reset"],
        ["SDO / MISO", "Tidak dipasang", "Pembacaan balik layar tidak dipakai"],
        ["GND", "GND", "Ground bersama"],
        ["VCC", "Ikuti modul", "Periksa label / regulator papan TFT"],
        ["LED / BL", "Ikuti modul", "Backlight perlu pembatas arus bila belum ada"],
    ], [126, 108, WIDTH - 234], top, size=10.6, pad=5.2) + 13
    top = pdf.paragraph("<b>Sinyal TFT: 3,3 V.</b> VCC dan backlight mengikuti spesifikasi "
                        "modul; jangan menebak 5 V untuk semua pin. SDA pada tabel adalah "
                        "<b>SPI, bukan I2C</b>. Pin SD/touch tambahan tidak digunakan.",
                        MARGIN, top, WIDTH, 10.6, MUTED) + 15
    pdf.callout("Kontrol setelah alat menyala",
                 "<b>Klik SW:</b> ukur · <b>Kiri/kanan:</b> UKUR / HASIL / INFO.<br/>"
                 "<b>Atas/bawah pada UKUR:</b> pilih 7-IN-1 atau NPK. Kembalikan joystick "
                 "ke tengah sebelum gerakan berikutnya.", top, size=10.6)
    pdf.finish_page()

    # Page 3: the electrical distinction between a 5 V transceiver and 3.3 V MCU.
    top = pdf.header("RS485 dan sensor 7-in-1",
                     "Untuk MAX485 standar 5 V dengan pin RO, DI, DE, /RE dan arah manual.")
    top = pdf.section(4, "Jalur penerima: RO tidak langsung ke GPIO", top)
    diagram_top = top
    left_x, left_w = MARGIN, 112
    mid_x, mid_w = MARGIN + 187, 150
    right_x, right_w = PAGE_W - MARGIN - 111, 111
    pdf.box(left_x, diagram_top, left_w, 67, "MAX485", "RO = sinyal keluar")
    pdf.box(mid_x, diagram_top, mid_w, 67, "SN74LVC1G125", "A masuk · Y keluar")
    pdf.box(right_x, diagram_top, right_w, 67, "ESP32-C3", f"RX = {gp('RS485_RX')}")
    pdf.arrow(left_x + left_w + 4, mid_x - 5, diagram_top + 38)
    pdf.arrow(mid_x + mid_w + 4, right_x - 5, diagram_top + 38)
    pdf.paragraph("level 5 V", left_x + left_w + 5, diagram_top + 15, 68, 9.1,
                  GOLD_INK, True, align=TA_CENTER)
    pdf.paragraph("level 3,3 V", mid_x + mid_w + 4, diagram_top + 15, 69, 9.1,
                  GREEN, True, align=TA_CENTER)
    top = pdf.paragraph("<b>Buffer:</b> VCC → 3,3 V; GND → GND; /OE → GND. "
                        "Pasang kapasitor bypass 100 nF dekat VCC/GND. "
                        "Nama A/Y adalah fungsi pin; nomor kaki mengikuti paket IC yang dibeli.",
                        MARGIN, diagram_top + 81, WIDTH, 10.5, MUTED) + 17
    top = pdf.table(["Sambungan", "Tujuan"], [
        [f"ESP32-C3 <b>{gp('RS485_TX')}</b>", "MAX485 <b>DI</b>"],
        [f"ESP32-C3 <b>{gp('RS485_DIR')}</b>", "MAX485 <b>DE + /RE</b>, disatukan"],
        ["MAX485 A / B", "Sensor A / B sesuai manual / label"],
    ], [208, WIDTH - 208], top, size=11.1, pad=6) + 18
    top = pdf.section(5, "Daya dan ground", top)
    top = pdf.table(["Komponen", "Catu yang digunakan"], [
        ["Modul MAX485 standar", "<b>5 V</b> sesuai spesifikasi modul"],
        ["Buffer SN74LVC1G125", "<b>3,3 V</b>"],
        ["Sensor tanah 7-in-1", "<b>4,5-30 V</b> menurut pengguna; target jalur daya <b>5 V</b>"],
        ["GND nonisolated", "Satukan GND ESP32, TFT, HW-504, buffer, MAX485 dan catu sensor"],
    ], [175, WIDTH - 175], top, size=10.9, pad=6) + 14
    top = pdf.callout("Sebelum menyalakan rangkaian",
                      "Matikan daya saat memasang kabel. <b>RO MAX485 5 V wajib disesuaikan "
                      "sebelum masuk RX ESP32.</b> Jangan memberi daya probe dari GPIO dan "
                      "pastikan tegangan pada probe tidak turun di bawah 4,5 V saat membaca. "
                      "Untuk modul isolated atau arah otomatis, gunakan skema modulnya sendiri.",
                      top, warning=True, size=10.5) + 14
    record_path = ROOT / ("dist/UPLOAD-RESULT-esp32c3-battery.json" if battery_enabled
                          else "dist/UPLOAD-RESULT-esp32c3.json")
    record = json.loads(record_path.read_text(encoding="utf-8")) if record_path.exists() else {}
    verified = (record.get("firmware_version") == version and record.get("upload_success")
                and record.get("flash_hash_verified") and record.get("serial_config_response_verified"))
    status = (f"v{version} telah diunggah ke ESP32-C3; verifikasi flash dan Serial lulus. "
              if verified else f"Konfigurasi mengacu pada firmware v{version}, target ESP32-C3. ")
    top = pdf.paragraph("<b>Status firmware:</b> " + status +
                        (("Boot/TFT normal; ADC diuji dengan sumber 3V3. Sel baterai sehat belum diuji. "
                          if record.get("display_visual_confirmed") else
                          "Profil baterai/pin TFT baru belum diuji fisik. ") if battery_enabled else
                         "TFT/navigasi pernah dikonfirmasi normal; SW dan gejala putih masih diperiksa. ") +
                        "Profil sensor masih <b>RAW</b> sampai register dan skalanya dikonfirmasi.",
                        MARGIN, top, WIDTH, 10.4, MUTED) + 12
    pdf.paragraph("<b>Acuan:</b> platformio.ini [env:esp32c3] dan panduan firmware. "
                  '<link href="https://www.analog.com/en/products/max485.html" color="#136B4A">'
                  'Datasheet MAX485</link> · '
                  '<link href="https://www.ti.com/lit/ds/symlink/sn74lvc1g125.pdf" color="#136B4A">'
                  'Datasheet SN74LVC1G125</link> · '
                  '<link href="https://github.com/adafruit/Adafruit_ILI9341" color="#136B4A">'
                  'Driver ILI9341</link>.', MARGIN, top, WIDTH, 8.8, MUTED)
    pdf.finish_page()
    pdf.c.save()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--date", required=True, help="User-local document date, YYYY-MM-DD")
    parser.add_argument("--environment", default="esp32c3", choices=("esp32c3", "esp32c3_battery"))
    args = parser.parse_args()
    created = date.fromisoformat(args.date)
    months = ("Januari", "Februari", "Maret", "April", "Mei", "Juni", "Juli",
              "Agustus", "September", "Oktober", "November", "Desember")
    label = f"{created.day} {months[created.month - 1]} {created.year}"
    register_fonts()
    pins, version = read_configuration(args.environment)
    suffix = "-A08007" if args.environment == "esp32c3_battery" else ""
    output = ROOT / "docs" / f"MIKIKO-Konfigurasi-Pin-ESP32C3-HW504-TFT{suffix}-v{version}.pdf"
    output.parent.mkdir(exist_ok=True)
    generate(output, pins, version, label)
    print(f"Created: {output}")
    print(f"Pages: 3 | Size: {output.stat().st_size:,} bytes | Pins read from platformio.ini")


if __name__ == "__main__":
    main()
