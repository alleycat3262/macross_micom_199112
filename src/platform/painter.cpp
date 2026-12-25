#include "platform/painter.h"

#include <algorithm>
#include <cmath>

#include "gfx/glyph.h"

namespace
{

constexpr int LIGHT_SIZE = 128;
constexpr int GLYPH_DETAIL = 8;     // Smoothed pixels per font pixel
constexpr double DEGREES = 57.29577951308232;

/**
 * @brief Double a one-bit picture, rounding its diagonal steps (Scale2x).
 * @param source Pixels, 0 or 1.
 * @param width Width of the source.
 * @return Picture with twice the width and height.
 */
std::vector<uint8_t> DoublePixels(const std::vector<uint8_t>& source,
	int width)
{
	int height = static_cast<int>(source.size()) / width;
	std::vector<uint8_t> result(source.size() * 4);
	auto at = [&](int x, int y) -> int {
		if (x < 0 || y < 0 || x >= width || y >= height)
			return 0;
		return source[y * width + x];
	};
	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			int self = at(x, y);
			int up = at(x, y - 1);
			int down = at(x, y + 1);
			int left = at(x - 1, y);
			int right = at(x + 1, y);
			uint8_t* out = &result[(y * 2 * width + x) * 2];
			bool edge = up != down && left != right;
			out[0] = edge && left == up ? left : self;
			out[1] = edge && up == right ? right : self;
			out[width * 2] = edge && left == down ? left : self;
			out[width * 2 + 1] = edge && down == right ? right : self;
		}
	}
	return result;
}

/**
 * @brief Limit a color channel for texture tinting.
 * @param value Channel value.
 * @return Value from 0 to 1.
 */
float Limit(float value)
{
	return std::clamp(value, 0.0f, 1.0f);
}

} // namespace

/**
 * @brief Prepare the shared light textures.
 * @param renderer Target; must outlive this object. May be nullptr.
 */
Painter::Painter(SDL_Renderer* renderer) : renderer(renderer)
{
	if (renderer == nullptr)
		return;
	constexpr float HALF = LIGHT_SIZE / 2.0f;
	Image round(LIGHT_SIZE, LIGHT_SIZE);
	Image circle(LIGHT_SIZE, LIGHT_SIZE);
	Image line(1, LIGHT_SIZE);
	for (int y = 0; y < LIGHT_SIZE; y++)
	{
		float dy = (y + 0.5f - HALF) / HALF;
		float side = 1 - std::abs(dy);
		line.AddLight(0, y, WHITE, side * side);
		for (int x = 0; x < LIGHT_SIZE; x++)
		{
			float dx = (x + 0.5f - HALF) / HALF;
			float distance = std::sqrt(dx * dx + dy * dy);
			float fall = std::max(0.0f, 1 - distance);
			round.AddLight(x, y, WHITE, fall * fall);
			float band = std::max(0.0f,
				1 - std::abs(distance - 0.85f) / 0.14f);
			circle.AddLight(x, y, WHITE, band * band);
		}
	}
	glow = Upload(round);
	ring = Upload(circle);
	beam = Upload(line);
	for (SDL_Texture* light : {glow, ring, beam})
	{
		SDL_SetTextureBlendMode(light, SDL_BLENDMODE_ADD_PREMULTIPLIED);
	}
}

/**
 * @brief Release all textures.
 */
Painter::~Painter()
{
	for (SDL_Texture* texture : textures)
	{
		SDL_DestroyTexture(texture);
	}
}

/**
 * @brief Tell whether anything is drawn at all.
 * @return False without a renderer.
 */
bool Painter::IsActive() const
{
	return renderer != nullptr;
}

/**
 * @brief Turn a picture into a texture owned by the painter.
 * @param image Picture.
 * @return Texture, or nullptr without a renderer or on failure.
 */
SDL_Texture* Painter::Upload(const Image& image)
{
	if (renderer == nullptr || image.width == 0)
		return nullptr;
	SDL_Texture* texture = SDL_CreateTexture(renderer,
		SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, image.width,
		image.height);
	if (texture == nullptr)
		return nullptr;
	std::vector<uint8_t> bytes(image.pixels.size());
	std::transform(image.pixels.begin(), image.pixels.end(),
		bytes.begin(), [](float value) {
			return static_cast<uint8_t>(Limit(value) * 255 + 0.5f);
		});
	SDL_UpdateTexture(texture, nullptr, bytes.data(), image.width * 4);
	SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
	textures.push_back(texture);
	return texture;
}

/**
 * @brief Move everything that is drawn from now on.
 * @param offset Distance in pixels.
 */
void Painter::SetShake(Point offset)
{
	shake = offset;
}

/**
 * @brief Draw a picture.
 * @param texture Texture from Upload().
 * @param area Where to put it.
 * @param alpha Opacity from 0 to 1.
 * @param mirrored Swap left and right.
 * @param angle Clockwise rotation in degrees.
 */
void Painter::Draw(SDL_Texture* texture, const SDL_FRect& area,
	float alpha, bool mirrored, double angle)
{
	if (texture == nullptr)
		return;
	SDL_FRect moved = {area.x + shake.x, area.y + shake.y, area.w, area.h};
	// Premultiplied colors fade together with the alpha
	alpha = Limit(alpha);
	SDL_SetTextureColorModFloat(texture, alpha, alpha, alpha);
	SDL_SetTextureAlphaModFloat(texture, alpha);
	SDL_RenderTextureRotated(renderer, texture, nullptr, &moved, angle,
		nullptr, mirrored ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

/**
 * @brief Draw one of the light textures.
 * @param texture Light shape.
 * @param area Where to put it.
 * @param color Light color.
 * @param amount Strength from 0 to 1.
 * @param angle Clockwise rotation in degrees.
 */
void Painter::AddLight(SDL_Texture* texture, const SDL_FRect& area,
	Rgb color, float amount, double angle)
{
	if (texture == nullptr || amount <= 0 || area.w <= 0 || area.h <= 0)
		return;
	SDL_FRect moved = {area.x + shake.x, area.y + shake.y, area.w, area.h};
	SDL_SetTextureColorModFloat(texture, Limit(color.r * amount),
		Limit(color.g * amount), Limit(color.b * amount));
	SDL_RenderTextureRotated(renderer, texture, nullptr, &moved, angle,
		nullptr, SDL_FLIP_NONE);
}

/**
 * @brief Add a soft light.
 * @param center Center.
 * @param radiusX Horizontal reach.
 * @param radiusY Vertical reach.
 * @param color Light color.
 * @param amount Strength from 0 to 1.
 */
void Painter::Glow(Point center, float radiusX, float radiusY, Rgb color,
	float amount)
{
	AddLight(glow, {center.x - radiusX, center.y - radiusY, radiusX * 2,
		radiusY * 2}, color, amount, 0);
}

/**
 * @brief Add a circle of light.
 * @param center Center.
 * @param radius Radius.
 * @param color Light color.
 * @param amount Strength from 0 to 1.
 */
void Painter::Ring(Point center, float radius, Rgb color, float amount)
{
	AddLight(ring, {center.x - radius, center.y - radius, radius * 2,
		radius * 2}, color, amount, 0);
}

/**
 * @brief Add a ray of light.
 * @param from One end.
 * @param to Other end.
 * @param width Thickness including the soft border.
 * @param color Light color.
 * @param amount Strength from 0 to 1.
 */
void Painter::Beam(Point from, Point to, float width, Rgb color,
	float amount)
{
	float dx = to.x - from.x;
	float dy = to.y - from.y;
	float length = std::hypot(dx, dy);
	AddLight(beam, {(from.x + to.x - length) / 2,
		(from.y + to.y - width) / 2, length, width}, color, amount,
		std::atan2(dy, dx) * DEGREES);
}

/**
 * @brief Fill a rectangle.
 * @param area Rectangle.
 * @param color Paint.
 * @param alpha Opacity from 0 to 1.
 */
void Painter::Fill(const SDL_FRect& area, Rgb color, float alpha)
{
	if (renderer == nullptr)
		return;
	SDL_FRect moved = {area.x + shake.x, area.y + shake.y, area.w, area.h};
	SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b,
		Limit(alpha));
	SDL_RenderFillRect(renderer, &moved);
}

/**
 * @brief Draw the border of a rectangle, on its inside.
 * @param area Rectangle.
 * @param color Paint.
 * @param alpha Opacity from 0 to 1.
 */
void Painter::Frame(const SDL_FRect& area, Rgb color, float alpha)
{
	constexpr float WIDTH = 2;
	Fill({area.x, area.y, area.w, WIDTH}, color, alpha);
	Fill({area.x, area.y + area.h - WIDTH, area.w, WIDTH}, color, alpha);
	Fill({area.x, area.y + WIDTH, WIDTH, area.h - 2 * WIDTH}, color,
		alpha);
	Fill({area.x + area.w - WIDTH, area.y + WIDTH, WIDTH,
		area.h - 2 * WIDTH}, color, alpha);
}

/**
 * @brief Get a smoothed character, drawing it on first use.
 * @param code Code point.
 * @param size Text height.
 * @return Texture with twice the size, so that it stays sharp in a
 *         larger window.
 */
SDL_Texture* Painter::GlyphTexture(uint32_t code, int size)
{
	auto key = std::make_pair(code, size);
	auto found = glyphs.find(key);
	if (found != glyphs.end())
		return found->second;

	Glyph glyph = FindGlyph(code);
	std::vector<uint8_t> dots;
	for (uint16_t row : glyph.rows)
	{
		for (int x = glyph.width - 1; x >= 0; x--)
		{
			dots.push_back((row >> x) & 1);
		}
	}
	int width = glyph.width;
	for (int detail = 1; detail < GLYPH_DETAIL; detail *= 2)
	{
		dots = DoublePixels(dots, width);
		width *= 2;
	}

	// Average the dots under each pixel of the result
	Image image(size * 2 * glyph.width / GLYPH_HEIGHT, size * 2);
	float ratio = static_cast<float>(GLYPH_HEIGHT * GLYPH_DETAIL) /
		image.height;
	int samples = std::max(2, static_cast<int>(std::ceil(ratio * 2)));
	for (int y = 0; y < image.height; y++)
	{
		for (int x = 0; x < image.width; x++)
		{
			int sum = 0;
			for (int i = 0; i < samples * samples; i++)
			{
				int column = static_cast<int>(
					(x + (i % samples + 0.5f) / samples) * ratio);
				int row = static_cast<int>(
					(y + (i / samples + 0.5f) / samples) * ratio);
				sum += dots[row * width + column];
			}
			image.Blend(x, y, WHITE,
				static_cast<float>(sum) / (samples * samples));
		}
	}
	SDL_Texture* texture = Upload(image);
	glyphs[key] = texture;
	return texture;
}

/**
 * @brief Write one line of text with a dark shadow.
 * @param x Left edge.
 * @param y Top edge.
 * @param size Text height; Hangul is as wide, other characters half.
 * @param text UTF-8 text.
 * @param color Text color.
 * @param alpha Opacity from 0 to 1.
 * @return Right edge.
 */
float Painter::Text(float x, float y, float size, const std::string& text,
	Rgb color, float alpha)
{
	if (renderer == nullptr)
		return x + TextWidth(size, text);
	alpha = Limit(alpha);
	float drop = size / 14;
	size_t pos = 0;
	while (pos < text.size())
	{
		uint32_t code = NextCodePoint(text, &pos);
		float width = size * FindGlyph(code).width / GLYPH_HEIGHT;
		SDL_Texture* texture = GlyphTexture(code, static_cast<int>(size));
		SDL_FRect area = {x + shake.x + drop, y + shake.y + drop, width,
			size};
		SDL_SetTextureAlphaModFloat(texture, alpha * 0.8f);
		SDL_SetTextureColorModFloat(texture, 0, 0, 0);
		SDL_RenderTexture(renderer, texture, nullptr, &area);
		area.x -= drop;
		area.y -= drop;
		SDL_SetTextureAlphaModFloat(texture, alpha);
		SDL_SetTextureColorModFloat(texture, color.r * alpha,
			color.g * alpha, color.b * alpha);
		SDL_RenderTexture(renderer, texture, nullptr, &area);
		x += width;
	}
	return x;
}

/**
 * @brief Write text around a center line.
 * @param x Horizontal center.
 * @param y Top edge.
 * @param size Text height.
 * @param text UTF-8 text.
 * @param color Text color.
 * @param alpha Opacity from 0 to 1.
 */
void Painter::TextCentered(float x, float y, float size,
	const std::string& text, Rgb color, float alpha)
{
	Text(x - TextWidth(size, text) / 2, y, size, text, color, alpha);
}

/**
 * @brief Measure text.
 * @param size Text height.
 * @param text UTF-8 text.
 * @return Width.
 */
float Painter::TextWidth(float size, const std::string& text)
{
	float width = 0;
	size_t pos = 0;
	while (pos < text.size())
	{
		width += size * FindGlyph(NextCodePoint(text, &pos)).width /
			GLYPH_HEIGHT;
	}
	return width;
}
