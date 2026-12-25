#ifndef SRC_PLATFORM_APP_H_
#define SRC_PLATFORM_APP_H_

#include <SDL3/SDL.h>

#include <deque>
#include <functional>
#include <map>
#include <string>

#include "gfx/canvas.h"
#include "platform/speaker.h"

// Printable keys use their ASCII code
constexpr int KEY_ENTER = 13;
constexpr int KEY_ESCAPE = 27;
constexpr int KEY_BACKSPACE = 8;
constexpr int KEY_UP = 256;
constexpr int KEY_DOWN = 257;
constexpr int KEY_LEFT = 258;
constexpr int KEY_RIGHT = 259;

// Drawing area of scenes; twice the classic canvas
constexpr int SCENE_WIDTH = 1280;
constexpr int SCENE_HEIGHT = 800;

/**
 * @brief Thrown while waiting when the user closes the window.
 */
struct QuitRequest
{
};

/**
 * @brief Window, keyboard, timing and files.
 *
 * Without Open() it runs headless: waits return at once and keys come from
 * the key source, which is how the tests drive the game. The window shows
 * the canvas unless a scene is set, which then draws every frame itself.
 */
class App
{
public:
	App() = default;
	~App();
	App(const App&) = delete;
	App& operator=(const App&) = delete;

	bool Open(const char* title);
	bool OpenOffscreen();
	void SetKeySource(std::function<int()> source);
	void SetFrameHook(std::function<void(SDL_Surface*)> hook);
	void SetScene(std::function<void()> draw);
	SDL_Renderer* Renderer() const;
	Uint64 Now() const;

	void Delay(int milliseconds);
	void Animate(int milliseconds,
		const std::function<void(float)>& step);
	void WaitMessage(int milliseconds);
	int WaitKey();

	bool WriteSave(int slot, const std::string& text);
	bool ReadSave(int slot, std::string* text);

	Canvas canvas;
	Speaker speaker;

private:
	static bool SDLCALL OnEvent(void* self, SDL_Event* event);
	void PumpEvents();
	void HandleKey(const SDL_KeyboardEvent& event);
	void ApplyScaling();
	void Present();
	void Advance(int milliseconds);
	std::string SavePath(int slot) const;

	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	SDL_Texture* texture = nullptr;
	SDL_Surface* offscreen = nullptr;
	Uint64 virtualTime = 0;                     // Clock without a window
	std::function<void()> scene;
	std::function<void(SDL_Surface*)> frameHook;
	bool integerScale = true;
	std::deque<int> keys;
	std::function<int()> keySource;
	std::map<int, std::string> memorySaves;     // Used when headless
};

#endif // SRC_PLATFORM_APP_H_
