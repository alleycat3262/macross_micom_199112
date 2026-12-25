#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <random>

#include "enhanced/enhanced_mode.h"

namespace
{

constexpr float MAP_LEFT = 260;
constexpr float MAP_TOP = 20;
constexpr float MAP_CELL_WIDTH = 40;
constexpr float MAP_CELL_HEIGHT = 24;
constexpr float FIELD_LEFT = 40;
constexpr float FIELD_TOP = 12;
constexpr float FIELD_CELL_WIDTH = 200;
constexpr float FIELD_CELL_HEIGHT = 80;
constexpr float SHIP_UNIT = 2;
constexpr float ICON_UNIT = 0.4f;
constexpr float TEXT = 24;          // Normal text height
constexpr float LINE = 30;          // Distance between lines
constexpr float BIG = 32;

const SDL_FRect WHOLE = {0, 0, SCENE_WIDTH, SCENE_HEIGHT};
const Rgb PANEL_BLUE = {0.03f, 0.06f, 0.14f};
const Rgb BORDER = {0.30f, 0.55f, 0.85f};
const Rgb TITLE_GOLD = {1.0f, 0.82f, 0.45f};
const Rgb SELECTED = {0.16f, 0.38f, 0.72f};
const Rgb DIM = {0.45f, 0.50f, 0.58f};
const Rgb GREEN = {0.30f, 0.80f, 0.45f};
const Rgb CYAN = {0.25f, 0.65f, 0.95f};
const Rgb AMBER = {0.95f, 0.70f, 0.25f};
const Rgb DANGER = {0.95f, 0.30f, 0.22f};
const Rgb BLACK = {0, 0, 0};

// Halo colors on the star map, matching the hulls
const Rgb UNIT_COLORS[SHIP_COUNT] = {{0.30f, 0.65f, 1.0f},
	{0.35f, 0.85f, 0.35f}, {1.0f, 0.65f, 0.25f}, {0.80f, 0.45f, 0.95f},
	{1.0f, 0.25f, 0.25f}};

/**
 * @brief Swing between 0 and 1.
 * @param now Clock in milliseconds.
 * @param period Length of one swing in milliseconds.
 * @return Current value.
 */
float Pulse(uint64_t now, int period)
{
	float part = static_cast<float>(now % period) / period;
	return 0.5f + 0.5f * std::sin(part * 6.2832f);
}

/**
 * @brief Pick the color of a hull bar.
 * @param hull Remaining strength in percent.
 * @return Green, amber or red.
 */
Rgb HullColor(int hull)
{
	return hull > 60 ? GREEN : hull > 30 ? AMBER : DANGER;
}

} // namespace

/**
 * @brief Get the center of a star map cell.
 * @param cell Map cell.
 * @return Position on the screen.
 */
Point MapPoint(Cell cell)
{
	return {MAP_LEFT + (cell.col + 0.5f) * MAP_CELL_WIDTH,
		MAP_TOP + (cell.row + 0.5f) * MAP_CELL_HEIGHT};
}

/**
 * @brief Get the center of a battlefield cell.
 * @param cell Field cell.
 * @return Position on the screen.
 */
Point FieldPoint(Cell cell)
{
	return {FIELD_LEFT + (cell.col + 0.5f) * FIELD_CELL_WIDTH,
		FIELD_TOP + (cell.row + 0.5f) * FIELD_CELL_HEIGHT};
}

/**
 * @brief Get the Korean name of a weapon.
 * @param weapon Weapon.
 * @return Name.
 */
std::string WeaponName(Weapon weapon)
{
	const char* const NAMES[] = {"미사일", "폭탄", "네이팜", "발키리",
		"빔"};
	return NAMES[weapon];
}

/**
 * @brief Get the Korean name of a scenario.
 * @param number Scenario number, 1 to SCENARIO_COUNT.
 * @return Name.
 */
const char* ScenarioTitle(int number)
{
	const char* const NAMES[SCENARIO_COUNT] = {"젠트라디의 전설",
		"갑작스러운 기습", "사랑의 메아리", "최후의 결전"};
	return NAMES[number - 1];
}

/**
 * @brief Get the state that may be shown at the moment.
 * @return The game, or its state before the current attack.
 */
const Game& EnhancedMode::Shown() const
{
	return frozen ? *frozen : *game;
}

/**
 * @brief Draw one frame.
 */
void EnhancedMode::Draw()
{
	effects.Update(app.Now());
	painter.SetShake(effects.Shake());
	switch (screen)
	{
	case Screen::TITLE:
		DrawTitle();
		break;
	case Screen::MAP:
		DrawMap();
		break;
	case Screen::BATTLE:
		DrawBattle();
		break;
	case Screen::ENDING:
		DrawEnding();
		break;
	case Screen::GAME_OVER:
		DrawGameOver();
		break;
	default:
		break;
	}
	painter.SetShake({0, 0});
	if (fade > 0)
		painter.Fill(WHOLE, BLACK, fade);
}

/**
 * @brief Draw an empty box.
 * @param area Rectangle.
 */
void EnhancedMode::DrawBox(const SDL_FRect& area)
{
	painter.Fill(area, PANEL_BLUE, 0.86f);
	painter.Fill({area.x, area.y, area.w, 6}, BORDER, 0.25f);
	painter.Frame(area, BORDER, 0.75f);
}

/**
 * @brief Draw the message box with its menu or number.
 * @param area Rectangle.
 */
void EnhancedMode::DrawPanel(const SDL_FRect& area)
{
	DrawBox(area);
	float x = area.x + 18;
	float y = area.y + 12;
	painter.Text(x, y, TEXT, panel.title, TITLE_GOLD);
	y += LINE + 2;

	// Long menus use two columns in a low box
	int count = static_cast<int>(panel.items.size());
	int rows = std::max(1, static_cast<int>(
		(area.y + area.h - 6 - y) / LINE));
	int columns = (count + rows - 1) / rows;
	float width = (area.w - 24) / std::max(columns, 1);
	for (int i = 0; i < count; i++)
	{
		SDL_FRect row = {area.x + 12 + i / rows * width,
			y + i % rows * LINE - 2, width - 4, LINE - 2};
		bool active = i == panel.selected;
		if (active)
		{
			painter.Fill(row, SELECTED,
				0.65f + 0.35f * Pulse(app.Now(), 1200));
		}
		const Item& item = panel.items[i];
		Rgb color = item.enabled ? WHITE : DIM;
		painter.Text(row.x + 6, row.y + 2, TEXT,
			std::to_string(i + 1) + " " + item.text, color);
	}
	y += (count > 0 ? std::min(count, rows) : 0) * LINE;
	for (const std::string& line : panel.lines)
	{
		painter.Text(x, y, TEXT, line);
		y += LINE;
	}
	if (panel.maximum > 0)
	{
		SDL_FRect bar = {x, y + 12, area.w - 190, 14};
		float part = static_cast<float>(panel.number) / panel.maximum;
		painter.Fill(bar, BLACK, 0.6f);
		painter.Fill({bar.x, bar.y, bar.w * part, bar.h}, CYAN);
		painter.Frame(bar, BORDER);
		std::string text = std::to_string(panel.number) + "/" +
			std::to_string(panel.maximum);
		painter.Text(bar.x + bar.w + 14, y + 6, TEXT, text, TITLE_GOLD);
		y += LINE + 8;
		painter.Text(x, y, TEXT, "좌우 1, 상하 10, 숫자 입력", DIM);
	}
}

/**
 * @brief Draw a named gauge.
 * @param x Left edge.
 * @param y Top edge.
 * @param width Width including the name and the number.
 * @param name Label of up to two Hangul characters.
 * @param value Current value.
 * @param maximum Value of a full bar.
 * @param color Bar color.
 */
void EnhancedMode::DrawBar(float x, float y, float width,
	const std::string& name, int value, int maximum, Rgb color)
{
	painter.Text(x, y, TEXT, name);
	SDL_FRect bar = {x + 60, y + 4, width - 124, 16};
	float part = std::clamp(static_cast<float>(value) / maximum,
		0.0f, 1.0f);
	painter.Fill(bar, BLACK, 0.6f);
	painter.Fill({bar.x, bar.y, bar.w * part, bar.h}, color);
	painter.Fill({bar.x, bar.y, bar.w * part, bar.h / 2}, WHITE, 0.18f);
	painter.Frame(bar, BORDER, 0.6f);
	std::string text = std::to_string(value);
	painter.Text(x + width - Painter::TextWidth(TEXT, text), y, TEXT,
		text);
}

/**
 * @brief Draw the title screen.
 */
void EnhancedMode::DrawTitle()
{
	uint64_t now = app.Now();
	painter.Draw(art.space, WHOLE);
	art.DrawPlanet(painter, 1, {1130, 720}, 330);
	float sway = std::sin(now * 0.0007f) * 10;
	painter.TextCentered(SCENE_WIDTH / 2, 40, TEXT,
		"월간 마이컴 1991년 12월호", {0.7f, 0.8f, 0.95f});
	painter.Draw(art.logo, {SCENE_WIDTH / 2 - 540, 14, 1080, 256});

	bool menu = !panel.items.empty() || !panel.title.empty();
	Point ship = {menu ? 330.0f : 600.0f, 470 + sway};
	art.DrawShip(painter, 0, ship, menu ? 5.6f : 7.0f);
	if (menu)
	{
		DrawPanel({690, 330, 540, 240});
	}
	else if (inputRow)
	{
		painter.TextCentered(SCENE_WIDTH / 2, 690, BIG,
			"아무 키나 누르십시오", WHITE,
			0.35f + 0.65f * Pulse(now, 1800));
	}
	painter.TextCentered(SCENE_WIDTH / 2, 756, TEXT,
		"원작 정도진 (Monoeye software, 1990)", {0.6f, 0.68f, 0.8f});
}

/**
 * @brief Draw the star map screen.
 */
void EnhancedMode::DrawMap()
{
	const Game& state = Shown();
	uint64_t now = app.Now();
	painter.Draw(art.space, WHOLE);
	SDL_FRect map = {MAP_LEFT, MAP_TOP, MAP_COLS * MAP_CELL_WIDTH,
		MAP_ROWS * MAP_CELL_HEIGHT};
	painter.Fill(map, BLACK, 0.25f);
	for (int col = 1; col < MAP_COLS; col++)
	{
		painter.Fill({map.x + col * MAP_CELL_WIDTH, map.y, 1, map.h},
			BORDER, 0.16f);
	}
	for (int row = 1; row < MAP_ROWS; row++)
	{
		painter.Fill({map.x, map.y + row * MAP_CELL_HEIGHT, map.w, 1},
			BORDER, 0.16f);
	}
	painter.Frame({map.x - 4, map.y - 4, map.w + 8, map.h + 8}, BORDER,
		0.8f);

	if (cursorVisible)
	{
		for (int row = 0; row < MAP_ROWS; row++)
		{
			for (int col = 0; col < MAP_COLS; col++)
			{
				int dCol = std::abs(col - state.player.col);
				int dRow = std::abs(row - state.player.row);
				int distance = cursorDiamond ? dCol + dRow :
					std::max(dCol, dRow);
				if (distance > cursorRange)
					continue;
				Point at = MapPoint({col, row});
				painter.Fill({at.x - 19, at.y - 11, 39, 23},
					cursorDiamond ? CYAN : DANGER, 0.17f);
			}
		}
	}

	auto drawUnit = [&](int picture, Point at) {
		float beat = 0.45f + 0.25f * Pulse(now + picture * 300, 1600);
		painter.Glow(at, 30, 18, UNIT_COLORS[picture], beat);
		art.DrawShip(painter, picture, at, ICON_UNIT);
	};
	for (size_t i = 0; i < state.enemies.size(); i++)
	{
		const Enemy& enemy = state.enemies[i];
		if (enemy.alive)
		{
			drawUnit(enemy.type, static_cast<int>(i) == glider ?
				gliderAt : MapPoint(enemy.cell));
		}
	}
	Point player = glider == -1 ? gliderAt : MapPoint(state.player);
	painter.Ring(player, 24 + 8 * Pulse(now, 1400), UNIT_COLORS[0], 0.6f);
	drawUnit(0, player);

	if (cursorVisible)
	{
		Point at = MapPoint(cursor);
		float grow = 2 * Pulse(now, 700);
		painter.Frame({at.x - 21 - grow, at.y - 13 - grow,
			42 + 2 * grow, 26 + 2 * grow}, TITLE_GOLD);
	}
	if (shotPower > 0)
	{
		painter.Beam(shotFrom, shotTo, 16, shotColor, shotPower);
		painter.Beam(shotFrom, shotTo, 5, WHITE, shotPower);
	}
	effects.Draw(painter);
	DrawMapStatus();
	DrawPanel({768, 612, 496, 176});
}

/**
 * @brief Draw the boxes around the star map.
 */
void EnhancedMode::DrawMapStatus()
{
	const Game& state = Shown();
	const char* const ITEMS[] = {"이동", "수리", "저격", "생산", "설정"};
	SDL_FRect menu = {16, 16, 224, 290};
	DrawBox(menu);
	painter.Text(34, 30, TEXT, "명령", TITLE_GOLD);
	for (int i = 0; i < 5; i++)
	{
		SDL_FRect row = {28, 70.0f + i * 45, 200, 40};
		if (i == menuItem)
		{
			painter.Fill(row, SELECTED, menuActive ?
				0.65f + 0.35f * Pulse(app.Now(), 1200) : 0.35f);
		}
		painter.Text(row.x + 12, row.y + 4, BIG,
			std::to_string(i + 1) + " " + ITEMS[i]);
	}

	DrawBox({16, 318, 224, 282});
	painter.Text(34, 334, TEXT, "작전 상황", TITLE_GOLD);
	painter.Text(34, 374, BIG, std::to_string(state.year) + "년");
	painter.Text(34, 412, BIG, std::to_string(state.turn + 1) + "월");
	painter.Text(34, 462, TEXT, "남은 적함");
	std::string left = std::to_string(state.LiveEnemies());
	painter.Text(34, 492, 64, left, UNIT_COLORS[4]);
	painter.Text(34 + Painter::TextWidth(64, left) + 8, 520, BIG, "척");

	DrawBox({16, 612, 340, 176});
	painter.Text(34, 624, TEXT, "무기", TITLE_GOLD);
	for (int i = 0; i < STOCK_COUNT; i++)
	{
		float y = 658 + i * LINE;
		std::string count = std::to_string(state.stock[i]);
		painter.Text(34, y, TEXT, WeaponName(static_cast<Weapon>(i)));
		painter.Text(338 - Painter::TextWidth(TEXT, count), y, TEXT,
			count);
	}

	DrawBox({372, 612, 380, 176});
	painter.Text(390, 624, TEXT, "마크로스", TITLE_GOLD);
	std::string tech = "기술력 " + std::to_string(state.tech);
	painter.Text(734 - Painter::TextWidth(TEXT, tech), 624, TEXT, tech);
	int hull = 100 - state.damage;
	DrawBar(390, 664, 344, "선체", hull, 100, HullColor(hull));
	DrawBar(390, 700, 344, "효율", state.efficiency, MAX_EFFICIENCY,
		AMBER);
	DrawBar(390, 736, 344, "빔", state.beam, 100, CYAN);
}

/**
 * @brief Draw the battle screen.
 */
void EnhancedMode::DrawBattle()
{
	const Game& state = Shown();
	uint64_t now = app.Now();
	painter.Draw(art.space, {-20, -20, SCENE_WIDTH + 40,
		SCENE_HEIGHT + 40}, 0.9f, scenery % 2 == 1);
	std::minstd_rand random(scenery + 1);
	int planets = 1 + random() % 2;
	int kind = random() % PLANET_COUNT;
	for (int i = 0; i < planets; i++)
	{
		float x = 200.0f + random() % 880;
		float y = 60.0f + random() % 380;
		float radius = i == 0 ? 90.0f + random() % 90 :
			30.0f + random() % 30;
		art.DrawPlanet(painter, (kind + i) % PLANET_COUNT, {x, y},
			radius);
	}
	painter.Fill({0, 0, SCENE_WIDTH, SCENE_HEIGHT}, BLACK, 0.18f);
	for (int col = 1; col < FIELD_COLS; col++)
	{
		for (int row = 1; row < FIELD_ROWS; row++)
		{
			float x = FIELD_LEFT + col * FIELD_CELL_WIDTH;
			float y = FIELD_TOP + row * FIELD_CELL_HEIGHT;
			painter.Fill({x - 7, y, 15, 1}, BORDER, 0.8f);
			painter.Fill({x, y - 7, 1, 15}, BORDER, 0.8f);
		}
	}

	const Enemy& enemy = state.enemies[state.battleEnemy];
	auto drawShip = [&](int picture, Point at, float alpha) {
		if (alpha <= 0)
			return;
		float sway = std::sin(now * 0.0016f + picture * 2) * 2.5f;
		float rear = picture == 0 ? -1.0f : 1.0f;
		at.y += sway;
		painter.Glow({at.x + rear * 100, at.y + 4},
			26 + 8 * Pulse(now, 170), 9, UNIT_COLORS[picture],
			alpha * 0.7f);
		art.DrawShip(painter, picture, at, SHIP_UNIT, alpha);
	};
	drawShip(enemy.type, enemyAt, enemyAlpha);
	drawShip(0, playerAt, playerAlpha);
	for (const Flyer& flyer : flyers)
	{
		if (flyer.visible)
		{
			art.DrawShip(painter, flyer.picture, flyer.at, flyer.unit, 1,
				flyer.mirrored, flyer.angle);
		}
	}
	if (shotPower > 0)
	{
		bool squadron = !flyers.empty();
		float width = (squadron ? 10.0f : 44.0f) * shotPower;
		painter.Beam(shotFrom, shotTo, width, shotColor, 1);
		painter.Beam(shotFrom, shotTo, width * 0.3f, WHITE, 1);
		if (!squadron)
			painter.Glow(shotFrom, 50, 36, shotColor, shotPower);
	}
	effects.Draw(painter);
	DrawBattleStatus();
	DrawPanel({392, 512, 496, 276});
}

/**
 * @brief Draw the state of both ships in battle.
 */
void EnhancedMode::DrawBattleStatus()
{
	const Game& state = Shown();
	DrawBox({16, 512, 360, 276});
	painter.Text(34, 524, TEXT, "마크로스", TITLE_GOLD);
	int hull = 100 - state.damage;
	DrawBar(34, 560, 324, "선체", hull, 100, HullColor(hull));
	DrawBar(34, 594, 324, "효율", state.efficiency, MAX_EFFICIENCY,
		AMBER);
	DrawBar(34, 628, 324, "빔", state.beam, 100, CYAN);
	for (int i = 0; i < STOCK_COUNT; i++)
	{
		float y = 664 + i * LINE;
		std::string count = std::to_string(state.stock[i]);
		painter.Text(34, y, TEXT, WeaponName(static_cast<Weapon>(i)));
		painter.Text(358 - Painter::TextWidth(TEXT, count), y, TEXT,
			count);
	}

	const Enemy& enemy = state.enemies[state.battleEnemy];
	DrawBox({904, 512, 360, 276});
	painter.Text(922, 524, TEXT, std::string("적함 ") +
		static_cast<char>('@' + enemy.type) + "형", TITLE_GOLD);
	hull = std::max(0, 100 - enemy.damage);
	DrawBar(922, 560, 324, "선체", hull, 100, HullColor(hull));
	art.DrawShip(painter, enemy.type, {1084, 688}, 2.8f,
		0.35f + 0.65f * enemyAlpha);
}

/**
 * @brief Draw the ending.
 */
void EnhancedMode::DrawEnding()
{
	uint64_t now = app.Now();
	painter.Draw(art.space, WHOLE, 1, true);
	art.DrawPlanet(painter, 1, {250, 640}, 380);
	float sway = std::sin(now * 0.0007f) * 8;
	art.DrawShip(painter, 0, {820, 560 + sway}, 6);
	painter.TextCentered(SCENE_WIDTH / 2, 70, 64, "축하합니다!",
		TITLE_GOLD);
	painter.TextCentered(SCENE_WIDTH / 2, 170, BIG,
		"모든 적함을 물리쳤습니다.");
	painter.TextCentered(SCENE_WIDTH / 2, 250, TEXT,
		"원작  정도진 (Monoeye software)");
	painter.TextCentered(SCENE_WIDTH / 2, 284, TEXT,
		"1990년 10월 제작, 월간 마이컴 1991년 12월호");
	painter.TextCentered(SCENE_WIDTH / 2, 330, TEXT, "감사합니다.");
	painter.TextCentered(SCENE_WIDTH / 2, 750, TEXT,
		"아무 키나 누르십시오", WHITE, 0.3f + 0.7f * Pulse(now, 1800));
}

/**
 * @brief Draw the defeat.
 */
void EnhancedMode::DrawGameOver()
{
	painter.Draw(art.space, WHOLE, 0.6f);
	if (playerAlpha > 0)
	{
		art.DrawShip(painter, 0, playerAt, 4, playerAlpha);
	}
	else
	{
		painter.TextCentered(SCENE_WIDTH / 2, 200, 64, "GAME OVER",
			DANGER);
		painter.TextCentered(SCENE_WIDTH / 2, 300, BIG,
			"마크로스가 격침되었습니다...");
	}
	effects.Draw(painter);
	if (!panel.items.empty())
		DrawPanel({440, 420, 400, 130});
}
