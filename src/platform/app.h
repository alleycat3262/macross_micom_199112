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
 * the key source, which is how the tests drive the game.
 */
class App
{
public:
	App() = default;
	~App();
	App(const App&) = delete;
	App& operator=(const App&) = delete;

	bool Open(const char* title);
	void SetKeySource(std::function<int()> source);

	void Delay(int milliseconds);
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
	std::string SavePath(int slot) const;

	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	SDL_Texture* texture = nullptr;
	bool integerScale = true;
	std::deque<int> keys;
	std::function<int()> keySource;
	std::map<int, std::string> memorySaves;     // Used when headless
};

#endif // SRC_PLATFORM_APP_H_
