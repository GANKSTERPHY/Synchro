#include <SPI.h>
#include <SD.h>
#include <AudioFileSourceSD.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>

// Existing ESP32-S3 SD card wiring.
#define SD_SCK  6
#define SD_MISO 21
#define SD_MOSI 13
#define SD_CS   4
SPIClass spiSD(HSPI);

// MAX98357A wiring: BCLK=GPIO12, LRC/WS=GPIO11, DIN=GPIO10.
#define I2S_BCLK 12
#define I2S_LRC  11
#define I2S_DOUT 10

AudioGeneratorMP3 mp3;
AudioFileSourceSD audioSource;
// Use a larger I2S DMA queue while isolating audio playback.
AudioOutputI2S audioOutput(0, AudioOutputI2S::EXTERNAL_I2S, 32);

bool findFirstMp3(const String& folderPath, String& foundPath) {
  File folder = SD.open(folderPath);
  if (!folder || !folder.isDirectory()) return false;

  File entry = folder.openNextFile();
  while (entry) {
    String entryName = String(entry.name());
    String entryPath;
    if (entryName.startsWith("/")) {
      entryPath = entryName;
    } else if (folderPath == "/") {
      entryPath = "/" + entryName;
    } else {
      entryPath = folderPath + "/" + entryName;
    }

    if (entry.isDirectory()) {
      entry.close();
      if (findFirstMp3(entryPath, foundPath)) {
        folder.close();
        return true;
      }
    } else {
      String lowerName = entryName;
      lowerName.toLowerCase();
      entry.close();
      if (lowerName.endsWith(".mp3")) {
        foundPath = entryPath;
        folder.close();
        return true;
      }
    }
    entry = folder.openNextFile();
  }

  folder.close();
  return false;
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("Audio-only MP3/I2S test");

  pinMode(SD_CS, OUTPUT);
  digitalWrite(SD_CS, HIGH);
  spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);

  if (!SD.begin(SD_CS, spiSD, 10000000, "/sd", 5, false)) {
    Serial.println("SD initialization failed.");
    return;
  }

  String mp3Path;
  if (!findFirstMp3("/", mp3Path)) {
    Serial.println("No .mp3 file found on the SD card.");
    return;
  }

  Serial.print("Playing: ");
  Serial.println(mp3Path);

  audioOutput.SetPinout(I2S_BCLK, I2S_LRC, I2S_DOUT);
  audioOutput.begin();
  if (!audioSource.open(mp3Path.c_str()) || !mp3.begin(&audioSource, &audioOutput)) {
    Serial.println("Could not open or decode the MP3.");
    audioOutput.stop();
  }
}

void loop() {
  if (mp3.isRunning()) {
    if (!mp3.loop()) {
      mp3.stop();
      audioOutput.stop();
      Serial.println("Playback finished.");
    }
  } else {
    delay(1);
  }
}
