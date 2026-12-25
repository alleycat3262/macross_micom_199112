#include "gfx/canvas.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

#include "gfx/font_data.h"

namespace
{

constexpr int CELL_WIDTH = 8;
constexpr int CELL_HEIGHT = 16;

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
 * @brief Look up a Hangul glyph.
 * @param code Code point.
 * @return Glyph, or nullptr if the font does not have it.
 */
const HangulGlyph* FindHangul(uint32_t code)
{
	const HangulGlyph* end = HANGUL_GLYPHS + HANGUL_COUNT;
	const HangulGlyph* found = std::lower_bound(HANGUL_GLYPHS, end, code,
		[](const HangulGlyph& glyph, uint32_t value) {
			return glyph.code < value;
		});
	return found != end && found->code == code ? found : nullptr;
}

/**
 * @brief Read an unsigned number from a DRAW string.
 * @param text DRAW string.
 * @param pos Read position; moved past the digits.
 * @param fallback Value if there are no digits.
 * @return Parsed number.
 */
int ReadNumber(const std::string& text, size_t* pos, int fallback)
{
	if (*pos >= text.size() ||
		!std::isdigit(static_cast<unsigned char>(text[*pos])))
	{
		return fallback;
	}
	int value = 0;
	while (*pos < text.size() &&
		std::isdigit(static_cast<unsigned char>(text[*pos])))
	{
		value = value * 10 + (text[(*pos)++] - '0');
	}
	return value;
}

/**
 * @brief Read a signed offset such as "+20" from a DRAW string.
 * @param text DRAW string.
 * @param pos Read position; moved past the number.
 * @return Parsed offset.
 */
int ReadOffset(const std::string& text, size_t* pos)
{
	int sign = 1;
	if (*pos < text.size() && (text[*pos] == '+' || text[*pos] == '-'))
	{
		sign = text[*pos] == '-' ? -1 : 1;
		(*pos)++;
	}
	return sign * ReadNumber(text, pos, 0);
}

} // namespace

/**
 * @brief Create a black canvas.
 */
Canvas::Canvas() : pixels(CANVAS_WIDTH * CANVAS_HEIGHT, 0)
{
}

/**
 * @brief Erase everything (CLS).
 */
void Canvas::Clear()
{
	std::fill(pixels.begin(), pixels.end(), 0);
}

/**
 * @brief Set one pixel; positions off the canvas are ignored (PSET).
 * @param x Column.
 * @param y Row.
 * @param color 0 or 1.
 */
void Canvas::SetPixel(int x, int y, int color)
{
	if (x < 0 || x >= CANVAS_WIDTH || y < 0 || y >= CANVAS_HEIGHT)
		return;
	pixels[y * CANVAS_WIDTH + x] = static_cast<uint8_t>(color);
}

/**
 * @brief Read one pixel (POINT).
 * @param x Column.
 * @param y Row.
 * @return 0 or 1; 0 off the canvas.
 */
int Canvas::GetPixel(int x, int y) const
{
	if (x < 0 || x >= CANVAS_WIDTH || y < 0 || y >= CANVAS_HEIGHT)
		return 0;
	return pixels[y * CANVAS_WIDTH + x];
}

/**
 * @brief Draw a line, both ends included (LINE).
 * @param x0 Start column.
 * @param y0 Start row.
 * @param x1 End column.
 * @param y1 End row.
 * @param color 0 or 1.
 */
void Canvas::Line(int x0, int y0, int x1, int y1, int color)
{
	int dx = std::abs(x1 - x0);
	int dy = -std::abs(y1 - y0);
	int stepX = x0 < x1 ? 1 : -1;
	int stepY = y0 < y1 ? 1 : -1;
	int error = dx + dy;
	while (true)
	{
		SetPixel(x0, y0, color);
		if (x0 == x1 && y0 == y1)
			return;
		int doubled = 2 * error;
		if (doubled >= dy)
		{
			error += dy;
			x0 += stepX;
		}
		if (doubled <= dx)
		{
			error += dx;
			y0 += stepY;
		}
	}
}

/**
 * @brief Draw a rectangle outline (LINE ...,B).
 * @param x0 Left edge.
 * @param y0 Top edge.
 * @param x1 Right edge.
 * @param y1 Bottom edge.
 * @param color 0 or 1.
 */
void Canvas::Box(int x0, int y0, int x1, int y1, int color)
{
	Line(x0, y0, x1, y0, color);
	Line(x0, y1, x1, y1, color);
	Line(x0, y0, x0, y1, color);
	Line(x1, y0, x1, y1, color);
}

/**
 * @brief Draw a filled rectangle (LINE ...,BF).
 * @param x0 Left edge.
 * @param y0 Top edge.
 * @param x1 Right edge.
 * @param y1 Bottom edge.
 * @param color 0 or 1.
 */
void Canvas::Fill(int x0, int y0, int x1, int y1, int color)
{
	for (int y = y0; y <= y1; y++)
	{
		for (int x = x0; x <= x1; x++)
		{
			SetPixel(x, y, color);
		}
	}
}

/**
 * @brief Draw a circle outline (CIRCLE).
 * @param cx Center column.
 * @param cy Center row.
 * @param radius Radius in pixels.
 */
void Canvas::Circle(int cx, int cy, int radius)
{
	int x = radius;
	int y = 0;
	int error = 1 - radius;
	while (x >= y)
	{
		for (int sx : {-1, 1})
		{
			for (int sy : {-1, 1})
			{
				SetPixel(cx + sx * x, cy + sy * y);
				SetPixel(cx + sx * y, cy + sy * x);
			}
		}
		y++;
		if (error < 0)
		{
			error += 2 * y + 1;
		}
		else
		{
			x--;
			error += 2 * (y - x) + 1;
		}
	}
}

/**
 * @brief Fill the black area around a point (PAINT).
 * @param x Start column; nothing happens if it is already lit.
 * @param y Start row.
 * @param tile Pattern, one byte (eight pixels) per row.
 */
void Canvas::Paint(int x, int y, const std::vector<uint8_t>& tile)
{
	// Fill solid first so that the pattern cannot stop its own spread
	std::vector<int> area;
	std::vector<int> pending = {y * CANVAS_WIDTH + x};
	while (!pending.empty())
	{
		int at = pending.back();
		pending.pop_back();
		if (pixels[at] != 0)
			continue;
		pixels[at] = 1;
		area.push_back(at);
		int column = at % CANVAS_WIDTH;
		if (column > 0)
			pending.push_back(at - 1);
		if (column < CANVAS_WIDTH - 1)
			pending.push_back(at + 1);
		if (at >= CANVAS_WIDTH)
			pending.push_back(at - CANVAS_WIDTH);
		if (at < CANVAS_WIDTH * (CANVAS_HEIGHT - 1))
			pending.push_back(at + CANVAS_WIDTH);
	}
	for (int at : area)
	{
		uint8_t bits = tile[(at / CANVAS_WIDTH) % tile.size()];
		pixels[at] = (bits >> (7 - at % CANVAS_WIDTH % 8)) & 1;
	}
}

/**
 * @brief Set the start point of the next Draw().
 * @param x Column.
 * @param y Row.
 */
void Canvas::MoveTo(int x, int y)
{
	penX = x;
	penY = y;
}

/**
 * @brief Run a turtle graphics string (DRAW).
 *
 * Supports the directions, M+x,y and the B and N prefixes, which is all the
 * original uses.
 *
 * @param commands DRAW string.
 */
void Canvas::Draw(const std::string& commands)
{
	bool blank = false;
	bool stay = false;
	size_t pos = 0;
	while (pos < commands.size())
	{
		int dx = 0;
		int dy = 0;
		char command = commands[pos++];
		switch (command)
		{
		case 'B':
			blank = true;
			continue;
		case 'N':
			stay = true;
			continue;
		case 'M':
			dx = ReadOffset(commands, &pos);
			pos++;      // Comma
			dy = ReadOffset(commands, &pos);
			break;
		default:
		{
			int length = ReadNumber(commands, &pos, 1);
			switch (command)
			{
			case 'U':
				dy = -length;
				break;
			case 'D':
				dy = length;
				break;
			case 'L':
				dx = -length;
				break;
			case 'R':
				dx = length;
				break;
			case 'E':
				dx = length;
				dy = -length;
				break;
			case 'F':
				dx = length;
				dy = length;
				break;
			case 'G':
				dx = -length;
				dy = length;
				break;
			case 'H':
				dx = -length;
				dy = -length;
				break;
			default:
				break;
			}
			break;
		}
		}
		if (!blank)
			Line(penX, penY, penX + dx, penY + dy);
		if (!stay)
			MoveTo(penX + dx, penY + dy);
		blank = false;
		stay = false;
	}
}

/**
 * @brief Copy part of the canvas (GET).
 * @param x0 Left edge.
 * @param y0 Top edge.
 * @param x1 Right edge, included.
 * @param y1 Bottom edge, included.
 * @return Copied pixels.
 */
Sprite Canvas::Grab(int x0, int y0, int x1, int y1) const
{
	Sprite sprite;
	sprite.width = x1 - x0 + 1;
	sprite.height = y1 - y0 + 1;
	for (int y = y0; y <= y1; y++)
	{
		for (int x = x0; x <= x1; x++)
		{
			sprite.pixels.push_back(
				static_cast<uint8_t>(GetPixel(x, y)));
		}
	}
	return sprite;
}

/**
 * @brief Draw a sprite with XOR; drawing it twice removes it (PUT).
 * @param x Left edge.
 * @param y Top edge.
 * @param sprite Sprite to draw.
 */
void Canvas::PutXor(int x, int y, const Sprite& sprite)
{
	for (int i = 0; i < static_cast<int>(sprite.pixels.size()); i++)
	{
		int px = x + i % sprite.width;
		int py = y + i / sprite.width;
		SetPixel(px, py, GetPixel(px, py) ^ sprite.pixels[i]);
	}
}

/**
 * @brief Mask the canvas with a sprite (PUT ...,AND).
 * @param x Left edge.
 * @param y Top edge.
 * @param sprite Mask to apply.
 */
void Canvas::PutAnd(int x, int y, const Sprite& sprite)
{
	for (int i = 0; i < static_cast<int>(sprite.pixels.size()); i++)
	{
		int px = x + i % sprite.width;
		int py = y + i / sprite.width;
		SetPixel(px, py, GetPixel(px, py) & sprite.pixels[i]);
	}
}

/**
 * @brief Draw one glyph, background included.
 * @param x Left edge.
 * @param y Top edge.
 * @param width Glyph width in pixels.
 * @param rows Bitmap rows, leftmost pixel in the highest used bit.
 */
void Canvas::PrintGlyph(int x, int y, int width, const uint16_t* rows)
{
	for (int dy = 0; dy < CELL_HEIGHT; dy++)
	{
		for (int dx = 0; dx < width; dx++)
		{
			SetPixel(x + dx, y + dy, (rows[dy] >> (width - 1 - dx)) & 1);
		}
	}
}

/**
 * @brief Print text on the 80x25 grid (LOCATE and PRINT).
 * @param row Text row, starting at 1.
 * @param col Text column, starting at 1.
 * @param text UTF-8 text; Hangul takes two columns.
 * @return Column after the text.
 */
int Canvas::Print(int row, int col, const std::string& text)
{
	size_t pos = 0;
	while (pos < text.size())
	{
		uint32_t code = NextCodePoint(text, &pos);
		int x = (col - 1) * CELL_WIDTH;
		int y = (row - 1) * CELL_HEIGHT;
		const HangulGlyph* hangul = FindHangul(code);
		if (hangul != nullptr)
		{
			PrintGlyph(x, y, 2 * CELL_WIDTH, hangul->rows);
			col += 2;
			continue;
		}
		if (code < ASCII_FIRST || code >= ASCII_FIRST + ASCII_COUNT)
			code = '?';
		uint16_t rows[CELL_HEIGHT];
		std::copy_n(ASCII_GLYPHS[code - ASCII_FIRST], CELL_HEIGHT, rows);
		PrintGlyph(x, y, CELL_WIDTH, rows);
		col++;
	}
	return col;
}

/**
 * @brief Get the raw pixels.
 * @return One byte per pixel, row by row.
 */
const std::vector<uint8_t>& Canvas::Pixels() const
{
	return pixels;
}
