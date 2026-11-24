# V06 candidate notes

**Status:** V06 has not been compiled, tested on hardware, or uploaded. No `.bin` was created. V06 is a separate candidate based on the prior active V05; earlier project versions were not changed.

## Changes recorded for V06

- Keeps the project-local ST7789V configuration with `TFT_INVERSION_OFF`, the native 240 × 320 panel, and one fixed landscape orientation (logical 320 × 240). No X/Y correction offset or rotation switching was added. The project includes its own `tft_setup.h`; the documented TFT_eSPI version is 2.5.43.
- Limits JPEGDEC output to at most four MCUs per display callback and calls `audio.loop()` after each bounded TFT transfer. This is intended to service local audio more frequently during image drawing; it does not prove that all crackling is resolved. The documented ESP32-audioI2S version is 4.0.1.
- Opens `INTRO.wav` before drawing the first video frame and anchors the 25 FPS frame schedule immediately before decoding that frame. This removes the specific extra start delay caused by drawing frame 1 before opening the WAV in the earlier candidate; it does not establish exact A/V synchronisation.
- Keeps the sequence and separate tracks: `INTRO.mjpeg` + `INTRO.wav`, 17 `ZDJECIA` photos + `PHOTO_MUSIC.wav`, then 21 `ACTORS` images + `ACTOR_MUSIC.wav`.

## Still unverified

- **Horizontal positioning:** the code centres decoded images in the logical TFT area and applies no arbitrary X offset. Whether a particular module or media frame appears shifted has not been measured on the target hardware.
- **Colour inversion:** V06 selects `TFT_INVERSION_OFF` / `INVOFF`, but the result on the actual panel has not been confirmed.
- **Intro audio crackle:** more frequent `audio.loop()` calls are a targeted attempt to reduce service gaps, not proof that crackling is gone or that its cause is known.
- **A/V synchronisation:** the local staging copy contains the intro media, but no on-device playback or frame/audio timing test was performed. Exact synchronisation remains unconfirmed.

V06 remains an unverified candidate; reliable “out of the box” operation is not claimed.