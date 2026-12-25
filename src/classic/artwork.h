#ifndef SRC_CLASSIC_ARTWORK_H_
#define SRC_CLASSIC_ARTWORK_H_

#include "gfx/canvas.h"

// Drawings and music of the original listing, for Canvas::Draw() and
// Speaker::Play()
extern const char* const TITLE_DRAW;
extern const char* const MACROSS_DRAW;
extern const char* const WARSHIP_DRAW[4];
extern const char* const ENDING_MUSIC;

Sprite LoadMapSprite(int index);

#endif // SRC_CLASSIC_ARTWORK_H_
