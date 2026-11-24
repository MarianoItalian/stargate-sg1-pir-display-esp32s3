/*
  Stargate SG-1 PIR display — V06 CANDIDATE
  Status: V06 has not been compiled, tested on hardware, or uploaded. No .bin was created.

  Playback structure follows the public ESP32-S3 MJPEG player example:
  https://github.com/derdacavga/video-Player
  That example is GPL-3.0. This sketch is an adaptation for this project;
  see the repository license before redistributing it.

  IMPORTANT HARDWARE STATUS:
  - The display controller is confirmed by the owner: ST7789V, 240 x 320.
  - V06 preserves landscape orientation for every screen; logical size is 320 x 240.
  - Justyna confirms that the wiring is already connected according to the
    project's pinout; this sketch uses that mapping.
  - The sketch includes local tft_setup.h to select the project ST7789V settings.
  - GPIO values from the GitHub example are deliberately NOT reused.
*/

#include <Arduino.h>
#include <FS.h>
#include <SPI.h>
#include "tft_setup.h"
#include <SD.h>
#include <TFT_eSPI.h>
#include <JPEGDEC.h>
#include "Audio.h"

// Touch is intentionally unused: no touch pins, driver, or library are defined.
// GPIO mapping is the one Justyna reports already wired from the project pinout.
constexpr uint8_t PIN_TFT_CS   = 10;
constexpr uint8_t PIN_TFT_DC   = 9;
constexpr uint8_t PIN_TFT_RST  = 8;
constexpr uint8_t PIN_SPI_SCK  = 12;
constexpr uint8_t PIN_SPI_MOSI = 11;
constexpr uint8_t PIN_SPI_MISO = 13;
constexpr uint8_t PIN_SD_CS    = 14;
constexpr uint8_t PIN_PIR_OUT  = 21;

// Proposed I2S wiring from the project note; order matches Audio::setPinout().
constexpr uint8_t PIN_I2S_BCLK = 4;
constexpr uint8_t PIN_I2S_LRCK = 5;
constexpr uint8_t PIN_I2S_DOUT = 6;

// Native panel is 240x320; rotation 1 gives a landscape logical area of 320x240.
constexpr uint8_t ROTATION_LANDSCAPE = 1;

constexpr uint32_t SD_CLOCK_HZ = 20000000;
constexpr uint8_t  MJPEG_FPS = 25;                 // matches the GitHub converter
constexpr uint32_t FRAME_INTERVAL_MS = 1000 / MJPEG_FPS;
constexpr size_t   MJPEG_BUFFER_BYTES = 256UL * 1024UL;
constexpr size_t   MJPEG_READ_CHUNK_BYTES = 4UL * 1024UL;
constexpr int      JPEG_MAX_MCUS_PER_CALLBACK = 4;
constexpr size_t   MAX_STILL_JPEG_BYTES = 512UL * 1024UL;
constexpr uint32_t PIR_STARTUP_IGNORE_MS = 30000;
constexpr uint32_t PHOTO_SLIDE_MS = 4118;              // 70 seconds / 17 photos
constexpr uint32_t ACTOR_SLIDE_MS = 12429;             // 261 seconds / 21 actors
constexpr uint32_t AUDIO_SESSION_LIMIT_MS = 30UL * 60UL * 1000UL;
constexpr uint8_t PHOTO_COUNT = 17;
constexpr uint8_t ACTOR_COUNT = 21;

// Files to copy to the SD card, preserving these paths:
//   /INTRO.mjpeg
//   /INTRO.wav
//   /ZDJECIA/PHOTO_MUSIC.wav
//   /ZDJECIA/PHOTO01.jpg ... /ZDJECIA/PHOTO17.jpg
//   /ACTORS/ACTOR_MUSIC.wav
//   /ACTORS/ACTOR01.jpg ... /ACTORS/ACTOR21.jpg (existing actor set)
constexpr char INTRO_VIDEO_PATH[] = "/INTRO.mjpeg";
constexpr char INTRO_AUDIO_PATH[] = "/INTRO.wav";
constexpr char PHOTO_MUSIC_AUDIO_PATH[] = "/ZDJECIA/PHOTO_MUSIC.wav";
constexpr char ACTOR_MUSIC_AUDIO_PATH[] = "/ACTORS/ACTOR_MUSIC.wav";

TFT_eSPI tft;
JPEGDEC jpeg;
Audio audio;

uint8_t *mjpegBuffer = nullptr;
size_t mjpegBytesBuffered = 0;
uint8_t *stillJpegBuffer = nullptr;
size_t stillJpegCapacity = 0;
bool pirArmed = false;

uint8_t *allocateBuffer(size_t bytes) {
  uint8_t *p = nullptr;
  if (psramFound()) p = static_cast<uint8_t *>(ps_malloc(bytes));
  if (p == nullptr) p = static_cast<uint8_t *>(malloc(bytes));
  return p;
}

bool reserveStillBuffer(size_t requiredBytes) {
  if (requiredBytes == 0 || requiredBytes > MAX_STILL_JPEG_BYTES) return false;
  if (stillJpegBuffer != nullptr && stillJpegCapacity >= requiredBytes) return true;

  uint8_t *replacement = allocateBuffer(requiredBytes);
  if (replacement == nullptr) return false;
  free(stillJpegBuffer);
  stillJpegBuffer = replacement;
  stillJpegCapacity = requiredBytes;
  return true;
}

int jpegDraw(JPEGDRAW *block) {
  tft.pushImage(block->x, block->y, block->iWidth, block->iHeight,
                block->pPixels);
  // Service local-file audio after each bounded display transfer.
  audio.loop();
  return 1;
}

bool drawJpegFromMemory(uint8_t *data, size_t length) {
  if (data == nullptr || length == 0 || length > INT32_MAX) return false;
  if (!jpeg.openRAM(data, static_cast<int32_t>(length), jpegDraw)) return false;
  // JPEGDEC resets this limit on each openRAM(); cap each callback for audio servicing.
  jpeg.setMaxOutputSize(JPEG_MAX_MCUS_PER_CALLBACK);

  const int imageWidth = jpeg.getWidth();
  const int imageHeight = jpeg.getHeight();
  if (imageWidth <= 0 || imageHeight <= 0) {
    jpeg.close();
    return false;
  }

  int decodeOptions = 0;
  int scaleDivisor = 1;
  if (imageWidth > tft.width() || imageHeight > tft.height()) {
    if ((imageWidth + 1) / 2 <= tft.width() &&
        (imageHeight + 1) / 2 <= tft.height()) {
      decodeOptions = JPEG_SCALE_HALF;
      scaleDivisor = 2;
    } else if ((imageWidth + 3) / 4 <= tft.width() &&
               (imageHeight + 3) / 4 <= tft.height()) {
      decodeOptions = JPEG_SCALE_QUARTER;
      scaleDivisor = 4;
    } else {
      decodeOptions = JPEG_SCALE_EIGHTH;
      scaleDivisor = 8;
    }
  }

  const int drawWidth = (imageWidth + scaleDivisor - 1) / scaleDivisor;
  const int drawHeight = (imageHeight + scaleDivisor - 1) / scaleDivisor;
  const int x = (tft.width() - drawWidth) / 2;
  const int y = (tft.height() - drawHeight) / 2;
  const bool decoded = (jpeg.decode(x, y, decodeOptions) == 1);
  jpeg.close();
  return decoded;
}

bool showSlideshowFile(const char *path) {
  if (path == nullptr) return false;
  File image = SD.open(path, FILE_READ);
  if (!image) {
    Serial.printf("Missing slideshow image: %s\n", path);
    return false;
  }

  const size_t imageBytes = image.size();
  if (!reserveStillBuffer(imageBytes)) {
    Serial.printf("Slideshow JPEG is empty/too large or memory is low: %s (%u bytes)\n",
                  path, static_cast<unsigned>(imageBytes));
    image.close();
    return false;
  }

  const size_t bytesRead = image.read(stillJpegBuffer, imageBytes);
  image.close();
  if (bytesRead != imageBytes) {
    Serial.printf("Short read for %s\n", path);
    return false;
  }

  tft.fillScreen(TFT_BLACK);
  const bool ok = drawJpegFromMemory(stillJpegBuffer, imageBytes);
  if (!ok) Serial.printf("Slideshow JPEG decode failed: %s\n", path);
  return ok;
}

bool showPhoto(uint8_t photoNumber) {
  if (photoNumber == 0 || photoNumber > PHOTO_COUNT) return false;
  char path[48];
  snprintf(path, sizeof(path), "/ZDJECIA/PHOTO%02u.jpg",
           static_cast<unsigned>(photoNumber));
  return showSlideshowFile(path);
}

bool showActor(uint8_t actorNumber) {
  if (actorNumber == 0 || actorNumber > ACTOR_COUNT) return false;
  char path[48];
  snprintf(path, sizeof(path), "/ACTORS/ACTOR%02u.jpg",
           static_cast<unsigned>(actorNumber));
  return showSlideshowFile(path);
}

// Extract one concatenated JPEG frame (SOI ... EOI) from the converter's
// MJPEG stream. The converter's optional leading FPS byte is ignored safely.
bool findNextMjpegFrame(File &video, size_t &frameStart,
                        size_t &frameEndExclusive, bool serviceAudio) {
  while (true) {
    size_t soi = SIZE_MAX;
    size_t eoi = SIZE_MAX;

    for (size_t i = 0; i + 1 < mjpegBytesBuffered; ++i) {
      if (serviceAudio && (i % MJPEG_READ_CHUNK_BYTES == 0)) audio.loop();
      if (mjpegBuffer[i] == 0xFF && mjpegBuffer[i + 1] == 0xD8) {
        soi = i;
        ++i;
      } else if (soi != SIZE_MAX && mjpegBuffer[i] == 0xFF &&
                 mjpegBuffer[i + 1] == 0xD9) {
        eoi = i + 2;
        break;
      }
    }

    if (soi != SIZE_MAX && eoi != SIZE_MAX) {
      frameStart = soi;
      frameEndExclusive = eoi;
      return true;
    }

    if (mjpegBytesBuffered == MJPEG_BUFFER_BYTES) {
      if (soi != SIZE_MAX) {
        Serial.println("MJPEG frame exceeds the candidate buffer; stopping video.");
        return false;
      }
      // No JPEG start marker: retain a possible first byte of a split marker.
      const bool keepFF = mjpegBuffer[mjpegBytesBuffered - 1] == 0xFF;
      if (keepFF) mjpegBuffer[0] = 0xFF;
      mjpegBytesBuffered = keepFF ? 1 : 0;
    }

    const size_t room = MJPEG_BUFFER_BYTES - mjpegBytesBuffered;
    const size_t readSize = room < MJPEG_READ_CHUNK_BYTES ? room : MJPEG_READ_CHUNK_BYTES;
    if (serviceAudio) audio.loop();
    const size_t received = video.read(mjpegBuffer + mjpegBytesBuffered, readSize);
    if (received == 0) return false;
    mjpegBytesBuffered += received;
  }
}

void consumeMjpegBytes(size_t consumed) {
  if (consumed > mjpegBytesBuffered) consumed = mjpegBytesBuffered;
  const size_t remaining = mjpegBytesBuffered - consumed;
  if (remaining > 0) memmove(mjpegBuffer, mjpegBuffer + consumed, remaining);
  mjpegBytesBuffered = remaining;
}

bool playIntro() {
  File video = SD.open(INTRO_VIDEO_PATH, FILE_READ);
  if (!video) {
    Serial.printf("Cannot open %s\n", INTRO_VIDEO_PATH);
    return false;
  }

  mjpegBytesBuffered = 0;
  tft.fillScreen(TFT_BLACK);

  size_t frameStart = 0;
  size_t frameEnd = 0;
  if (!findNextMjpegFrame(video, frameStart, frameEnd, false)) {
    video.close();
    Serial.println("Intro contains no complete JPEG frame.");
    return false;
  }

  bool audioStarted = false;
  if (SD.exists(INTRO_AUDIO_PATH)) {
    audioStarted = audio.connecttoFS(SD, INTRO_AUDIO_PATH);
    if (!audioStarted) Serial.println("INTRO.wav could not be started; video will continue.");
  } else {
    Serial.println("INTRO.wav not found; video will continue without audio.");
  }

  // Anchor frame timing before rendering frame 1, with the WAV opened first.
  const uint32_t videoStartedAt = millis();
  uint32_t nextFrameAt = videoStartedAt + FRAME_INTERVAL_MS;
  const size_t firstFrameBytes = frameEnd - frameStart;
  if (!drawJpegFromMemory(mjpegBuffer + frameStart, firstFrameBytes)) {
    Serial.println("Could not decode first INTRO JPEG frame.");
    if (audioStarted) audio.stopSong();
    video.close();
    return false;
  }
  consumeMjpegBytes(frameEnd);

  uint32_t frameCount = 1;
  uint32_t droppedFrameCount = 0;

  while (true) {
    if (!findNextMjpegFrame(video, frameStart, frameEnd, audioStarted)) break;

    while (static_cast<int32_t>(millis() - nextFrameAt) < 0) {
      if (audioStarted) audio.loop();
      delay(1);
    }

    bool frameAvailable = true;
    while (static_cast<int32_t>(millis() - nextFrameAt) >=
           static_cast<int32_t>(FRAME_INTERVAL_MS)) {
      // The presentation slot has passed; discard this frame instead of displaying it late.
      consumeMjpegBytes(frameEnd);
      ++droppedFrameCount;
      nextFrameAt += FRAME_INTERVAL_MS;
      if (!findNextMjpegFrame(video, frameStart, frameEnd, audioStarted)) {
        frameAvailable = false;
        break;
      }
    }
    if (!frameAvailable) break;

    const size_t frameBytes = frameEnd - frameStart;
    if (!drawJpegFromMemory(mjpegBuffer + frameStart, frameBytes)) {
      Serial.printf("Could not decode MJPEG frame %lu\n",
                    static_cast<unsigned long>(frameCount + droppedFrameCount + 1));
      break;
    }

    consumeMjpegBytes(frameEnd);
    ++frameCount;
    nextFrameAt += FRAME_INTERVAL_MS;
  }

  video.close();
  Serial.printf("Intro ended after %lu displayed frames; skipped %lu late frames.\n",
                static_cast<unsigned long>(frameCount),
                static_cast<unsigned long>(droppedFrameCount));

  // If the WAV is a little longer than the video, keep its final frame visible
  // until the audio ends; source durations are expected to match.
  if (audioStarted && frameCount > 0) {
    const uint32_t waitStarted = millis();
    while (audio.isRunning() && millis() - waitStarted < AUDIO_SESSION_LIMIT_MS) {
      audio.loop();
      delay(1);
    }
    audio.stopSong();
  } else if (audioStarted) {
    audio.stopSong();
  }
  return frameCount > 0;
}

bool playImageSetWithMusic(const char *musicPath, uint8_t imageCount,
                           uint32_t imageIntervalMs,
                           bool (*showImage)(uint8_t)) {
  if (musicPath == nullptr || imageCount == 0 || imageIntervalMs == 0 ||
      showImage == nullptr) return false;
  if (!SD.exists(musicPath)) {
    Serial.printf("Slideshow music not found: %s\n", musicPath);
    return false;
  }

  tft.fillScreen(TFT_BLACK);

  if (!audio.connecttoFS(SD, musicPath)) {
    Serial.printf("Slideshow music could not be started: %s\n", musicPath);
    return false;
  }

  uint8_t imageNumber = 1;
  uint8_t imagesShown = 1;
  showImage(imageNumber);
  uint32_t lastSlideAt = millis();
  const uint32_t musicStartedAt = millis();

  while (audio.isRunning() && millis() - musicStartedAt < AUDIO_SESSION_LIMIT_MS) {
    audio.loop();
    if (imagesShown < imageCount && millis() - lastSlideAt >= imageIntervalMs) {
      ++imageNumber;
      showImage(imageNumber);
      ++imagesShown;
      lastSlideAt = millis();
    }
    delay(1);
  }

  audio.stopSong();
  return true;
}

bool playPhotoSlideshowWithMusic() {
  return playImageSetWithMusic(PHOTO_MUSIC_AUDIO_PATH, PHOTO_COUNT,
                               PHOTO_SLIDE_MS, showPhoto);
}

bool playActorSlideshowWithMusic() {
  return playImageSetWithMusic(ACTOR_MUSIC_AUDIO_PATH, ACTOR_COUNT,
                               ACTOR_SLIDE_MS, showActor);
}

void showStandby() {
  tft.fillScreen(TFT_BLACK);
  Serial.println("Standby: waiting for PIR.");
}

void runTriggeredSequence() {
  Serial.println("PIR trigger: starting Stargate sequence.");
  playIntro();
  playPhotoSlideshowWithMusic();
  playActorSlideshowWithMusic();
  showStandby();
}

void showStartupError(const char *message) {
  tft.fillScreen(TFT_RED);
  tft.setTextColor(TFT_WHITE, TFT_RED);
  tft.setTextSize(2);
  tft.setCursor(8, 12);
  tft.println(message);
  Serial.println(message);
}

void setup() {
  Serial.begin(115200);
  delay(100);
  pinMode(PIN_PIR_OUT, INPUT);

  tft.init();
  tft.setSwapBytes(true);
  tft.setRotation(ROTATION_LANDSCAPE);
  tft.fillScreen(TFT_BLACK);

  // The SD card and TFT share SPI; these pins match the reported wiring.
  // The ST7789V TFT_eSPI setup reference uses the same TFT GPIO assignments.
  SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, PIN_SD_CS);
  if (!SD.begin(PIN_SD_CS, SPI, SD_CLOCK_HZ)) {
    showStartupError("SD card init failed");
    while (true) delay(1000);
  }

  mjpegBuffer = allocateBuffer(MJPEG_BUFFER_BYTES);
  if (mjpegBuffer == nullptr) {
    showStartupError("MJPEG buffer allocation failed");
    while (true) delay(1000);
  }

  audio.setPinout(PIN_I2S_BCLK, PIN_I2S_LRCK, PIN_I2S_DOUT);
  audio.setVolume(15); // provisional level from the example; adjust after listening

  showStandby();
  Serial.printf("TFT reports %d x %d pixels.\n", tft.width(), tft.height());
  Serial.println("PIR startup warm-up: 30 seconds; first stable LOW arms the trigger.");
}

void loop() {
  if (millis() < PIR_STARTUP_IGNORE_MS) return;

  const bool pirHigh = (digitalRead(PIN_PIR_OUT) == HIGH);
  if (!pirArmed) {
    if (!pirHigh) pirArmed = true;
    return;
  }

  if (pirHigh) {
    // Require the sensor to return LOW before accepting another trigger.
    pirArmed = false;
    runTriggeredSequence();
  }
}
