#ifndef CONFIG_H
#define CONFIG_H

// SD Card Pins (VSPI)
#define SD_CS         5
#define SD_MOSI      23
#define SD_MISO      19
#define SD_SCK       18

// I2S Audio Pins
#define I2S_DOUT     25
#define I2S_BCLK     26
#define I2S_LRC      27

// RFID Pins (shared VSPI, different CS)
#define RFID_CS      15
#define RFID_RST      4

// Battery
#define BATTERY_PIN     34
#define VOLTAGE_DIVIDER 2.0
#define BATTERY_FULL    4.2
#define BATTERY_EMPTY   3.0

// Timing
#define RFID_CHECK_INTERVAL 250  // ms between RFID checks
#define SPI_SWITCH_DELAY    5    // ms delay when switching SPI devices

#endif