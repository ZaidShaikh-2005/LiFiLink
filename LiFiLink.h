#pragma once

#include <Arduino.h>
#include <SPI.h>
#include <U8g2lib.h>

namespace lifi {
constexpr size_t width = 128;
constexpr size_t height = 64;
constexpr size_t columns = width / 6;  // U8g2 6x10 font
constexpr size_t textLimit = columns * (height / 10);
constexpr size_t imageBytes = width * height / 8;

#ifdef IMAGE_MODE
constexpr uint32_t bitUs = 50000;
constexpr size_t chunkBytes = 8;
constexpr size_t payloadBytes = imageBytes;
#else
constexpr uint32_t bitUs = 100000;
constexpr size_t chunkBytes = 1;
constexpr size_t payloadBytes = textLimit;
#endif

// Measure from the start edge, so ADC and GPIO work don't accumulate as drift.
// Unsigned subtraction also works if micros() wraps during the frame.
inline void waitFrom(uint32_t start, uint32_t offset) {
  while (uint32_t(micros() - start) < offset) {
    delay(1);
  }
}

inline void displayPayload(U8G2 &screen, const uint8_t *data, size_t count) {
  screen.clearBuffer();
#ifdef IMAGE_MODE
  if (count == imageBytes) screen.drawXBMP(0, 0, width, height, data);
#else
  screen.setFont(u8g2_font_6x10_tr);
  for (size_t i = 0; i < count; ++i) {
    screen.drawGlyph(6 * (i % columns), 9 + 10 * (i / columns), data[i]);
  }
#endif
  screen.sendBuffer();
}
}  // namespace lifi
