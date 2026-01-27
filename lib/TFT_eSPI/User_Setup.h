// T-QT Pro (ESP32-S3) with GC9A01 128x128 display
// LilyGo T-QT Pro configuration

#define USER_SETUP_ID 211
#define USER_SETUP_INFO "T-QT-Pro"

// Display driver
#define GC9A01_DRIVER

// Display size
#define TFT_WIDTH  128
#define TFT_HEIGHT 128

// Backlight control (active LOW on T-QT Pro)
#define TFT_BL     10
#define TFT_BACKLIGHT_ON 0

// SPI pins for ESP32-S3 T-QT Pro
#define TFT_MISO   -1   // Not connected
#define TFT_MOSI   2
#define TFT_SCLK   3
#define TFT_CS     5
#define TFT_DC     6
#define TFT_RST    1

// Fonts
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF

#define SMOOTH_FONT

// SPI frequency
#define SPI_FREQUENCY       40000000
#define SPI_READ_FREQUENCY  20000000
#define SPI_TOUCH_FREQUENCY 2500000
