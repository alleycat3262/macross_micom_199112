#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <random>

#include "classic/classic_mode.h"
#include "enhanced/enhanced_mode.h"
#include "enhanced/launcher.h"
#include "platform/app.h"

namespace
{

/**
 * @brief Let the player choose and play modes until leaving.
 * @param app Open window.
 */
void RunModes(App& app)
{
	Painter painter(app.Renderer());
	app.SetScene([&painter]() {
		painter.TextCentered(SCENE_WIDTH / 2, SCENE_HEIGHT / 2 - 16, 32,
			"불러오는 중...");
	});
	app.Delay(1);
	ArtSet art(painter);
	std::random_device random;
	ModeChoice choice = ModeChoice::ENHANCED;
	while (true)
	{
		choice = ChooseMode(app, painter, art, choice);
		if (choice == ModeChoice::QUIT)
			return;
		if (choice == ModeChoice::ENHANCED)
		{
			EnhancedMode mode(app, painter, art, random());
			mode.Run();
		}
		else
		{
			ClassicMode mode(app, random());
			mode.Run();
		}
	}
}

} // namespace

/**
 * @brief Program entry point.
 * @return 0 on a normal exit.
 */
int main(int, char*[])
{
	SDL_SetAppMetadata("MACROSS", "0.2.0", nullptr);
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MACROSS",
			SDL_GetError(), nullptr);
		return 1;
	}
	// Silence is acceptable, so a missing audio device is not an error
	SDL_InitSubSystem(SDL_INIT_AUDIO);

	int status = 0;
	{
		App app;
		if (app.Open("MACROSS"))
		{
			try
			{
				RunModes(app);
			}
			catch (const QuitRequest&)
			{
				// The window was closed
			}
		}
		else
		{
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MACROSS",
				SDL_GetError(), nullptr);
			status = 1;
		}
	}
	SDL_Quit();
	return status;
}
