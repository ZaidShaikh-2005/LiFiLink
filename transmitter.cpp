// LiFiLink transmitter | ESP32 + SH1106 OLED
#include "LiFiLink.h"

using namespace lifi;
constexpr int startBit = 13;
constexpr int dataBits = 14;
U8G2_SH1106_128X64_NONAME_F_4W_HW_SPI oled(U8G2_R0, 5, 4, 16);

uint8_t payload[payloadBytes];
size_t received = 0;
bool invalid = false;

void setup() {
  pinMode(startBit, OUTPUT);
  pinMode(dataBits, OUTPUT);
  digitalWrite(startBit, LOW);
  digitalWrite(dataBits, LOW);
  Serial.begin(9600);
  oled.begin();
#ifdef IMAGE_MODE
  Serial.println("Send 8192 binary digits followed by LF.");
#else
  Serial.println("Send up to 126 printable ASCII characters followed by LF.");
#endif
}

// One start pulse precedes each character or 64-bit image chunk.
void transmitChunk(const uint8_t *chunk) {
  const uint32_t start = micros();
  digitalWrite(startBit, HIGH);
  waitFrom(start, bitUs);
  digitalWrite(startBit, LOW);

  uint32_t end = bitUs;
  for (size_t i = 0; i < chunkBytes; ++i) {
    for (int shift = 7; shift >= 0; --shift) {
      digitalWrite(dataBits, bitRead(chunk[i], shift) ? HIGH : LOW);
      end += bitUs;
      waitFrom(start, end);
    }
  }
  digitalWrite(dataBits, LOW);
}

// Pack the image as it arrives instead of storing 8192 ASCII digits.
void appendInput(int c) {
#ifdef IMAGE_MODE
  if (received >= imageBytes * 8 || (c != '0' && c != '1')) {
    invalid = true;
    return;
  }
  uint8_t &value = payload[received / 8];
  if (received % 8 == 0) value = 0;
  value = (value << 1) | (c - '0');
#else
  if (received >= textLimit || c < 32 || c > 126) {
    invalid = true;
    return;
  }
  payload[received] = uint8_t(c);
#endif
  ++received;
}

void loop() {
  if (!Serial.available()) return;
  const int c = Serial.read();
  if (c == '\r') return;
  if (c != '\n') {
    appendInput(c);
    return;
  }

#ifdef IMAGE_MODE
  if (received != imageBytes * 8) invalid = true;
  const size_t count = imageBytes;
#else
  const size_t count = received;
#endif
  if (invalid || !received) {
    Serial.println("Invalid input. Send a new line.");
  } else {
    displayPayload(oled, payload, count);
    Serial.println("Transmitting...");
    for (size_t i = 0; i < count; i += chunkBytes) {
      transmitChunk(payload + i);
    }
    delay(500);  // Let the receiver identify the end of a text line and refresh.
    Serial.println("Transmission complete");
  }
  received = 0;
  invalid = false;
}
