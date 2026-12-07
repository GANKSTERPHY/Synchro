#include <SPI.h>
#include <SD.h>
#include <Adafruit_NeoPixel.h>

#define SD_SCK 6
#define SD_MISO 21
#define SD_MOSI 13
#define SD_CS 4
#define STATUS_LED_PIN 48
#define STATUS_LED_COUNT 1

Adafruit_NeoPixel statusLed(STATUS_LED_COUNT, STATUS_LED_PIN, NEO_GRB + NEO_KHZ800);
bool sdMountSucceeded = false;


void setup() {
  statusLed.begin();
  statusLed.setBrightness(32);
  statusLed.clear();
  statusLed.show();

  Serial.begin(115200);
  delay(1500);

  Serial.println("\nMicroSD adapter test");
  Serial.printf("SCK=%d MISO=%d MOSI=%d CS=%d\n",
                SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);

  // Route the default ESP32-S3 SPI bus to the selected GPIOs.
  SPI.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  const uint32_t sdFrequency = 100000;  // 100 kHz
  Serial.printf("Mounting SD card at %lu Hz...\n", (unsigned long)sdFrequency);
  if (!SD.begin(SD_CS, SPI, sdFrequency)) {
    Serial.println("FAIL: SD.begin() failed. Card communication or filesystem mount failed.");
    Serial.println("Card type cannot be checked unless SD.begin() succeeds.");
    return;
  }
  sdMountSucceeded = true;
  statusLed.setPixelColor(0, statusLed.Color(0, 80, 0));
  statusLed.show();
  Serial.println("SD.begin() succeeded. Status LED is green.");

  uint8_t type = SD.cardType();
  if (type == CARD_NONE) {
    Serial.println("FAIL: No card detected.");
    return;
  }

  Serial.print("Card detected: ");
  if (type == CARD_MMC) Serial.println("MMC");
  else if (type == CARD_SD) Serial.println("SDSC");
  else if (type == CARD_SDHC) Serial.println("SDHC/SDXC");
  else Serial.println("unknown type");

  Serial.printf("Card size: %llu MB\n",
                (unsigned long long)(SD.cardSize() / (1024 * 1024)));
  Serial.printf("Filesystem size: %llu MB\n",
                (unsigned long long)(SD.totalBytes() / (1024 * 1024)));

  Serial.println("\nFiles on card:");
  File root = SD.open("/");
  if (!root) {
    Serial.println("FAIL: Could not open the card root directory.");
    return;
  }

  File entry = root.openNextFile();
  while (entry) {
    Serial.printf("  %s (%llu bytes)%s\n",
                  entry.name(),
                  (unsigned long long)entry.size(),
                  entry.isDirectory() ? " [directory]" : "");
    entry.close();
    entry = root.openNextFile();
  }
  root.close();

  File output = SD.open("/sd_test.txt", FILE_WRITE);
  if (!output) {
    Serial.println("FAIL: Could not create/open /sd_test.txt for writing.");
    return;
  }
  output.println("ESP32-S3 SD test passed");
  output.close();

  File input = SD.open("/sd_test.txt", FILE_READ);
  if (!input) {
    Serial.println("FAIL: Could not reopen /sd_test.txt for reading.");
    return;
  }

  String contents;
  while (input.available()) {
    contents += (char)input.read();
  }
  input.close();

  if (contents.indexOf("ESP32-S3 SD test passed") >= 0) {
    Serial.println("PASS: Wrote and read back /sd_test.txt.");
  } else {
    Serial.println("FAIL: Test text was not found in /sd_test.txt.");
  }
}

void loop() {
  if (!sdMountSucceeded) {
    static unsigned long lastToggle = 0;
    static bool ledOn = false;
    if (millis() - lastToggle >= 500) {
      lastToggle = millis();
      ledOn = !ledOn;
      statusLed.setPixelColor(0, ledOn ? statusLed.Color(80, 0, 0) : statusLed.Color(0, 0, 0));
      statusLed.show();
    }
  }
}