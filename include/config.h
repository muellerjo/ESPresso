

#ifndef CONFIG_H
#define CONFIG_H

// SD Card Pins (VSPI) - externes Modul
#define SD_CS         5
#define SD_MOSI      23
#define SD_MISO      19
#define SD_SCK       18

// I2S Audio Pins
#define I2S_DOUT     25
#define I2S_BCLK     26
#define I2S_LRC      27

// I2C Display
#define DISPLAY_SDA  16
#define DISPLAY_SCL  17

// RFID Pins (HSPI)
#define RFID_CS      15   // RC522 "SDA" Pin
#define RFID_RST      4
#define RFID_MOSI    13
#define RFID_MISO    12
#define RFID_SCK     14
// IRQ nicht genutzt

// Buttons
#define BTN_PLAY_PAUSE  33
#define BTN_NEXT        32
#define BTN_PREV        35

// Battery (LOLIN intern)
#define BATTERY_PIN     34
#define VOLTAGE_DIVIDER 2.0  // LOLIN hat 100k/100k Teiler

// Li-Ion / LiPo Spannungsgrenzen
#define BATTERY_FULL    4.2
#define BATTERY_EMPTY   3.0

#endif