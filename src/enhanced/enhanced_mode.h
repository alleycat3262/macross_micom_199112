#ifndef SRC_ENHANCED_ENHANCED_MODE_H_
#define SRC_ENHANCED_ENHANCED_MODE_H_

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "core/game.h"
#include "enhanced/art_set.h"
#include "enhanced/effects.h"
#include "platform/app.h"
#include "platform/painter.h"

/**
 * @brief The game with high resolution graphics and Korean menus.
 *
 * The flow runs from top to bottom as in ClassicMode, but it only changes
 * the view state; Draw() paints that state for every frame.
 */
class EnhancedMode
{
public:
	EnhancedMode(App& app, Painter& painter, const ArtSet& art,
		uint32_t seed);
	~EnhancedMode();
	EnhancedMode(const EnhancedMode&) = delete;
	EnhancedMode& operator=(const EnhancedMode&) = delete;

	void Run();

private:
	enum class Outcome
	{
		STAY,           // Back to the map menu
		END_TURN,       // The enemies act next
		MAP,            // A battle ended or a game was loaded
		LOST,
		LEAVE           // Back to the title
	};

	enum class Screen
	{
		TITLE,
		MAP,
		BATTLE,
		ENDING,
		GAME_OVER
	};

	struct Item
	{
		std::string text;
		bool enabled;
	};

	// Text box that also holds menus and number input
	struct Panel
	{
		std::string title;
		std::vector<std::string> lines;
		std::vector<Item> items;
		int selected = 0;
		int number = 0;
		int maximum = 0;    // 0 when no number is asked for
	};

	struct Flyer
	{
		int picture;
		Point at;
		float unit;
		bool mirrored;
		double angle;
		bool visible;
	};

	// Flow, in enhanced_mode.cpp
	bool Title();
	bool PlayMap();
	void Ending();
	bool GameOver();
	Outcome RunCommand(int item);
	Outcome MoveCommand();
	Outcome RepairCommand();
	Outcome SnipeCommand();
	Outcome MakeCommand();
	Outcome OptionCommand();
	Outcome EnemyPhase();
	void SaveCommand();
	bool LoadCommand();
	int ChooseSlot(const std::string& title, bool filledOnly);
	bool PickCell(int range, bool diamond, Cell start, Cell* cell);
	void GlideOnMap(int unit, Cell from, Cell to);

	// Battle, in enhanced_battle.cpp
	Outcome Battle(int enemy, bool enemyFirst);
	bool BattleMove();
	bool BattleAttack();
	bool BattleFlee();
	void EnemyBattleTurn();
	void ShowAttack(Weapon weapon, const AttackResult& result,
		bool fromPlayer);
	void ShowMissile(bool fromPlayer, bool hit);
	void ShowBlasts(const std::vector<Cell>& blasts);
	void ShowNapalm(bool fromPlayer);
	void ShowSquadron(bool fromPlayer, const AttackResult& result);
	void ShowBeam(bool fromPlayer, bool hit);
	void ShowDamage(bool onPlayer, int amount);
	void ShowDestruction(Point at, float* alpha);
	void GlideInBattle(Point* ship, Point to);

	// Input, in enhanced_mode.cpp
	int Choose(const std::string& title, const std::vector<Item>& items,
		int start = 0);
	bool Confirm(const std::string& title);
	int AskNumber(const std::string& title, int start, int maximum,
		const std::function<std::string(int)>& describe);
	void Say(const std::string& title,
		const std::vector<std::string>& lines);
	int MessageTime() const;

	// Drawing, in enhanced_view.cpp
	const Game& Shown() const;
	void Draw();
	void DrawTitle();
	void DrawMap();
	void DrawMapStatus();
	void DrawBattle();
	void DrawBattleStatus();
	void DrawEnding();
	void DrawGameOver();
	void DrawBox(const SDL_FRect& area);
	void DrawPanel(const SDL_FRect& area);
	void DrawBar(float x, float y, float width, const std::string& name,
		int value, int maximum, Rgb color);

	App& app;
	Painter& painter;
	const ArtSet& art;
	std::unique_ptr<Game> game;
	uint32_t seed;
	int messageWait = 5;
	int menuItem = 0;

	// State before the attack that is being shown, so that the gauges do
	// not give the outcome away
	std::optional<Game> frozen;

	// View state
	Screen screen = Screen::TITLE;
	Panel panel;
	Effects effects;
	bool menuActive = false;
	bool cursorVisible = false;
	bool cursorDiamond = false;
	int cursorRange = 0;
	Cell cursor = {0, 0};
	int glider = -2;                // Enemy index, -1 player, -2 nobody
	Point gliderAt = {0, 0};
	Point shotFrom = {0, 0};
	Point shotTo = {0, 0};
	float shotPower = 0;
	Rgb shotColor = WHITE;
	Point playerAt = {0, 0};
	Point enemyAt = {0, 0};
	float playerAlpha = 1;
	float enemyAlpha = 1;
	std::vector<Flyer> flyers;
	uint32_t scenery = 0;
	float fade = 0;                 // Darkness over the screen
	bool inputRow = false;          // Title waits for any key
};

// Geometry shared by the flow and the drawing
Point MapPoint(Cell cell);
Point FieldPoint(Cell cell);
std::string WeaponName(Weapon weapon);
const char* ScenarioTitle(int number);

#endif // SRC_ENHANCED_ENHANCED_MODE_H_
