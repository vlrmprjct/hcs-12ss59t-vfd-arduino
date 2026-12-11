// TEST PROGRAM FOR THE SAMSUNG HCS-12SS59T ON AN ARDUINO UNO / NANO OR PRO MICRO (5 V).
// LOOP SEQUENCE: ALL SEGMENTS ON, WELCOME, CHARACTER SET, SEGMENT MAP, BRIGHTNESS, SCROLLING TEXT, UPTIME.
// THE SERIAL MONITOR (115200) SHOWS THE CURRENT STEP.

#include <SPI.h>
#include "config.h"

// COMMANDS PER DATASHEET, THE LOWER 4 BITS ARE THE ARGUMENT
constexpr uint8_t CMD_DCRAM  = 0x10;   // WRITE CHARACTERS STARTING AT ADDRESS
constexpr uint8_t CMD_CGRAM  = 0x20;   // WRITE CUSTOM GLYPHS, CHARACTER CODES 0..15
constexpr uint8_t CMD_DUTY   = 0x50;   // BRIGHTNESS 0..15
constexpr uint8_t CMD_DIGITS = 0x60;   // NUMBER OF DIGITS
constexpr uint8_t CMD_LIGHTS = 0x70;   // 0 NORMAL, 1 ALL OFF, 2 ALL ON
constexpr uint8_t LIGHTS_NORMAL = 0, LIGHTS_ON = 2;

const SPISettings VFD_SPI(VFD_SPI_CLOCK, LSBFIRST, SPI_MODE3);

// ---------- DRIVER ----------

void vfdBegin() {
    SPI.beginTransaction(VFD_SPI);
    digitalWrite(PIN_CS, LOW);
    delayMicroseconds(1);                  // tCSS
}

void vfdByte(uint8_t b) {
    SPI.transfer(b);
    delayMicroseconds(8);                  // tDOFF: PAUSE AFTER EACH BYTE
}

void vfdEnd() {
    delayMicroseconds(8);                  // TOGETHER WITH tDOFF THE 16 µs tCSH
    digitalWrite(PIN_CS, HIGH);
    SPI.endTransaction();
}

void vfdCommand(uint8_t cmd, uint8_t arg) {
    vfdBegin();
    vfdByte(cmd | arg);
    vfdEnd();
}

// ASCII -> CHARACTER CODE (TABLE IN DATASHEET P. 16): '@'..'_' FROM 16, ' '..'?' FROM 48.
// LOWERCASE BECOMES UPPERCASE, EVERYTHING ELSE BECOMES '?'.
uint8_t charCode(char c) {
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    if (c >= '@' && c <= '_') return c - 48;
    if (c >= ' ' && c <= '?') return c + 16;
    return '?' + 16;
}

// WRITES ALL 12 DIGITS, SHORTER TEXT IS PADDED WITH SPACES.
// ADDRESS 0 IS THE RIGHTMOST DIGIT, SO THE TEXT IS SENT FROM THE END.
void vfdPrint(const char* text) {
    const size_t len = strlen(text);
    vfdBegin();
    vfdByte(CMD_DCRAM | 0);
    for (int i = VFD_DIGITS - 1; i >= 0; i--) vfdByte(charCode(i < (int)len ? text[i] : ' '));
    vfdEnd();
}

// WRITES RAW CHARACTER CODES, codes[0] IS THE LEFTMOST DIGIT. CODES 0..15 SHOW THE CUSTOM GLYPHS.
void vfdWriteCodes(const uint8_t* codes) {
    vfdBegin();
    vfdByte(CMD_DCRAM | 0);
    for (int i = VFD_DIGITS - 1; i >= 0; i--) vfdByte(codes[i]);
    vfdEnd();
}

// DEFINES CUSTOM GLYPH 0..15, ONE BIT PER SEGMENT. ASSUMED FORMAT: 2 BYTES, LOW BYTE FIRST.
void vfdGlyph(uint8_t slot, uint16_t segments) {
    vfdBegin();
    vfdByte(CMD_CGRAM | slot);
    vfdByte(segments & 0xFF);
    vfdByte(segments >> 8);
    vfdEnd();
}

// CENTERING BY HAND: AVR-LIBC PRINTF DOES NOT SUPPORT "%*s" AND RETURNS AN EMPTY STRING.
void vfdPrintCentered(const char* text) {
    char line[VFD_DIGITS + 1];
    size_t len = strlen(text);
    if (len > VFD_DIGITS) len = VFD_DIGITS;
    memset(line, ' ', VFD_DIGITS);
    memcpy(line + (VFD_DIGITS - len) / 2, text, len);
    line[VFD_DIGITS] = '\0';
    vfdPrint(line);
}

void vfdInit() {
    pinMode(PIN_CS, OUTPUT);
    pinMode(PIN_RST, OUTPUT);
    digitalWrite(PIN_CS, HIGH);
    digitalWrite(PIN_RST, LOW);            // RESET: BRIEFLY LOW, THEN HIGH
    delay(1);
    digitalWrite(PIN_RST, HIGH);
    delay(1);
    SPI.begin();
    vfdCommand(CMD_DIGITS, VFD_DIGITS);    // AFTER RESET 16 DIGITS ARE SET
    vfdCommand(CMD_DUTY, VFD_BRIGHTNESS);
    vfdCommand(CMD_LIGHTS, LIGHTS_NORMAL);
}

// ---------- TEST STEPS ----------

void step(const char* name) {
    Serial.print(F("Test: "));
    Serial.println(name);
}

void testAllSegments() {
    step("all segments on");
    vfdCommand(CMD_LIGHTS, LIGHTS_ON);
    delay(2000);
    vfdCommand(CMD_LIGHTS, LIGHTS_NORMAL);
}

void testWelcome() {
    step("welcome");
    vfdPrintCentered("HCS-12SS59T");
    delay(2000);
    vfdPrintCentered("HELLO WORLD!");
    delay(2000);
}

void testCharset() {                       // ALL 64 CHARACTERS, 12 PER PAGE
    step("character set");
    char line[VFD_DIGITS + 1] = {};
    for (char first = ' '; first <= '_'; first += VFD_DIGITS) {
        for (uint8_t i = 0; i < VFD_DIGITS; i++) line[i] = first + i <= '_' ? first + i : ' ';
        vfdPrint(line);
        delay(1500);
    }
}

// LIGHTS ONE SEGMENT BIT AT A TIME: LEFT 4 DIGITS SHOW THE GLYPH, RIGHT SIDE THE BIT NUMBER.
// NOTE WHICH SEGMENT LIGHTS FOR EACH BIT; THIS IS THE MAP FOR CUSTOM GLYPHS.
void testSegmentMap() {
    step("segment map");
    char text[VFD_DIGITS + 1];
    uint8_t codes[VFD_DIGITS];
    for (uint8_t bit = 0; bit < 16; bit++) {
        vfdGlyph(0, 1u << bit);
        snprintf(text, sizeof text, "     BIT %2u ", bit);   // EXACTLY 12 CHARACTERS
        for (uint8_t i = 0; i < VFD_DIGITS; i++) codes[i] = i < 4 ? 0 : charCode(text[i]);
        vfdWriteCodes(codes);
        Serial.print(F("  bit "));
        Serial.println(bit);
        delay(2000);
    }
}

void testBrightness() {
    step("brightness");
    char line[VFD_DIGITS + 1];
    for (uint8_t duty = 0; duty <= 15; duty++) {
        snprintf(line, sizeof line, "BRIGHT %2u", duty);
        vfdPrintCentered(line);
        vfdCommand(CMD_DUTY, duty);
        delay(300);
    }
    vfdCommand(CMD_DUTY, VFD_BRIGHTNESS);
}

void testScroll(const char* text) {        // TEXT SCROLLS FROM RIGHT TO LEFT
    step("scrolling text");
    char line[VFD_DIGITS + 1] = {};
    const int len = strlen(text);
    for (int pos = -VFD_DIGITS; pos <= len; pos++) {
        for (int i = 0; i < VFD_DIGITS; i++) {
            const int k = pos + i;
            line[i] = k >= 0 && k < len ? text[k] : ' ';
        }
        vfdPrint(line);
        delay(200);
    }
}

void testUptime() {
    step("uptime");
    char line[VFD_DIGITS + 1];
    for (uint8_t n = 0; n < 5; n++) {
        const uint32_t s = millis() / 1000;
        snprintf(line, sizeof line, "UP  %02lu:%02lu:%02lu", s / 3600 % 100, s / 60 % 60, s % 60);
        vfdPrint(line);
        delay(1000);
    }
}

// ---------- ARDUINO ----------

void setup() {
    Serial.begin(SERIAL_BAUD);
    vfdInit();
    Serial.println(F("VFD test ready"));
}

void loop() {
    testAllSegments();
    testWelcome();
    testCharset();
    testSegmentMap();
    testBrightness();
    testScroll("SAMSUNG HCS-12SS59T VFD TEST - 12 DIGITS, 16 SEGMENTS");
    testUptime();
}
