#ifndef SRC_CORE_SCENARIO_H_
#define SRC_CORE_SCENARIO_H_

#include <vector>

constexpr int SCENARIO_COUNT = 4;

// Star map size in cells
constexpr int MAP_COLS = 25;
constexpr int MAP_ROWS = 24;

struct Cell
{
	int col;
	int row;
};

/**
 * @brief Compare two cells.
 * @param a First cell.
 * @param b Second cell.
 * @return True if both are the same cell.
 */
inline bool operator==(const Cell& a, const Cell& b)
{
	return a.col == b.col && a.row == b.row;
}

struct EnemyStart
{
	int x;      // Pixel position used by the original listing
	int y;
	int type;   // 1 to 4, shown as A to D
};

struct Scenario
{
	const char* name;
	int playerX;
	int playerY;
	std::vector<EnemyStart> enemies;
};

const Scenario& GetScenario(int number);
Cell CellFromPixel(int x, int y);

#endif // SRC_CORE_SCENARIO_H_
