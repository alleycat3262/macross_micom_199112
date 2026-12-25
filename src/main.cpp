#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <random>

#include "classic/classic_mode.h"
#include "platform/app.h"

/**
 * @brief Program entry point.
 * @return 0 on a normal exit.
 */
int main(int, char*[])
{
	SDL_SetAppMetadata("MACROSS", "0.1.0", nullptr);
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
				ClassicMode mode(app, std::random_device()());
				mode.Run();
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
