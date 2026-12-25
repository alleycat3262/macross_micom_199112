#ifndef SRC_CLASSIC_CLASSIC_MODE_H_
#define SRC_CLASSIC_CLASSIC_MODE_H_

#include <memory>
#include <string>

#include "core/game.h"
#include "platform/app.h"

/**
 * @brief The game with the look and flow of the original.
 */
class ClassicMode
{
public:
	ClassicMode(App& app, uint32_t seed);

	void Run();

private:
	enum class Outcome
	{
		STAY,           // Back to the map menu
		END_TURN,       // The enemies act next
		REDRAW,         // The map must be drawn again
		LOST
	};

	// Title and endings
	bool Title();
	void DrawTitle();
	void Ending();
	bool GameOver();

	// Star map
	bool PlayMap();
	void DrawMap();
	void UpdatePanel();
	int ChooseMapMenu();
	Outcome RunCommand(int item);
	Outcome MoveCommand();
	Outcome RepairCommand();
	Outcome SnipeCommand();
	Outcome MakeCommand();
	Outcome OptionCommand();
	void SaveCommand();
	bool LoadCommand();
	bool PickCell(int range, bool diamond, Cell* cell);
	Outcome EnemyPhase();
	void ClearMapText();
	void MapMessage(int row, const std::string& text);
	void SlideOnMap(Cell from, Cell to, const Sprite& sprite,
		int stepDelay);

	// Battle, in classic_battle.cpp
	Outcome Battle(int enemy, bool enemyFirst);
	void DrawShips();
	void DrawBattle();
	void UpdateGauges();
	int ChooseBattleMenu();
	bool BattleMove();
	bool BattleAttack();
	bool BattleFlee();
	void EnemyBattleTurn();
	void ShowMissile(Cell from, Cell to, bool fromPlayer);
	void ShowBeam(Cell from, int direction);
	void ShowBlasts(const std::vector<Cell>& blasts, int pitch);
	void ShowNapalm(Cell from, int direction, int pitch);
	void ShowLaunch(const Sprite& ship, int count, bool toRight);
	void ShowHit(Cell cell, int pitch);
	void SlideInBattle(Cell from, Cell to, const Sprite& sprite,
		int stepDelay);
	void ClearBattleText();
	void BattleMessage(const std::string& text);

	// Shared input helpers
	int ReadKeyOf(const std::string& accepted);
	bool ReadYesNo(bool* yes);
	int InputNumber(int row, int col, int digits);
	int MessageTime() const;
	void Rumble(int first, int count, int pitch);

	App& app;
	Canvas& canvas;
	std::unique_ptr<Game> game;
	uint32_t seed;
	int displayWait = 4;
	int menuItem = 0;
	Sprite mapSprites[5];
	Sprite macross;
	Sprite warship;
};

// Duration of one empty FOR loop pass, tuned to an early 90s PC
constexpr int LoopMs(int passes)
{
	return passes * 22 / 100;
}

Sprite SolidSprite(int width, int height);

#endif // SRC_CLASSIC_CLASSIC_MODE_H_
