/*
  Project-local TFT_eSPI setup for the confirmed ST7789V display.
  Override the ESP32-S3 SPI register-base mapping before TFT_eSPI selects
  its processor-specific macros; this does not modify the global library.
*/
#pragma once
#include <soc/spi_reg.h>
#undef REG_SPI_BASE
#define REG_SPI_BASE(i) (((i) > 1) ? DR_REG_SPI3_BASE : DR_REG_SPI2_BASE)
#include "TFT_eSPI_User_Setup_ST7789V.h"