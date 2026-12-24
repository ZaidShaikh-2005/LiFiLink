// LiFiLink receiver | ESP32 + ST7920 graphic LCD
#include "LiFiLink.h"

using namespace lifi;
constexpr int startPin = 2;  // Input only in this circuit. Never drive the sensor.
constexpr int dataPin = 35;
constexpr int startThreshold = 50;
#ifdef IMAGE_MODE
constexpr int dataThreshold = 104;
#else
constexpr int dataThreshold = 560;
#endif
U8G2_ST7920_128X64_F_SW_SPI lcd(U8G2_R0, 18, 16, 23, U8X8_PIN_NONE);

uint8_t payload[payloadBytes];
size_t received = 0;
uint32_t lastSample = 0;
bool armed = false;

void setup() {
  Serial.begin(9600);
  pinMode(startPin, INPUT);
  pinMode(dataPin, INPUT);
  lcd.begin();
  lcd.clearBuffer();
  lcd.setFont(u8g2_font_6x10_tr);
  lcd.drawStr(0, 12, "Awaiting data...");
  lcd.sendBuffer();
  Serial.println("Ready. Send ? when idle to read both sensors.");
}

void receiveChunk(uint32_t start) {
  // Skip the start slot and sample near the centre of every data bit.
  uint32_t sample = bitUs + bitUs / 2;
  for (size_t i = 0; i < chunkBytes; ++i) {
    uint8_t value = 0;
    for (int bitIndex = 0; bitIndex < 8; ++bitIndex) {
      waitFrom(start, sample);
      value = (value << 1) | (analogRead(dataPin) > dataThreshold);
      sample += bitUs;
    }
    payload[received++] = value;
  }
  lastSample = micros();
}

void finishMessage() {
  displayPayload(lcd, payload, received);
#ifdef IMAGE_MODE
  Serial.println("Image displayed");
#else
  Serial.write(payload, received);
  Serial.println();
#endif
  received = 0;
}

void loop() {
  if (received && uint32_t(micros() - lastSample) > 2 * bitUs) {
#ifdef IMAGE_MODE
    received = 0;
    Serial.println("Incomplete image. Restart the transfer.");
#else
    finishMessage();
#endif
  }

  const int sync = analogRead(startPin);
  if (sync <= startThreshold) {
    armed = true;
  } else if (armed) {
    armed = false;
    receiveChunk(micros());
    if (received == payloadBytes) finishMessage();
    return;
  }

  if (!received && Serial.available() && Serial.read() == '?') {
    Serial.print("Start = ");
    Serial.print(sync);
    Serial.print("  Data = ");
    Serial.println(analogRead(dataPin));
  }
  delay(1);
}
