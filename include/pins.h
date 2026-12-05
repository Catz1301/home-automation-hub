#pragma once

// Display screen - Uses ST7796(S)
#define TFT_CS 26 // output - chip select
#define TFT_DC 25 // output - data/command
#define TFT_RST 27 // output - RST can be set to -1 if you tie it to

// Touch screen - Uses XPT2046 controller
#define TC_SCK 13 // output - touch controller [tc] sck
#define TC_MOSI 5 // output - esp out tc in
#define TC_MISO 12 // input - move to 34
#define TC_CS 33 // output - tc chip select
#define TC_IRQ 32 // input? - move to 35

// SD Card Reader - Uses ?
/* #define SD_CS // output - sd chip select
#define SD_MOSI // output - esp SPI out SD SPI in
#define SD_MISO // input - move to 36(?)
#define SD_SCK // output - SD SPI clock */

// reserved for future use <3
// #define
// #define
// #define
// #define

