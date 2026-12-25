#ifndef SRC_ENHANCED_BACKDROP_H_
#define SRC_ENHANCED_BACKDROP_H_

#include "gfx/image.h"

Image RenderSpace(int width, int height, unsigned seed);
Image RenderPlanet(int radius, Rgb color, unsigned seed);

#endif // SRC_ENHANCED_BACKDROP_H_
