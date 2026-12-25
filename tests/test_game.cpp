// Headless checks: rule properties, save files and long random play.
#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "classic/classic_mode.h"
#include "core/game.h"
#include "enhanced/enhanced_mode.h"

namespace
{

constexpr int SEEDS = 20;           // Random games for each mode

int failures = 0;

/**
 * @brief Record a failed check.
 * @param ok Condition that must hold.
 * @param what Description printed on failure.
 */
void Check(bool ok, const char* what)
{
	if (!ok)
	{
		failures++;
		std::printf("FAILED: %s\n", what);
	}
}

/**
 * @brief Write the canvas as a PGM image.
 * @param canvas Canvas to save.
 * @param path Output file.
 */
void SaveImage(const Canvas& canvas, const std::string& path)
{
	FILE* file = std::fopen(path.c_str(), "wb");
	if (file == nullptr)
		return;
	std::fprintf(file, "P5\n%d %d\n255\n", CANVAS_WIDTH, CANVAS_HEIGHT);
	for (uint8_t pixel : canvas.Pixels())
	{
		std::fputc(pixel != 0 ? 255 : 0, file);
	}
	std::fclose(file);
}

/**
 * @brief Check the random source against the CINT(RND*n) distribution.
 */
void TestRng()
{
	Rng rng(1);
	int counts[5] = {};
	for (int i = 0; i < 80000; i++)
	{
		int value = rng.Roll(4);
		Check(value >= 0 && value <= 4, "roll in range");
		counts[value]++;
	}
	Check(counts[0] > 9000 && counts[0] < 11000, "low end is half");
	Check(counts[2] > 19000 && counts[2] < 21000, "middle is full");
	Check(counts[4] > 9000 && counts[4] < 11000, "high end is half");
	Check(rng.Roll(0) == 0, "empty roll");
}

/**
 * @brief Check starting values, costs and ranges.
 */
void TestMapRules()
{
	const int COUNTS[] = {14, 18, 22, 28};
	for (int i = 1; i <= SCENARIO_COUNT; i++)
	{
		Game game(i, Difficulty::NORMAL, 1);
		Check(game.LiveEnemies() == COUNTS[i - 1], "enemy count");
		Check(game.year == 2008 + i, "starting year");
		Check(game.tech == 300 && game.beam == 50, "starting supply");
		Check(game.MoveRange() == 10, "starting range");
		Check(game.EnemyGroup().size() == 7, "group size");
	}

	Game game(1, Difficulty::NORMAL, 1);
	Check(!game.Build(WEAPON_VALKYRIE, 6), "cannot afford six");
	Check(game.Build(WEAPON_VALKYRIE, 5) && game.tech == 0 &&
		game.stock[WEAPON_VALKYRIE] == 15, "can afford five");
	Check(!game.ChargeBeam(1), "no points left");
	game.tech = 100;
	game.damage = 40;
	game.efficiency = 990;
	Check(!game.Repair(34), "repair costs three each");
	Check(game.Repair(30) && game.damage == 10 && game.tech == 10 &&
		game.efficiency == MAX_EFFICIENCY, "repair");

	// Every enemy must stay reachable however many were destroyed
	game.enemies[0].alive = false;
	game.enemies[1].alive = false;
	Check(game.FindEnemy(game.enemies[13].cell) == 13, "last enemy");
	Check(game.FindEnemy(game.enemies[0].cell) == -1, "dead enemy");
	while (game.enemies[13].alive)
	{
		game.tech = 0;
		game.stock[WEAPON_NAPALM] = 9;
		game.Snipe(13, WEAPON_NAPALM);
	}
	Check(game.LiveEnemies() == 11, "sniped enemy is gone");
	for (int i = 0; i < 12; i++)
	{
		game.EndTurn();
	}
	Check(game.year == 2010 && game.turn == 0, "twelve turns a year");
}

/**
 * @brief Check aiming rules in battle.
 */
void TestBattleRules()
{
	Game game(4, Difficulty::EASY, 3);
	game.StartBattle(2);
	Check(game.battlePlayer.col == 0 &&
		game.battleTarget.col == FIELD_COLS - 1, "battle positions");
	for (int i = 0; i < 2000; i++)
	{
		game.beam = 100;
		game.damage = 0;
		game.efficiency = 1000;
		game.enemies[2].damage = 0;
		game.stock = {9, 9, 9, 9};
		game.battlePlayer = {2, 2};

		game.battleTarget = {4, 2};
		Check(game.PlayerAttack(WEAPON_BEAM, 0).hit, "beam ahead");
		Check(!game.PlayerAttack(WEAPON_NAPALM, 0).hit, "napalm row");
		Check(!game.EnemyAttack(WEAPON_NAPALM).hit, "enemy napalm row");
		game.battleTarget = {0, 2};
		Check(!game.PlayerAttack(WEAPON_BEAM, 0).hit, "beam behind");
		Check(!game.EnemyAttack(WEAPON_BEAM).hit, "enemy beam behind");
		game.battleTarget = {3, 2};
		game.MoveEnemyInBattle();
		Check(!(game.battleTarget == game.battlePlayer) &&
			game.battleTarget.col < FIELD_COLS, "enemy move");
		AttackResult result = game.PlayerAttack(WEAPON_VALKYRIE, 5);
		Check(result.returned >= 0 && result.returned <= 5 &&
			game.stock[WEAPON_VALKYRIE] == 4 + result.returned,
			"fighters return");
	}
}

/**
 * @brief Measure how often an enemy missile misses.
 * @param efficiency Player efficiency.
 * @return Share of misses in percent.
 */
int EvasionPercent(int efficiency)
{
	Game game(1, Difficulty::NORMAL, 5);
	game.StartBattle(0);
	int misses = 0;
	for (int i = 0; i < 20000; i++)
	{
		game.damage = 0;
		game.efficiency = efficiency;
		if (!game.EnemyAttack(WEAPON_MISSILE).hit)
			misses++;
	}
	return misses / 200;
}

/**
 * @brief Check that saving round-trips and bad files are refused.
 */
void TestSave()
{
	Game game(3, Difficulty::EASY, 9);
	game.enemies[4].alive = false;
	game.enemies[4].damage = 120;
	for (int i = 0; i < 5; i++)
	{
		game.EndTurn();
	}
	std::string text = game.Serialize();
	Game other(1, Difficulty::NORMAL, 1);
	std::string before = other.Serialize();
	Check(!other.Deserialize(""), "empty file");
	Check(!other.Deserialize(text.substr(0, text.size() / 2)),
		"truncated file");
	Check(!other.Deserialize("MACROSS-SAVE 1\n9 0 0 0 0 0 0 0\n"),
		"bad scenario");
	Check(other.Serialize() == before, "unchanged after failure");
	Check(other.Deserialize(text) && other.Serialize() == text,
		"round trip");
}

/**
 * @brief Play with random keys, saving a picture now and then.
 * @param seed Seed for the keys and the game.
 * @param keyCount Number of keys before stopping.
 * @param enhanced Play the enhanced mode instead of the classic one.
 * @param imageFolder Folder for pictures, or an empty string.
 */
void RandomPlay(uint32_t seed, int keyCount, bool enhanced,
	const std::string& imageFolder)
{
	const int KEYS[] = {KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_LEFT,
		KEY_ENTER, KEY_ENTER, KEY_ENTER, '1', '2', '3', '4', '5',
		'y', 'n', KEY_ESCAPE, KEY_BACKSPACE, '0'};
	std::mt19937 engine(seed);
	App app;
	Painter painter(nullptr);
	ArtSet art(painter);
	int count = 0;
	app.SetKeySource([&]() {
		if (!imageFolder.empty() && count % 10 == 0)
		{
			char name[32];
			std::snprintf(name, sizeof(name), "/%05d.pgm", count);
			SaveImage(app.canvas, imageFolder + name);
		}
		if (count++ >= keyCount)
			throw QuitRequest();
		return KEYS[engine() % (sizeof(KEYS) / sizeof(KEYS[0]))];
	});
	try
	{
		while (true)
		{
			if (enhanced)
			{
				EnhancedMode mode(app, painter, art, engine());
				mode.Run();
			}
			else
			{
				ClassicMode mode(app, engine());
				mode.Run();
			}
		}
	}
	catch (const QuitRequest&)
	{
		// Out of keys
	}
}

} // namespace

/**
 * @brief Run all checks.
 * @param argc Argument count.
 * @param argv Optional folder that receives pictures of random play.
 * @return 0 if everything passed.
 */
int main(int argc, char* argv[])
{
	TestRng();
	TestMapRules();
	TestBattleRules();
	TestSave();
	int high = EvasionPercent(1000);
	int low = EvasionPercent(100);
	std::printf("evasion: %d%% at 1000, %d%% at 100\n", high, low);
	Check(high >= 23 && high <= 27 && low >= 6 && low <= 9, "evasion");
	// Leave half of the processor to the user
	std::atomic<int> next = 0;
	std::vector<std::thread> workers;
	unsigned count = std::max(2u, std::thread::hardware_concurrency() / 2);
	for (unsigned i = 0; i < count; i++)
	{
		workers.emplace_back([&next]() {
			for (int job = next++; job < 2 * SEEDS; job = next++)
			{
				RandomPlay(job / 2, 20000, job % 2 == 1, "");
			}
		});
	}
	for (std::thread& worker : workers)
	{
		worker.join();
	}
	if (argc > 1)
		RandomPlay(77, 1500, false, argv[1]);
	std::printf("%s\n", failures == 0 ? "all passed" : "FAILED");
	return failures == 0 ? 0 : 1;
}
