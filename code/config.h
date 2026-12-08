// PINS AND SETTINGS, MATCHING doc/schematic.svg.
// SCK AND MOSI ARE FIXED TO THE HARDWARE SPI: UNO/NANO D13/D11, PRO MICRO 15/16.
#pragma once
#include <Arduino.h>

constexpr uint8_t  PIN_CS  = 10;          // VFD PIN 10, LOW = SELECTED
constexpr uint8_t  PIN_RST = 9;           // VFD PIN 9, LOW = RESET

constexpr uint8_t  VFD_DIGITS     = 12;
constexpr uint8_t  VFD_BRIGHTNESS = 8;    // 0..15
constexpr uint32_t VFD_SPI_CLOCK  = 2000000;   // DATASHEET: 2 MHz MAXIMUM

constexpr uint32_t SERIAL_BAUD = 115200;
