#ifndef SRC_CORE_GAME_H_
#define SRC_CORE_GAME_H_

#include <array>
#include <string>
#include <vector>

#include "core/rng.h"
#include "core/scenario.h"

constexpr int MAX_TECH = 9999;
constexpr int MAX_EFFICIENCY = 1000;
constexpr int MIN_EFFICIENCY = 100;
constexpr int REPAIR_COST = 3;

// Battlefield size in cells
constexpr int FIELD_COLS = 6;
constexpr int FIELD_ROWS = 6;

enum Weapon
{
	WEAPON_MISSILE,
	WEAPON_BOMB,
	WEAPON_NAPALM,
	WEAPON_VALKYRIE,    // Called "Battle pod" on the enemy side
	WEAPON_BEAM
};

constexpr int STOCK_COUNT = 4;  // Weapons that are counted in units

enum class Difficulty
{
	NORMAL,
	EASY
};

struct Enemy
{
	Cell cell;
	int type;       // 1 to 4
	int armor;
	int damage;
	bool alive;
};

struct SnipeResult
{
	bool hit;
	bool destroyed;
};

enum class EnemyStepKind
{
	NONE,
	MOVE,
	SNIPE
};

struct EnemyStep
{
	EnemyStepKind kind;
	Cell from;
	Cell to;
	bool hit;       // Snipe hit the player
	bool contact;   // Move ended on the player
};

struct AttackResult
{
	bool aimed;     // Target was in the area of effect
	bool hit;
	int launched;   // Fighters sent out
	int returned;   // Fighters that came back
	std::vector<Cell> blasts;
};

/**
 * @brief Complete rules and state of one campaign, free of any I/O.
 */
class Game
{
public:
	Game(int scenario, Difficulty difficulty, uint32_t seed);

	// Star map
	int MoveRange() const;
	bool CanMoveTo(Cell target) const;
	int MovePlayer(Cell target);
	int FindEnemy(Cell cell) const;
	int LiveEnemies() const;
	bool IsDefeated() const;
	bool HasWeapon(Weapon weapon) const;
	static int SnipeRange(Weapon weapon);
	static int BuildCost(Weapon weapon);
	SnipeResult Snipe(int enemy, Weapon weapon);
	bool Repair(int amount);
	bool ChargeBeam(int amount);
	bool Build(Weapon weapon, int count);

	// Enemy phase on the star map
	std::vector<int> EnemyGroup() const;
	EnemyStep StepEnemy(int enemy);
	void EndTurn();

	// Battle
	void StartBattle(int enemy);
	bool MoveInBattle(int dCol, int dRow);
	AttackResult PlayerAttack(Weapon weapon, int count);
	bool TryFlee();
	bool FinishIfDestroyed();
	bool EnemyWantsToMove();
	void MoveEnemyInBattle();
	Weapon ChooseEnemyWeapon();
	AttackResult EnemyAttack(Weapon weapon);

	// Persistence
	std::string Serialize() const;
	bool Deserialize(const std::string& text);

	int scenario;
	int tech;
	int beam;
	int damage;
	int efficiency;
	int year;
	int turn;
	std::array<int, STOCK_COUNT> stock;
	Cell player;
	std::vector<Enemy> enemies;

	int battleEnemy = -1;
	Cell battlePlayer = {0, 0};
	Cell battleTarget = {0, 0};

private:
	Cell PickEnemyMove(const Enemy& enemy);
	bool PlayerEvades();
	void HurtPlayer(int amount);
	std::vector<Cell> RollBlasts();

	int groupStart = 0;
	Rng rng;
};

#endif // SRC_CORE_GAME_H_
