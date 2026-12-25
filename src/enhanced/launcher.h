#ifndef SRC_ENHANCED_LAUNCHER_H_
#define SRC_ENHANCED_LAUNCHER_H_

#include "enhanced/art_set.h"
#include "platform/app.h"

enum class ModeChoice
{
	ENHANCED,
	CLASSIC,
	QUIT
};

ModeChoice ChooseMode(App& app, Painter& painter, const ArtSet& art,
	ModeChoice start);

#endif // SRC_ENHANCED_LAUNCHER_H_
