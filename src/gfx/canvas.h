#ifndef SRC_GFX_CANVAS_H_
#define SRC_GFX_CANVAS_H_

#include <cstdint>
#include <string>
#include <vector>

constexpr int CANVAS_WIDTH = 640;
constexpr int CANVAS_HEIGHT = 400;

struct Sprite
{
	int width = 0;
	int height = 0;
	std::vector<uint8_t> pixels;    // One byte per pixel, 0 or 1
};

/**
 * @brief Monochrome screen with the GW-BASIC drawing statements.
 */
class Canvas
{
public:
	Canvas();

	void Clear();
	void SetPixel(int x, int y, int color = 1);
	int GetPixel(int x, int y) const;
	void Line(int x0, int y0, int x1, int y1, int color = 1);
	void Box(int x0, int y0, int x1, int y1, int color = 1);
	void Fill(int x0, int y0, int x1, int y1, int color = 1);
	void Circle(int cx, int cy, int radius);
	void Paint(int x, int y, const std::vector<uint8_t>& tile = {0xFF});
	void MoveTo(int x, int y);
	void Draw(const std::string& commands);
	Sprite Grab(int x0, int y0, int x1, int y1) const;
	void PutXor(int x, int y, const Sprite& sprite);
	void PutAnd(int x, int y, const Sprite& sprite);
	int Print(int row, int col, const std::string& text);

	const std::vector<uint8_t>& Pixels() const;

private:
	void PrintGlyph(int x, int y, int width, const uint16_t* rows);

	std::vector<uint8_t> pixels;
	int penX = 0;
	int penY = 0;
};

#endif // SRC_GFX_CANVAS_H_
