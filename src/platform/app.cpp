#include "platform/app.h"

#include <algorithm>
#include <cstdint>

namespace
{

constexpr int FRAME_MS = 8;
constexpr int IDLE_MS = 100;
constexpr int DEFAULT_SCALE = 2;
constexpr int ANIMATION_CHECKS = 4;     // Frames per animation offscreen
constexpr uint32_t COLOR_ON = 0xFFE8E8E8;
constexpr uint32_t COLOR_OFF = 0xFF000000;

} // namespace

/**
 * @brief Release the window.
 */
App::~App()
{
	SDL_RemoveEventWatch(OnEvent, this);
	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_DestroySurface(offscreen);
}

/**
 * @brief Create the window and open the speaker.
 * @param title Window title.
 * @return False if the window cannot be created; see SDL_GetError().
 */
bool App::Open(const char* title)
{
	int scale = DEFAULT_SCALE;
	SDL_Rect area;
	if (SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &area))
	{
		scale = std::clamp(std::min((area.w - 1) / CANVAS_WIDTH,
			(area.h - 40) / CANVAS_HEIGHT), 1, DEFAULT_SCALE);
	}
	if (!SDL_CreateWindowAndRenderer(title, CANVAS_WIDTH * scale,
		CANVAS_HEIGHT * scale, SDL_WINDOW_RESIZABLE, &window, &renderer))
	{
		return false;
	}
	SDL_SetWindowMinimumSize(window, CANVAS_WIDTH, CANVAS_HEIGHT);
	texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888,
		SDL_TEXTUREACCESS_STREAMING, CANVAS_WIDTH, CANVAS_HEIGHT);
	if (texture == nullptr)
		return false;
	ApplyScaling();
	SDL_HideCursor();

	// Keeps the picture alive while Windows blocks in a resize drag
	SDL_AddEventWatch(OnEvent, this);
	speaker.Open();
	return true;
}

/**
 * @brief Draw into memory instead of a window, to check pictures.
 * @return False on failure; see SDL_GetError().
 */
bool App::OpenOffscreen()
{
	offscreen = SDL_CreateSurface(SCENE_WIDTH, SCENE_HEIGHT,
		SDL_PIXELFORMAT_XRGB8888);
	if (offscreen == nullptr)
		return false;
	renderer = SDL_CreateSoftwareRenderer(offscreen);
	return renderer != nullptr;
}

/**
 * @brief Receive every frame that is drawn offscreen.
 * @param hook Called with the finished picture.
 */
void App::SetFrameHook(std::function<void(SDL_Surface*)> hook)
{
	frameHook = std::move(hook);
}

/**
 * @brief Replace the canvas by a scene of SCENE_WIDTH by SCENE_HEIGHT.
 * @param draw Draws one frame with Renderer(); empty for the canvas.
 */
void App::SetScene(std::function<void()> draw)
{
	scene = std::move(draw);
	if (window == nullptr)
		return;
	SDL_SetRenderVSync(renderer, scene ? 1 : 0);
	ApplyScaling();
}

/**
 * @brief Get the renderer for scenes.
 * @return Renderer, or nullptr when nothing is drawn.
 */
SDL_Renderer* App::Renderer() const
{
	return renderer;
}

/**
 * @brief Get the clock that animations follow.
 * @return Milliseconds.
 */
Uint64 App::Now() const
{
	return window != nullptr ? SDL_GetTicks() : virtualTime;
}

/**
 * @brief Let time pass without a window.
 * @param milliseconds Duration.
 */
void App::Advance(int milliseconds)
{
	virtualTime += milliseconds;
	if (offscreen != nullptr)
		Present();
}

/**
 * @brief Take keys from a function instead of the keyboard.
 * @param source Called whenever the game waits for a key.
 */
void App::SetKeySource(std::function<int()> source)
{
	keySource = std::move(source);
}

/**
 * @brief Redraw during a window resize.
 * @param self The App.
 * @param event Event being added to the queue.
 * @return Ignored by SDL.
 */
bool SDLCALL App::OnEvent(void* self, SDL_Event* event)
{
	if (event->type == SDL_EVENT_WINDOW_EXPOSED && SDL_IsMainThread())
		static_cast<App*>(self)->Present();
	return true;
}

/**
 * @brief Choose between whole-number and window-filling scaling.
 */
void App::ApplyScaling()
{
	if (scene)
	{
		SDL_SetRenderLogicalPresentation(renderer, SCENE_WIDTH,
			SCENE_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);
		return;
	}
	SDL_ScaleMode mode = SDL_SCALEMODE_NEAREST;
#if SDL_VERSION_ATLEAST(3, 4, 0)
	if (!integerScale)
		mode = SDL_SCALEMODE_PIXELART;
#endif
	SDL_SetTextureScaleMode(texture, mode);
	SDL_SetRenderLogicalPresentation(renderer, CANVAS_WIDTH, CANVAS_HEIGHT,
		integerScale ? SDL_LOGICAL_PRESENTATION_INTEGER_SCALE :
		SDL_LOGICAL_PRESENTATION_LETTERBOX);
}

/**
 * @brief Show the canvas in the window.
 */
void App::Present()
{
	if (scene)
	{
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
		SDL_RenderClear(renderer);
		scene();
		SDL_RenderPresent(renderer);
		if (frameHook && offscreen != nullptr)
			frameHook(offscreen);
		return;
	}
	if (texture == nullptr)
		return;
	void* data = nullptr;
	int pitch = 0;
	if (SDL_LockTexture(texture, nullptr, &data, &pitch))
	{
		const std::vector<uint8_t>& pixels = canvas.Pixels();
		for (int y = 0; y < CANVAS_HEIGHT; y++)
		{
			uint32_t* row = reinterpret_cast<uint32_t*>(
				static_cast<uint8_t*>(data) + y * pitch);
			for (int x = 0; x < CANVAS_WIDTH; x++)
			{
				row[x] = pixels[y * CANVAS_WIDTH + x] != 0 ?
					COLOR_ON : COLOR_OFF;
			}
		}
		SDL_UnlockTexture(texture);
	}
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_RenderClear(renderer);
	SDL_RenderTexture(renderer, texture, nullptr, nullptr);
	SDL_RenderPresent(renderer);
}

/**
 * @brief Translate a key press and queue it.
 * @param event Key press.
 */
void App::HandleKey(const SDL_KeyboardEvent& event)
{
	bool altEnter = event.key == SDLK_RETURN &&
		(event.mod & SDL_KMOD_ALT) != 0;
	if (event.key == SDLK_F11 || altEnter)
	{
		if (!event.repeat)
		{
			bool full = (SDL_GetWindowFlags(window) &
				SDL_WINDOW_FULLSCREEN) != 0;
			SDL_SetWindowFullscreen(window, !full);
		}
		return;
	}
	if (event.key == SDLK_F9)
	{
		if (!event.repeat)
		{
			integerScale = !integerScale;
			ApplyScaling();
		}
		return;
	}

	switch (event.key)
	{
	case SDLK_UP:
		keys.push_back(KEY_UP);
		return;
	case SDLK_DOWN:
		keys.push_back(KEY_DOWN);
		return;
	case SDLK_LEFT:
		keys.push_back(KEY_LEFT);
		return;
	case SDLK_RIGHT:
		keys.push_back(KEY_RIGHT);
		return;
	case SDLK_BACKSPACE:
		keys.push_back(KEY_BACKSPACE);
		return;
	default:
		break;
	}

	// Only movement repeats, so a held key cannot confirm things twice
	if (event.repeat)
		return;
	if (event.key == SDLK_RETURN || event.key == SDLK_KP_ENTER)
	{
		keys.push_back(KEY_ENTER);
	}
	else if (event.key == SDLK_ESCAPE)
	{
		keys.push_back(KEY_ESCAPE);
	}
	else if (event.key == SDLK_KP_0)
	{
		keys.push_back('0');
	}
	else if (event.key >= SDLK_KP_1 && event.key <= SDLK_KP_9)
	{
		keys.push_back('1' + static_cast<int>(event.key - SDLK_KP_1));
	}
	else if (event.scancode >= SDL_SCANCODE_A &&
		event.scancode <= SDL_SCANCODE_Z)
	{
		// Scancodes keep Y and N working with a Korean layout active
		keys.push_back('a' + (event.scancode - SDL_SCANCODE_A));
	}
	else if (event.key >= ' ' && event.key < 127)
	{
		keys.push_back(static_cast<int>(event.key));
	}
}

/**
 * @brief Process all waiting events.
 */
void App::PumpEvents()
{
	SDL_Event event;
	while (SDL_PollEvent(&event))
	{
		if (event.type == SDL_EVENT_QUIT)
			throw QuitRequest();
		if (event.type == SDL_EVENT_KEY_DOWN)
			HandleKey(event.key);
	}
}

/**
 * @brief Show the canvas for a while; keys pressed meanwhile are dropped.
 * @param milliseconds Duration.
 */
void App::Delay(int milliseconds)
{
	if (window == nullptr)
	{
		Advance(milliseconds);
		return;
	}
	Uint64 end = SDL_GetTicks() + milliseconds;
	do
	{
		PumpEvents();
		Present();
		Uint64 now = SDL_GetTicks();
		if (now < end)
			SDL_Delay(static_cast<Uint32>(
				std::min<Uint64>(end - now, FRAME_MS)));
	}
	while (SDL_GetTicks() < end);
	keys.clear();
}

/**
 * @brief Run an animation; keys pressed meanwhile are dropped.
 * @param milliseconds Duration.
 * @param step Called before each frame with the progress; the last call
 *        always gets 1.
 */
void App::Animate(int milliseconds, const std::function<void(float)>& step)
{
	if (window == nullptr)
	{
		int frames = offscreen != nullptr ? ANIMATION_CHECKS : 1;
		for (int i = 1; i <= frames; i++)
		{
			step(static_cast<float>(i) / frames);
			Advance(milliseconds / frames);
		}
		return;
	}
	Uint64 start = SDL_GetTicks();
	while (true)
	{
		Uint64 passed = SDL_GetTicks() - start;
		bool done = passed >= static_cast<Uint64>(milliseconds);
		step(done ? 1.0f : static_cast<float>(passed) / milliseconds);
		PumpEvents();
		Present();
		if (done)
			break;
		SDL_Delay(1);
	}
	keys.clear();
}

/**
 * @brief Give the player time to read; any key ends the wait early.
 * @param milliseconds Longest duration.
 */
void App::WaitMessage(int milliseconds)
{
	if (window == nullptr)
	{
		Advance(milliseconds);
		return;
	}
	keys.clear();
	Uint64 end = SDL_GetTicks() + milliseconds;
	while (SDL_GetTicks() < end && keys.empty())
	{
		PumpEvents();
		Present();
		SDL_Delay(FRAME_MS);
	}
	keys.clear();
}

/**
 * @brief Wait for the next key.
 * @return ASCII code or one of the KEY_ constants.
 */
int App::WaitKey()
{
	if (keySource)
	{
		if (offscreen != nullptr)
			Present();
		return keySource();
	}
	while (true)
	{
		PumpEvents();
		if (!keys.empty())
		{
			int key = keys.front();
			keys.pop_front();
			return key;
		}
		Present();
		SDL_WaitEventTimeout(nullptr, scene ? FRAME_MS : IDLE_MS);
	}
}

/**
 * @brief Get the path of a save slot.
 * @param slot Slot number.
 * @return File path, or an empty string if there is no save folder.
 */
std::string App::SavePath(int slot) const
{
	char* folder = SDL_GetPrefPath(nullptr, "MacrossRestoration");
	if (folder == nullptr)
		return "";
	std::string path = folder;
	SDL_free(folder);
	return path + "save" + std::to_string(slot) + ".mac";
}

/**
 * @brief Write a save slot.
 * @param slot Slot number.
 * @param text File contents.
 * @return False on failure.
 */
bool App::WriteSave(int slot, const std::string& text)
{
	if (window == nullptr)
	{
		memorySaves[slot] = text;
		return true;
	}
	std::string path = SavePath(slot);
	return !path.empty() &&
		SDL_SaveFile(path.c_str(), text.data(), text.size());
}

/**
 * @brief Read a save slot.
 * @param slot Slot number.
 * @param text Receives the file contents.
 * @return False if the slot is empty or unreadable.
 */
bool App::ReadSave(int slot, std::string* text)
{
	if (window == nullptr)
	{
		*text = memorySaves[slot];
		return !text->empty();
	}
	std::string path = SavePath(slot);
	size_t size = 0;
	void* data = path.empty() ? nullptr :
		SDL_LoadFile(path.c_str(), &size);
	if (data == nullptr)
		return false;
	text->assign(static_cast<char*>(data), size);
	SDL_free(data);
	return true;
}
