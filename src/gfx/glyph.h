#ifndef SRC_GFX_GLYPH_H_
#define SRC_GFX_GLYPH_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

constexpr int GLYPH_HEIGHT = 16;

struct Glyph
{
	int width;      // 8 for ASCII, 16 for Hangul
	std::array<uint16_t, GLYPH_HEIGHT> rows;    // Leftmost pixel on top
};

uint32_t NextCodePoint(const std::string& text, size_t* pos);
Glyph FindGlyph(uint32_t code);

#endif // SRC_GFX_GLYPH_H_
