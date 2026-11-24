# Stargate SG-1 PIR Display (ESP32-S3)

An unofficial, motion-triggered Stargate SG-1 fan display for an ESP32-S3, a 240 × 320 ST7789V TFT, a microSD card, a PIR sensor, and an I²S audio amplifier. The display stays in a fixed landscape orientation (320 × 240 logical pixels); touch is not used.

> **Firmware status — V06 candidate.** This sketch has not been compiled, tested on hardware, or uploaded. No firmware `.bin` is included. Treat it as an unverified work in progress, not as a ready-to-flash release.

This is an unofficial fan project and is not affiliated with or endorsed by the Stargate rights holders.

## Opis projektu (PL)

Nieoficjalny projekt fanowski inspirowany Stargate SG-1. ESP32-S3, poziomy ekran ST7789V i czujnik PIR uruchamiają intro MJPEG z zsynchronizowanym dźwiękiem, a następnie osobne pokazy zdjęć i aktorów z własnymi ścieżkami audio. Repozytorium zawiera firmware Arduino i dokumentację połączeń.

## Project description (EN)

An unofficial Stargate SG-1 fan project built around an ESP32-S3 and a landscape ST7789V display. A PIR sensor starts an MJPEG intro with synchronized audio, followed by separate photo and cast slideshows with their own soundtracks. This repository contains the Arduino firmware and wiring documentation.

## What it does

After a 30-second PIR warm-up, the firmware waits for the sensor to return LOW before arming. A subsequent HIGH starts the sequence:

1. Play `INTRO.mjpeg` with `INTRO.wav`.
2. Show 17 photos with `ZDJECIA/PHOTO_MUSIC.wav` (about 4.118 seconds per photo, based on the candidate's 70-second track).
3. Show 21 actor images with `ACTORS/ACTOR_MUSIC.wav` (about 12.429 seconds per image, based on the candidate's 261-second track).
4. Return to PIR standby after the audio sessions end.

The exact display, audio and timing behaviour has not been confirmed on the target hardware.

## Hardware and pin map

The target display controller is ST7789V, 240 × 320; V06 sets a fixed landscape rotation, giving a logical 320 × 240 canvas. The touch controller is intentionally unused. The GPIO assignments are documented in [the V06 pin map](docs/Pinout.md). The sketch records the owner's confirmation that the project wiring uses this mapping; the hardware has not been independently inspected as part of preparing this repository.

Do not copy GPIO numbers from the upstream video-player example: this project has its own wiring.

## Firmware files

Open `firmware/Stargate_SG1_PIR_Display_ESP32S3_V06/Stargate_SG1_PIR_Display_ESP32S3_V06.ino` in the Arduino IDE. The sketch folder and `.ino` filename match, as expected by the IDE. Its local `tft_setup.h` selects the project's ST7789V settings without requiring edits to the global TFT_eSPI `User_Setup.h`.

The code uses the Arduino-ESP32 framework and these libraries (versions recorded in the candidate notes):

- TFT_eSPI 2.5.43
- JPEGDEC
- ESP32-audioI2S 4.0.1

The exact ESP32 board-package version and board profile are not recorded. This candidate has not been compiled, so compatibility and build instructions remain to be verified.

## microSD card layout

The firmware expects these paths on the card:

```text
/
├── INTRO.mjpeg
├── INTRO.wav
├── ZDJECIA/
│   ├── PHOTO_MUSIC.wav
│   ├── PHOTO01.jpg … PHOTO17.jpg
└── ACTORS/
    ├── ACTOR_MUSIC.wav
    ├── ACTOR01.jpg … ACTOR21.jpg
```

The staging copy keeps the supplied local media under `zdjecia i dzwiek/`, with `ACTORS/` and `ZDJECIA/` subfolders. Copy the *contents* into the corresponding card paths when preparing a card; the repository does not include a generated firmware image.

## Public-repository and media note

The `.gitignore` deliberately excludes `zdjecia i dzwiek/` and `Moduly/` from the current Git candidate. They remain in this local review copy for completeness, but the show footage, soundtrack/music, cast images, and hardware-reference images have not been rights-cleared for public redistribution. Review rights and permissions before publishing any of them; replace them with material you are entitled to redistribute if necessary. The public source candidate therefore does not contain the media required for playback.

## Candidate notes and known limitations

See [the V06 candidate notes](docs/V06-candidate-notes.md) for the changes from the prior candidate and the unresolved display offset, colour, audio crackle and A/V synchronisation questions. These are explicitly unverified; the firmware changes are not a claim that those issues are fixed.

## Attribution and license

The playback structure is adapted from [derdacavga/video-Player](https://github.com/derdacavga/video-Player), which is GPL-3.0 licensed. See [LICENSE](LICENSE) for the full license text and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for attribution. The GPL license for firmware code does **not** grant rights to the Stargate footage, music, actor images, or other media kept locally.
