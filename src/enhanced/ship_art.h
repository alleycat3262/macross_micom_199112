#ifndef SRC_ENHANCED_SHIP_ART_H_
#define SRC_ENHANCED_SHIP_ART_H_

#include "gfx/image.h"

// Size of a ship in units of the original drawing
constexpr int SHIP_WIDTH = 100;
constexpr int SHIP_HEIGHT = 40;
constexpr int SHIP_MARGIN = 10;     // Room for the engine light

// Pictures after the ships
constexpr int PICTURE_FIGHTER = 5;
constexpr int PICTURE_POD = 6;
constexpr int PICTURE_MISSILE = 7;
constexpr int PICTURE_COUNT = 8;

constexpr int LOGO_WIDTH = 115;
constexpr int LOGO_HEIGHT = 12;

Image RenderShip(int index, int scale);
Image RenderLogo(int scale);

#endif // SRC_ENHANCED_SHIP_ART_H_
