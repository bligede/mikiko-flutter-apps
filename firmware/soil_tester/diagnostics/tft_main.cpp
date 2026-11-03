#include <Arduino.h>
#include <Adafruit_ILI9341.h>
#include <SPI.h>

#include "config.h"
#include "debounced_button.h"

// Diagnostic instrumentation, not a claim that the display has been repaired.
// Same GPIO mapping, software reset, and SPI frequency as the normal firmware.
namespace {
Adafruit_ILI9341 tft(&SPI, config::kTftDcPin, config::kTftCsPin,
                     config::kTftRstPin);
DebouncedButton nextButton(config::kDebounceMs);
struct Frame {
  const char* name;
  uint16_t background;
  uint16_t foreground;
};
const Frame frames[] = {
    {"MERAH", ILI9341_RED, ILI9341_WHITE},
    {"HIJAU", ILI9341_GREEN, ILI9341_BLACK},
    {"BIRU", ILI9341_BLUE, ILI9341_WHITE},
    {"PUTIH", ILI9341_WHITE, ILI9341_BLACK},
    {"HITAM", ILI9341_BLACK, ILI9341_WHITE},
};
constexpr uint8_t kFrameCount = sizeof(frames) / sizeof(frames[0]);
constexpr uint32_t kFrameMs = 2500;
uint8_t frameIndex = 0;
uint32_t paintedAt = 0;
bool paused = false;
uint32_t activeSpiHz = config::kTftSpiHz;

void printConfig() {
  Serial.printf("MIKIKO TFT-ONLY DIAGNOSTIC | base v%s\n", config::kFirmwareVersion);
  Serial.printf("SCK=%d MOSI=%d CS=%d DC=%d RST=%d SPI=%luHz rotation=%u\n",
                config::kTftSckPin, config::kTftMosiPin, config::kTftCsPin,
                config::kTftDcPin, config::kTftRstPin,
                static_cast<unsigned long>(activeSpiHz), config::kTftRotation);
  Serial.println("MISO is not connected: no controller ID/readback is available.");
  Serial.println("Serial: c=config, p=pause/resume, n=next color, r=reinitialize TFT.");
  Serial.println("s=1MHz SPI test; f=restore normal firmware SPI frequency.");
  Serial.println("HW-504 SW: next color. Sensor transactions are not performed.");
}

void paintFrame() {
  const Frame& frame = frames[frameIndex];
  tft.fillScreen(frame.background);
  tft.setTextColor(frame.foreground);
  tft.setTextSize(2);
  tft.setCursor(12, 18);
  tft.print("MIKIKO TFT TEST");
  tft.setTextSize(3);
  tft.setCursor(12, 93);
  tft.print(frame.name);
  tft.setTextSize(1);
  tft.setCursor(12, 201);
  tft.print("ILI9341 | visual check required");
  Serial.printf("SPI_FRAME_SENT=%s | visual confirmation required\n", frame.name);
  paintedAt = millis();
}

void initializeTft() {
  Serial.println("TFT_INIT_BEGIN");
  digitalWrite(config::kTftCsPin, HIGH);
  pinMode(config::kTftCsPin, OUTPUT);
  SPI.begin(config::kTftSckPin, -1, config::kTftMosiPin, config::kTftCsPin);
  tft.begin(activeSpiHz);
  tft.setRotation(config::kTftRotation);
  tft.setTextWrap(false);
  Serial.println("TFT_INIT_RETURNED (not proof of a display response)");
  paintFrame();
}

void nextFrame() {
  frameIndex = (frameIndex + 1) % kFrameCount;
  paintFrame();
}
}  // namespace

void setup() {
  // Keep the RS485 transmitter disabled while isolating the TFT subsystem.
  if (config::kDirectionPin >= 0) {
    digitalWrite(config::kDirectionPin, LOW);
    pinMode(config::kDirectionPin, OUTPUT);
  }
  pinMode(config::kButtonPin, INPUT_PULLUP);
  Serial.begin(config::kConsoleBaud);
  const uint32_t start = millis();
  while (!Serial && static_cast<uint32_t>(millis() - start) < 1500) delay(5);
  printConfig();
  initializeTft();
  nextButton.reset(digitalRead(config::kButtonPin) == LOW, millis());
}

void loop() {
  for (uint8_t i = 0; i < 16 && Serial.available(); ++i) {
    const char command = static_cast<char>(Serial.read());
    if (command == 'c' || command == 'C') printConfig();
    if (command == 'p' || command == 'P') {
      paused = !paused;
      Serial.println(paused ? "PATTERN_PAUSED" : "PATTERN_RESUMED");
      paintedAt = millis();
    }
    if (command == 'n' || command == 'N') nextFrame();
    if (command == 'r' || command == 'R') initializeTft();
    if (command == 's' || command == 'S' || command == 'f' || command == 'F') {
      activeSpiHz = (command == 's' || command == 'S') ? 1000000UL : config::kTftSpiHz;
      printConfig();
      initializeTft();
    }
  }
  if (nextButton.update(digitalRead(config::kButtonPin) == LOW, millis()) ||
      (!paused && static_cast<uint32_t>(millis() - paintedAt) >= kFrameMs)) {
    nextFrame();
  }
  delay(1);
}
