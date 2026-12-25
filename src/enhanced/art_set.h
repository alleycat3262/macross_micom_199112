#ifndef SRC_ENHANCED_ART_SET_H_
#define SRC_ENHANCED_ART_SET_H_

#include <SDL3/SDL.h>

#include "enhanced/ship_art.h"
#include "platform/painter.h"

constexpr int PLANET_COUNT = 4;
constexpr int SHIP_COUNT = 5;       // Macross and the enemy types

/**
 * @brief All pictures of the enhanced mode, drawn once at the start.
 */
struct ArtSet
{
	explicit ArtSet(Painter& painter);

	void DrawShip(Painter& painter, int picture, Point center,
		float unit, float alpha = 1, bool mirrored = false,
		double angle = 0) const;
	void DrawPlanet(Painter& painter, int index, Point center,
		float radius) const;

	SDL_Texture* space = nullptr;
	SDL_Texture* logo = nullptr;
	SDL_Texture* flagship = nullptr;    // Macross in high detail
	SDL_Texture* classicShip = nullptr; // Original line drawing
	SDL_Texture* pictures[PICTURE_COUNT] = {};
	SDL_Texture* icons[SHIP_COUNT] = {};
	SDL_Texture* planets[PLANET_COUNT] = {};
};

#endif // SRC_ENHANCED_ART_SET_H_
