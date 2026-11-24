/*
  Local TFT_eSPI setup for the confirmed ST7789V 240x320 display.
  The project-local tft_setup.h selector includes this file; the global
  library configuration is not modified.

  ST7789V is selected in TFT_eSPI with ST7789_DRIVER.
*/
#pragma once

#define ST7789_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320
#define TFT_INVERSION_OFF

// Wiring reported by Justyna as already connected according to the project pinout.
#define TFT_MISO 13
#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_CS   10
#define TFT_DC    9
#define TFT_RST   8

#define LOAD_GLCD
#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  20000000
