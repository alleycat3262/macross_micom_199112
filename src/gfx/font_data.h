#ifndef SRC_GFX_FONT_DATA_H_
#define SRC_GFX_FONT_DATA_H_

#include <cstdint>

constexpr int ASCII_FIRST = 0x20;
constexpr int ASCII_COUNT = 95;
constexpr int HANGUL_COUNT = 2350;

struct HangulGlyph
{
	uint16_t code;
	uint16_t rows[16];
};

extern const uint8_t ASCII_GLYPHS[ASCII_COUNT][16];

// Sorted by code point
extern const HangulGlyph HANGUL_GLYPHS[HANGUL_COUNT];

#endif // SRC_GFX_FONT_DATA_H_
