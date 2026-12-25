#include "core/game.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace
{

constexpr int GROUP_SIZE = 7;
constexpr int TURNS_PER_YEAR = 12;
constexpr int BLAST_COUNT = 8;
constexpr int MAX_STOCK = 999;
const char SAVE_MAGIC[] = "MACROSS-SAVE";
constexpr int SAVE_VERSION = 1;

const int ARMOR_BY_TYPE[] = {0, 30, 55, 80, 120};
const int MOVE_BY_TYPE[] = {0, 5, 7, 10, 12};
const int SNIPE_RANGE_BY_TYPE[] = {0, 0, 3, 7, 12};
const int SNIPE_DODGE_BY_TYPE[] = {0, 0, 6, 5, 3};
const int TARGET_SIZE_BY_TYPE[] = {0, 8, 6, 5, 3};

/**
 * @brief Divide and round like CINT.
 * @param a Dividend, not negative.
 * @param b Divisor, positive.
 * @return Rounded quotient.
 */
int DivRound(int a, int b)
{
	return (2 * a + b) / (2 * b);
}

/**
 * @brief Keep a cell inside the star map.
 * @param cell Any cell.
 * @return Nearest cell on the map.
 */
Cell ClampToMap(Cell cell)
{
	return {std::clamp(cell.col, 0, MAP_COLS - 1),
		std::clamp(cell.row, 0, MAP_ROWS - 1)};
}

/**
 * @brief Tell whether a cell lies on the battlefield.
 * @param cell Any cell.
 * @return True if it is on the field.
 */
bool OnField(Cell cell)
{
	return cell.col >= 0 && cell.col < FIELD_COLS &&
		cell.row >= 0 && cell.row < FIELD_ROWS;
}

} // namespace

/**
 * @brief Start a new campaign.
 * @param scenario Scenario number, 1 to SCENARIO_COUNT.
 * @param difficulty Normal uses the magazine values, easy the later disk
 *        version's generous ones.
 * @param seed Random seed.
 */
Game::Game(int scenario, Difficulty difficulty, uint32_t seed) :
	scenario(scenario), tech(300), beam(50), damage(0),
	efficiency(MAX_EFFICIENCY), year(2008 + scenario), turn(0),
	stock({10, 5, 1, 10}), rng(seed)
{
	if (difficulty == Difficulty::EASY)
	{
		tech = MAX_TECH;
		beam = 100;
		stock = {20, 20, 20, 20};
	}
	const Scenario& data = GetScenario(scenario);
	player = CellFromPixel(data.playerX, data.playerY);
	for (const EnemyStart& start : data.enemies)
	{
		enemies.push_back({CellFromPixel(start.x, start.y), start.type,
			ARMOR_BY_TYPE[start.type], 0, true});
	}
}

/**
 * @brief Get how far the player may move this turn.
 * @return Range in cells, counted along rows and columns.
 */
int Game::MoveRange() const
{
	return DivRound(efficiency, 100);
}

/**
 * @brief Check whether a cell is within the player's move range.
 * @param target Cell to test.
 * @return True if the player can go there.
 */
bool Game::CanMoveTo(Cell target) const
{
	return ClampToMap(target) == target &&
		std::abs(target.col - player.col) +
		std::abs(target.row - player.row) <= MoveRange();
}

/**
 * @brief Move the player on the star map.
 * @param target Destination within range.
 * @return Index of the enemy found there, or -1.
 */
int Game::MovePlayer(Cell target)
{
	player = target;
	return FindEnemy(target);
}

/**
 * @brief Find a live enemy in a map cell.
 * @param cell Cell to search.
 * @return Enemy index, or -1 if there is none.
 */
int Game::FindEnemy(Cell cell) const
{
	for (size_t i = 0; i < enemies.size(); i++)
	{
		if (enemies[i].alive && enemies[i].cell == cell)
			return static_cast<int>(i);
	}
	return -1;
}

/**
 * @brief Count the enemies that are still alive.
 * @return Number of live enemies.
 */
int Game::LiveEnemies() const
{
	return static_cast<int>(std::count_if(enemies.begin(), enemies.end(),
		[](const Enemy& enemy) {
			return enemy.alive;
		}));
}

/**
 * @brief Tell whether the player's ship is destroyed.
 * @return True if the game is lost.
 */
bool Game::IsDefeated() const
{
	return damage >= 100;
}

/**
 * @brief Check whether a weapon can be used at all.
 * @param weapon Weapon to check.
 * @return True if there is stock or beam energy left.
 */
bool Game::HasWeapon(Weapon weapon) const
{
	return weapon == WEAPON_BEAM ? beam > 0 : stock[weapon] > 0;
}

/**
 * @brief Get the sniping range of a weapon.
 * @param weapon Any weapon but the Valkyrie.
 * @return Range in cells for each axis.
 */
int Game::SnipeRange(Weapon weapon)
{
	const int RANGES[] = {5, 3, 4, 0, 7};
	return RANGES[weapon];
}

/**
 * @brief Get the technical points needed to build one unit.
 * @param weapon Any weapon but the beam.
 * @return Cost of one unit.
 */
int Game::BuildCost(Weapon weapon)
{
	const int COSTS[] = {15, 20, 50, 60, 0};
	return COSTS[weapon];
}

/**
 * @brief Shoot at an enemy from the star map.
 *
 * A miss costs neither ammunition nor the turn, as in the original.
 *
 * @param enemy Index of a live enemy.
 * @param weapon Any weapon but the Valkyrie.
 * @return What happened to the target.
 */
SnipeResult Game::Snipe(int enemy, Weapon weapon)
{
	const int POWERS[] = {50, 80, 100, 0, 60};
	Enemy& target = enemies[enemy];

	int spread = TARGET_SIZE_BY_TYPE[target.type];
	if (efficiency < 200)
	{
		spread -= 2;
	}
	else if (efficiency < 400)
	{
		spread -= 1;
	}
	else if (efficiency < 600)
	{
		spread += 1;
	}
	else if (efficiency < 800)
	{
		spread += 2;
	}
	else
	{
		spread += 3;
	}
	int unlucky = 3 + rng.Roll(3);
	if (rng.Roll(spread) == unlucky)
		return {false, false};

	target.damage += DivRound(POWERS[weapon] * efficiency,
		32 * target.armor);
	if (weapon == WEAPON_BEAM)
	{
		beam = std::max(0, beam - rng.Roll(8));
	}
	else
	{
		stock[weapon]--;
	}
	if (target.damage >= 100)
		target.alive = false;
	return {true, !target.alive};
}

/**
 * @brief Repair the hull.
 * @param amount Damage to remove, at most the current damage.
 * @return False if there are not enough technical points.
 */
bool Game::Repair(int amount)
{
	if (amount * REPAIR_COST > tech)
		return false;
	damage -= amount;
	tech -= amount * REPAIR_COST;
	efficiency = std::min(MAX_EFFICIENCY, efficiency + amount);
	return true;
}

/**
 * @brief Charge the beam.
 * @param amount Energy to add, at most up to 100 in total.
 * @return False if there are not enough technical points.
 */
bool Game::ChargeBeam(int amount)
{
	if (amount > tech)
		return false;
	beam += amount;
	tech -= amount;
	return true;
}

/**
 * @brief Build weapons.
 * @param weapon Any weapon but the beam.
 * @param count Number of units.
 * @return False if there are not enough points or storage space.
 */
bool Game::Build(Weapon weapon, int count)
{
	if (count > MAX_STOCK - stock[weapon] ||
		count * BuildCost(weapon) > tech)
	{
		return false;
	}
	tech -= count * BuildCost(weapon);
	stock[weapon] += count;
	return true;
}

/**
 * @brief List the live enemies that act this turn.
 *
 * Enemies take turns in groups of seven to keep each phase short.
 *
 * @return Enemy indices in order.
 */
std::vector<int> Game::EnemyGroup() const
{
	std::vector<int> group;
	int end = std::min<int>(groupStart + GROUP_SIZE,
		static_cast<int>(enemies.size()));
	for (int i = groupStart; i < end; i++)
	{
		if (enemies[i].alive)
			group.push_back(i);
	}
	return group;
}

/**
 * @brief Choose where an enemy goes.
 * @param enemy Enemy about to move.
 * @return Destination on the map.
 */
Cell Game::PickEnemyMove(const Enemy& enemy)
{
	int range = MOVE_BY_TYPE[enemy.type];
	Cell to = enemy.cell;
	bool right = rng.Roll(1) == 1;
	int dCol = rng.Roll(range);
	to.col += right ? dCol : -dCol;
	bool up = rng.Roll(1) == 0;
	int dRow = rng.Roll(range);
	to.row += up ? -dRow : dRow;

	// The original only looks for the player when heading down
	int distance = std::abs(enemy.cell.col - player.col) +
		std::abs(enemy.cell.row - player.row);
	if (!up && distance <= range && rng.Roll(2) == 1)
		return player;

	to = ClampToMap(to);
	while (FindEnemy(to) >= 0)
	{
		switch (rng.Roll(4))
		{
		case 1:
			to.col--;
			break;
		case 2:
			to.row--;
			break;
		case 3:
			to.col++;
			break;
		case 4:
			to.row++;
			break;
		default:
			break;
		}
		to = ClampToMap(to);
	}
	return to;
}

/**
 * @brief Let one enemy act on the star map.
 * @param enemy Index of a live enemy.
 * @return What it did.
 */
EnemyStep Game::StepEnemy(int enemy)
{
	Enemy& unit = enemies[enemy];
	EnemyStep step = {EnemyStepKind::NONE, unit.cell, unit.cell,
		false, false};
	int choice = rng.Roll(5);
	if (choice == 1)
		return step;
	if (choice != 5)
	{
		step.kind = EnemyStepKind::MOVE;
		step.to = PickEnemyMove(unit);
		unit.cell = step.to;
		step.contact = step.to == player;
		return step;
	}

	int range = SNIPE_RANGE_BY_TYPE[unit.type];
	if (std::abs(unit.cell.col - player.col) >= range ||
		std::abs(unit.cell.row - player.row) >= range)
	{
		return step;
	}
	step.kind = EnemyStepKind::SNIPE;
	step.to = player;
	step.hit = rng.Roll(SNIPE_DODGE_BY_TYPE[unit.type]) != 2;
	if (step.hit)
	{
		damage = std::min(100,
			damage + DivRound(range * 1000, efficiency));
	}
	return step;
}

/**
 * @brief Finish the turn: earn points and advance the calendar.
 */
void Game::EndTurn()
{
	groupStart += GROUP_SIZE;
	if (groupStart >= static_cast<int>(enemies.size()))
		groupStart = 0;
	tech = std::min(MAX_TECH, tech + rng.Roll(30));
	turn++;
	if (turn >= TURNS_PER_YEAR)
	{
		turn = 0;
		year++;
	}
}

/**
 * @brief Set up a battle.
 * @param enemy Index of the enemy that was met.
 */
void Game::StartBattle(int enemy)
{
	battleEnemy = enemy;
	battlePlayer = {0, rng.Roll(FIELD_ROWS - 1)};
	battleTarget = {FIELD_COLS - 1, rng.Roll(FIELD_ROWS - 1)};
}

/**
 * @brief Move the player one cell on the battlefield.
 * @param dCol Column step.
 * @param dRow Row step.
 * @return False if the way is blocked.
 */
bool Game::MoveInBattle(int dCol, int dRow)
{
	Cell to = {battlePlayer.col + dCol, battlePlayer.row + dRow};
	if (!OnField(to) || to == battleTarget)
		return false;
	battlePlayer = to;
	return true;
}

/**
 * @brief Pick the cells hit by a bomb run.
 * @return Random field cells; one cell may come up more than once.
 */
std::vector<Cell> Game::RollBlasts()
{
	std::vector<Cell> blasts;
	while (blasts.size() < BLAST_COUNT)
	{
		Cell cell = {rng.Roll(FIELD_COLS), rng.Roll(FIELD_ROWS)};
		if (OnField(cell))
			blasts.push_back(cell);
	}
	return blasts;
}

/**
 * @brief Use a weapon in battle.
 * @param weapon Weapon that is available.
 * @param count Fighters to launch; ignored for other weapons.
 * @return Outcome for display.
 */
AttackResult Game::PlayerAttack(Weapon weapon, int count)
{
	Enemy& target = enemies[battleEnemy];
	AttackResult result = {true, false, 0, 0, {}};
	int before = target.damage;
	bool ahead = battleTarget.col > battlePlayer.col;

	switch (weapon)
	{
	case WEAPON_MISSILE:
		stock[weapon]--;
		if (rng.Roll(8 - target.type) != 5)
			target.damage += 4 + rng.Roll(10);
		break;
	case WEAPON_BOMB:
		stock[weapon]--;
		result.blasts = RollBlasts();
		for (const Cell& blast : result.blasts)
		{
			if (blast == battleTarget && rng.Roll(8) != 7)
				target.damage += 18 + rng.Roll(18);
		}
		break;
	case WEAPON_NAPALM:
		stock[weapon]--;
		result.aimed = ahead &&
			std::abs(battleTarget.row - battlePlayer.row) == 1;
		if (result.aimed && rng.Roll(8) != 7)
			target.damage += 8 + rng.Roll(12);
		break;
	case WEAPON_VALKYRIE:
		result.launched = count;
		result.returned = count;
		if (rng.Roll(8) != 7)
		{
			// Damage grows with the square of the squadron size
			for (int i = 0; i < count; i++)
			{
				target.damage += rng.Roll(8) * count;
			}
		}
		for (int i = 0; i < count; i++)
		{
			if (rng.Roll(1 + MoveRange()) == 1)
				result.returned--;
		}
		stock[weapon] -= result.launched - result.returned;
		break;
	case WEAPON_BEAM:
		beam = std::max(0, beam - rng.Roll(8));
		result.aimed = ahead && battleTarget.row == battlePlayer.row;
		if (result.aimed)
			target.damage += 10 + rng.Roll(50);
		break;
	default:
		break;
	}
	result.hit = target.damage > before;
	return result;
}

/**
 * @brief Try to leave the battle.
 * @return True if the player got away.
 */
bool Game::TryFlee()
{
	return rng.Roll(6 - enemies[battleEnemy].type) == 2;
}

/**
 * @brief Remove the battle enemy if it has taken enough damage.
 * @return True if it was destroyed.
 */
bool Game::FinishIfDestroyed()
{
	Enemy& target = enemies[battleEnemy];
	if (target.damage < 100)
		return false;
	target.alive = false;
	return true;
}

/**
 * @brief Decide between moving and attacking for the enemy.
 * @return True if the enemy moves.
 */
bool Game::EnemyWantsToMove()
{
	int choice = 0;
	while (choice == 0)
	{
		choice = rng.Roll(4);
	}
	return choice == 2;
}

/**
 * @brief Move the enemy one cell in a random free direction.
 */
void Game::MoveEnemyInBattle()
{
	const Cell STEPS[] = {{0, 0}, {-1, 0}, {0, -1}, {1, 0}, {0, 1}};
	while (true)
	{
		const Cell& step = STEPS[rng.Roll(4)];
		Cell to = {battleTarget.col + step.col,
			battleTarget.row + step.row};
		if (to == battleTarget || to == battlePlayer || !OnField(to))
			continue;
		battleTarget = to;
		return;
	}
}

/**
 * @brief Pick the enemy's weapon; stronger types have more to choose from.
 * @return Weapon to use.
 */
Weapon Game::ChooseEnemyWeapon()
{
	const Weapon WEAPONS[] = {WEAPON_BEAM, WEAPON_BEAM, WEAPON_MISSILE,
		WEAPON_BOMB, WEAPON_NAPALM, WEAPON_VALKYRIE};
	int choice = 0;
	while (choice == 0)
	{
		choice = rng.Roll(1 + enemies[battleEnemy].type);
	}
	return WEAPONS[choice];
}

/**
 * @brief Check whether the player dodges; efficiency improves the odds.
 * @return True if the attack misses.
 */
bool Game::PlayerEvades()
{
	return rng.Roll(14 - efficiency / 100) == 3;
}

/**
 * @brief Damage the player and lower the efficiency accordingly.
 * @param amount Damage points.
 */
void Game::HurtPlayer(int amount)
{
	damage += amount;
	efficiency = std::max(MIN_EFFICIENCY,
		efficiency - rng.Roll(damage * 8));
	damage = std::min(100, damage);
}

/**
 * @brief Let the enemy attack in battle.
 * @param weapon Weapon from ChooseEnemyWeapon().
 * @return Outcome for display.
 */
AttackResult Game::EnemyAttack(Weapon weapon)
{
	int type = enemies[battleEnemy].type;
	int power = type * type;
	int amount = 0;
	AttackResult result = {true, false, 0, 0, {}};
	bool ahead = battlePlayer.col < battleTarget.col;

	switch (weapon)
	{
	case WEAPON_BEAM:
		result.aimed = ahead && battlePlayer.row == battleTarget.row;
		if (result.aimed)
		{
			result.hit = true;
			amount = rng.Roll(20) * type;
		}
		break;
	case WEAPON_MISSILE:
		result.hit = !PlayerEvades();
		if (result.hit)
			amount = power + rng.Roll(9);
		break;
	case WEAPON_BOMB:
		result.blasts = RollBlasts();
		for (const Cell& blast : result.blasts)
		{
			if (blast == battlePlayer && rng.Roll(8) != 7)
			{
				result.hit = true;
				amount += 10 + power + rng.Roll(20);
			}
		}
		break;
	case WEAPON_NAPALM:
		result.aimed = ahead &&
			std::abs(battlePlayer.row - battleTarget.row) == 1;
		result.hit = result.aimed && !PlayerEvades();
		if (result.hit)
		{
			amount = std::max(0,
				power + rng.Roll(18) - efficiency / 100);
		}
		break;
	case WEAPON_VALKYRIE:
		result.launched = 1 + rng.Roll(type * 7);
		result.returned = result.launched;
		result.hit = !PlayerEvades();
		if (result.hit)
			amount = 2 + rng.Roll((power + 3) * result.launched);
		{
			int risk = 8 - rng.Roll(type);
			for (int i = 0; i < result.launched; i++)
			{
				if (rng.Roll(risk) == 2)
					result.returned--;
			}
		}
		break;
	default:
		break;
	}
	if (result.hit)
		HurtPlayer(amount);
	return result;
}

/**
 * @brief Write the campaign as text.
 * @return Save file contents.
 */
std::string Game::Serialize() const
{
	std::ostringstream out;
	out << SAVE_MAGIC << ' ' << SAVE_VERSION << '\n';
	out << scenario << ' ' << tech << ' ' << beam << ' ' << damage << ' '
		<< efficiency << ' ' << year << ' ' << turn << ' '
		<< groupStart << '\n';
	for (int count : stock)
	{
		out << count << ' ';
	}
	out << player.col << ' ' << player.row << '\n';
	for (const Enemy& enemy : enemies)
	{
		out << enemy.cell.col << ' ' << enemy.cell.row << ' '
			<< enemy.damage << ' ' << (enemy.alive ? 1 : 0) << '\n';
	}
	return out.str();
}

/**
 * @brief Restore a campaign; the state is unchanged on failure.
 * @param text Save file contents.
 * @return False if the text is not a valid save.
 */
bool Game::Deserialize(const std::string& text)
{
	std::istringstream in(text);
	std::string magic;
	int version = 0;
	int number = 0;
	in >> magic >> version >> number;
	if (!in || magic != SAVE_MAGIC || version != SAVE_VERSION ||
		number < 1 || number > SCENARIO_COUNT)
	{
		return false;
	}

	Game loaded(number, Difficulty::NORMAL, 0);
	loaded.rng = rng;
	in >> loaded.tech >> loaded.beam >> loaded.damage
		>> loaded.efficiency >> loaded.year >> loaded.turn
		>> loaded.groupStart;
	bool valid = true;
	for (int& count : loaded.stock)
	{
		in >> count;
		valid = valid && count >= 0 && count <= MAX_STOCK;
	}
	in >> loaded.player.col >> loaded.player.row;
	valid = valid && ClampToMap(loaded.player) == loaded.player;
	for (Enemy& enemy : loaded.enemies)
	{
		int alive = 0;
		in >> enemy.cell.col >> enemy.cell.row >> enemy.damage >> alive;
		enemy.alive = alive == 1;
		valid = valid && ClampToMap(enemy.cell) == enemy.cell &&
			enemy.damage >= 0 && (!enemy.alive || enemy.damage < 100);
	}
	valid = valid && !in.fail() &&
		loaded.tech >= 0 && loaded.tech <= MAX_TECH &&
		loaded.beam >= 0 && loaded.beam <= 100 &&
		loaded.damage >= 0 && loaded.damage < 100 &&
		loaded.efficiency >= MIN_EFFICIENCY &&
		loaded.efficiency <= MAX_EFFICIENCY &&
		loaded.year >= 0 && loaded.year <= 9999 &&
		loaded.turn >= 0 && loaded.turn < TURNS_PER_YEAR &&
		loaded.groupStart >= 0 &&
		loaded.groupStart < static_cast<int>(loaded.enemies.size());
	if (!valid)
		return false;
	*this = loaded;
	return true;
}
