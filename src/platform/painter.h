#ifndef SRC_PLATFORM_PAINTER_H_
#define SRC_PLATFORM_PAINTER_H_

#include <SDL3/SDL.h>

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "gfx/image.h"

const Rgb WHITE = {1, 1, 1};

/**
 * @brief Draws scenes with textures, lights and smooth text.
 *
 * Without a renderer every call does nothing, for tests without pictures.
 */
class Painter
{
public:
	explicit Painter(SDL_Renderer* renderer);
	~Painter();
	Painter(const Painter&) = delete;
	Painter& operator=(const Painter&) = delete;

	bool IsActive() const;
	SDL_Texture* Upload(const Image& image);
	void SetShake(Point offset);

	void Draw(SDL_Texture* texture, const SDL_FRect& area,
		float alpha = 1, bool mirrored = false, double angle = 0);
	void Glow(Point center, float radiusX, float radiusY, Rgb color,
		float amount = 1);
	void Ring(Point center, float radius, Rgb color, float amount);
	void Beam(Point from, Point to, float width, Rgb color,
		float amount);
	void Fill(const SDL_FRect& area, Rgb color, float alpha = 1);
	void Frame(const SDL_FRect& area, Rgb color, float alpha = 1);
	float Text(float x, float y, float size, const std::string& text,
		Rgb color = WHITE, float alpha = 1);
	void TextCentered(float x, float y, float size,
		const std::string& text, Rgb color = WHITE, float alpha = 1);
	static float TextWidth(float size, const std::string& text);

private:
	SDL_Texture* GlyphTexture(uint32_t code, int size);
	void AddLight(SDL_Texture* texture, const SDL_FRect& area, Rgb color,
		float amount, double angle);

	SDL_Renderer* renderer;
	SDL_Texture* glow = nullptr;
	SDL_Texture* ring = nullptr;
	SDL_Texture* beam = nullptr;
	Point shake = {0, 0};
	std::map<std::pair<uint32_t, int>, SDL_Texture*> glyphs;
	std::vector<SDL_Texture*> textures;
};

#endif // SRC_PLATFORM_PAINTER_H_
