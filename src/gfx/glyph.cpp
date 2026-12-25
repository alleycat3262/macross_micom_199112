#include "gfx/glyph.h"

#include <algorithm>

#include "gfx/font_data.h"

/**
 * @brief Decode one UTF-8 character.
 * @param text Valid UTF-8 text.
 * @param pos Read position; moved past the character.
 * @return Code point.
 */
uint32_t NextCodePoint(const std::string& text, size_t* pos)
{
	unsigned char lead = static_cast<unsigned char>(text[(*pos)++]);
	int extra = lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : 0;
	uint32_t code = extra == 0 ? lead : lead & (0x3F >> extra);
	while (extra > 0 && *pos < text.size())
	{
		code = (code << 6) |
			(static_cast<unsigned char>(text[(*pos)++]) & 0x3F);
		extra--;
	}
	return code;
}

/**
 * @brief Look up a character in the built-in font.
 * @param code Code point.
 * @return Glyph; a question mark if the font does not have it.
 */
Glyph FindGlyph(uint32_t code)
{
	const HangulGlyph* end = HANGUL_GLYPHS + HANGUL_COUNT;
	const HangulGlyph* found = std::lower_bound(HANGUL_GLYPHS, end, code,
		[](const HangulGlyph& glyph, uint32_t value) {
			return glyph.code < value;
		});
	Glyph result = {16, {}};
	if (found != end && found->code == code)
	{
		std::copy_n(found->rows, GLYPH_HEIGHT, result.rows.begin());
		return result;
	}
	if (code < ASCII_FIRST || code >= ASCII_FIRST + ASCII_COUNT)
		code = '?';
	result.width = 8;
	std::copy_n(ASCII_GLYPHS[code - ASCII_FIRST], GLYPH_HEIGHT,
		result.rows.begin());
	return result;
}
