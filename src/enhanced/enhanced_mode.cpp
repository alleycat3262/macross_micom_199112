#include "enhanced/enhanced_mode.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "classic/artwork.h"

namespace
{

constexpr int SAVE_SLOTS = 5;
constexpr int WAIT_UNIT_MS = 220;
constexpr int GLIDE_MS_PER_CELL = 45;
constexpr int FADE_MS = 350;
constexpr int PLAYER = -1;
constexpr int NOBODY = -2;
const Rgb SHOT_RED = {1.0f, 0.35f, 0.25f};
const Rgb SHOT_BLUE = {0.35f, 0.70f, 1.0f};
const Rgb GOOD = {0.55f, 1.0f, 0.65f};
const Rgb BAD = {1.0f, 0.45f, 0.35f};

/**
 * @brief Start and stop a movement gently.
 * @param t Progress from 0 to 1.
 * @return Eased progress.
 */
float Ease(float t)
{
	return t * t * (3 - 2 * t);
}

} // namespace

/**
 * @brief Prepare the mode.
 * @param app Window to use; must outlive this object.
 * @param painter Painter for that window.
 * @param art Pictures.
 * @param seed Random seed of the first campaign.
 */
EnhancedMode::EnhancedMode(App& app, Painter& painter, const ArtSet& art,
	uint32_t seed) :
	app(app), painter(painter), art(art), seed(seed), effects(seed)
{
	app.SetScene([this]() {
		Draw();
	});
}

/**
 * @brief Give the window back.
 */
EnhancedMode::~EnhancedMode()
{
	app.SetScene(nullptr);
}

/**
 * @brief Run from the title until the player leaves.
 */
void EnhancedMode::Run()
{
	while (Title())
	{
		menuItem = 0;
		if (!PlayMap())
			return;
	}
}

/**
 * @brief Get the time a message stays up.
 * @return Milliseconds.
 */
int EnhancedMode::MessageTime() const
{
	return messageWait * WAIT_UNIT_MS;
}

/**
 * @brief Show a message and give time to read it.
 * @param title Heading.
 * @param lines Text.
 */
void EnhancedMode::Say(const std::string& title,
	const std::vector<std::string>& lines)
{
	panel = Panel();
	panel.title = title;
	panel.lines = lines;
	app.WaitMessage(MessageTime());
}

/**
 * @brief Let the player pick from a list.
 * @param title Heading.
 * @param items Entries; disabled ones cannot be picked.
 * @param start Entry selected at first.
 * @return Index, or -1 if Esc was pressed.
 */
int EnhancedMode::Choose(const std::string& title,
	const std::vector<Item>& items, int start)
{
	panel = Panel();
	panel.title = title;
	panel.items = items;
	panel.selected = start;
	int count = static_cast<int>(items.size());
	while (true)
	{
		int key = app.WaitKey();
		int picked = -1;
		if (key == KEY_ESCAPE)
			return -1;
		if (key == KEY_UP || key == KEY_LEFT)
		{
			panel.selected = (panel.selected + count - 1) % count;
		}
		else if (key == KEY_DOWN || key == KEY_RIGHT)
		{
			panel.selected = (panel.selected + 1) % count;
		}
		else if (key == KEY_ENTER)
		{
			picked = panel.selected;
		}
		else if (key > '0' && key <= '0' + count)
		{
			picked = key - '1';
			panel.selected = picked;
		}
		if (picked >= 0 && items[picked].enabled)
			return picked;
	}
}

/**
 * @brief Ask a yes or no question.
 * @param title Question.
 * @return True for yes.
 */
bool EnhancedMode::Confirm(const std::string& title)
{
	return Choose(title, {{"예", true}, {"아니오", true}}) == 0;
}

/**
 * @brief Let the player set a number with the arrows or the digits.
 * @param title Heading.
 * @param start First value.
 * @param maximum Largest value.
 * @param describe Makes the line that explains a value.
 * @return The number, or -1 if Esc was pressed.
 */
int EnhancedMode::AskNumber(const std::string& title, int start,
	int maximum, const std::function<std::string(int)>& describe)
{
	panel = Panel();
	panel.title = title;
	panel.number = std::min(start, maximum);
	panel.maximum = maximum;
	bool typing = false;
	while (true)
	{
		panel.lines = {describe(panel.number)};
		int key = app.WaitKey();
		int step = 0;
		switch (key)
		{
		case KEY_ESCAPE:
			return -1;
		case KEY_ENTER:
			return panel.number;
		case KEY_LEFT:
			step = -1;
			break;
		case KEY_RIGHT:
			step = 1;
			break;
		case KEY_DOWN:
			step = -10;
			break;
		case KEY_UP:
			step = 10;
			break;
		case KEY_BACKSPACE:
			panel.number /= 10;
			typing = true;
			break;
		default:
			if (key >= '0' && key <= '9')
			{
				int before = typing ? panel.number : 0;
				panel.number = before * 10 + (key - '0');
				typing = true;
			}
			break;
		}
		if (step != 0)
			typing = false;
		panel.number = std::clamp(panel.number + step, 0, maximum);
	}
}

/**
 * @brief Show the title and set up a campaign.
 * @return False if the player wants to leave.
 */
bool EnhancedMode::Title()
{
	screen = Screen::TITLE;
	effects.Clear();
	fade = 0;
	panel = Panel();
	inputRow = true;
	int key = app.WaitKey();
	inputRow = false;
	if (key == KEY_ESCAPE)
		return false;

	int item = 0;
	while (true)
	{
		std::vector<Item> items;
		for (int i = 1; i <= SCENARIO_COUNT; i++)
		{
			items.push_back({std::string(ScenarioTitle(i)) + "  (적함 " +
				std::to_string(GetScenario(i).enemies.size()) + "척)",
				true});
		}
		items.push_back({"저장한 게임 이어하기", true});
		item = Choose("시나리오를 선택하십시오", items,
			std::max(item, 0));
		if (item < 0)
			return false;
		if (item == SCENARIO_COUNT)
		{
			game = std::make_unique<Game>(1, Difficulty::NORMAL, seed++);
			if (LoadCommand())
				return true;
			continue;
		}
		int level = Choose("난이도를 선택하십시오",
			{{"보통", true}, {"쉬움 (자원이 넉넉합니다)", true}});
		if (level < 0)
			continue;
		game = std::make_unique<Game>(item + 1,
			level == 0 ? Difficulty::NORMAL : Difficulty::EASY, seed++);
		return true;
	}
}

/**
 * @brief Show the ending.
 */
void EnhancedMode::Ending()
{
	screen = Screen::ENDING;
	effects.Clear();
	panel = Panel();
	app.speaker.Play(ENDING_MUSIC);
	app.Animate(FADE_MS * 3, [this](float t) {
		fade = 1 - t;
	});
	app.WaitKey();
	app.speaker.Stop();
}

/**
 * @brief Show the defeat.
 * @return True if the player wants to try again.
 */
bool EnhancedMode::GameOver()
{
	screen = Screen::GAME_OVER;
	effects.Clear();
	panel = Panel();
	fade = 0;
	playerAt = {SCENE_WIDTH / 2.0f, 330};
	playerAlpha = 1;
	ShowDestruction(playerAt, &playerAlpha);
	app.WaitMessage(MessageTime());
	return Confirm("다시 하시겠습니까?");
}

/**
 * @brief Play a campaign to its end.
 * @return False if the player wants to leave the mode.
 */
bool EnhancedMode::PlayMap()
{
	screen = Screen::MAP;
	effects.Clear();
	panel = Panel();
	app.Animate(FADE_MS, [this](float t) {
		fade = 1 - t;
	});
	while (true)
	{
		if (game->LiveEnemies() == 0)
		{
			Ending();
			return true;
		}
		panel = Panel();
		panel.title = ScenarioTitle(game->scenario);
		panel.lines = {"방향키로 고르고 Enter로 결정합니다.",
			"Esc를 누르면 취소합니다."};
		menuActive = true;
		int key = app.WaitKey();
		int item = -1;
		if (key == KEY_UP)
		{
			menuItem = (menuItem + 4) % 5;
		}
		else if (key == KEY_DOWN)
		{
			menuItem = (menuItem + 1) % 5;
		}
		else if (key == KEY_ENTER)
		{
			item = menuItem;
		}
		else if (key >= '1' && key <= '5')
		{
			item = key - '1';
		}
		if (item < 0)
			continue;
		menuItem = item;
		menuActive = false;
		Outcome outcome = RunCommand(item);
		if (outcome == Outcome::END_TURN && game->LiveEnemies() > 0)
			outcome = EnemyPhase();
		if (outcome == Outcome::LOST)
			return GameOver();
		if (outcome == Outcome::LEAVE)
			return true;
	}
}

/**
 * @brief Run a map command.
 * @param item Item index from the top.
 * @return What happens next.
 */
EnhancedMode::Outcome EnhancedMode::RunCommand(int item)
{
	switch (item)
	{
	case 0:
		return MoveCommand();
	case 1:
		return RepairCommand();
	case 2:
		return SnipeCommand();
	case 3:
		return MakeCommand();
	case 4:
		return OptionCommand();
	default:
		return Outcome::STAY;
	}
}

/**
 * @brief Move a cursor over the star map.
 * @param range Allowed distance from the player.
 * @param diamond Count rows and columns together instead of separately.
 * @param start First cell.
 * @param cell Receives the chosen cell.
 * @return False if Esc was pressed.
 */
bool EnhancedMode::PickCell(int range, bool diamond, Cell start,
	Cell* cell)
{
	std::vector<std::string> lines = panel.lines;
	cursor = start;
	cursorRange = range;
	cursorDiamond = diamond;
	cursorVisible = true;
	bool chosen = false;
	while (true)
	{
		panel.lines = lines;
		int enemy = game->FindEnemy(cursor);
		if (enemy >= 0)
		{
			const Enemy& unit = game->enemies[enemy];
			panel.lines.push_back(std::string("적함 ") +
				static_cast<char>('@' + unit.type) + "형, 선체 " +
				std::to_string(100 - unit.damage) + "%");
		}
		int key = app.WaitKey();
		chosen = key == KEY_ENTER;
		if (chosen || key == KEY_ESCAPE)
			break;

		Cell next = cursor;
		switch (key)
		{
		case KEY_UP:
			next.row--;
			break;
		case KEY_DOWN:
			next.row++;
			break;
		case KEY_LEFT:
			next.col--;
			break;
		case KEY_RIGHT:
			next.col++;
			break;
		default:
			break;
		}
		int dCol = std::abs(next.col - game->player.col);
		int dRow = std::abs(next.row - game->player.row);
		int distance = diamond ? dCol + dRow : std::max(dCol, dRow);
		if (distance <= range && next.col >= 0 && next.col < MAP_COLS &&
			next.row >= 0 && next.row < MAP_ROWS)
		{
			cursor = next;
		}
	}
	cursorVisible = false;
	*cell = cursor;
	return chosen;
}

/**
 * @brief Animate a ship on the star map.
 * @param unit Enemy index, or -1 for the player.
 * @param from Start cell.
 * @param to End cell.
 */
void EnhancedMode::GlideOnMap(int unit, Cell from, Cell to)
{
	Point a = MapPoint(from);
	Point b = MapPoint(to);
	int cells = std::abs(to.col - from.col) + std::abs(to.row - from.row);
	glider = unit;
	app.Animate(200 + cells * GLIDE_MS_PER_CELL, [&](float t) {
		float part = Ease(t);
		gliderAt = {a.x + (b.x - a.x) * part, a.y + (b.y - a.y) * part};
	});
	glider = NOBODY;
}

/**
 * @brief Move on the star map.
 * @return What happens next.
 */
EnhancedMode::Outcome EnhancedMode::MoveCommand()
{
	panel = Panel();
	panel.title = "이동";
	panel.lines = {"최대 이동거리는 " +
		std::to_string(game->MoveRange()) + "칸입니다.",
		"적함과 만나면 전투가 시작됩니다."};
	Cell target;
	if (!PickCell(game->MoveRange(), true, game->player, &target))
		return Outcome::STAY;
	Cell from = game->player;
	int enemy = game->MovePlayer(target);
	GlideOnMap(PLAYER, from, target);
	return enemy >= 0 ? Battle(enemy, false) : Outcome::END_TURN;
}

/**
 * @brief Fix the hull, then charge the beam.
 * @return What happens next.
 */
EnhancedMode::Outcome EnhancedMode::RepairCommand()
{
	if (game->damage == 0 && game->beam == 100)
	{
		Say("수리", {"손상된 곳이 없고",
			"빔 에너지도 충분합니다."});
		return Outcome::STAY;
	}
	Outcome cancelled = Outcome::STAY;
	if (game->damage > 0)
	{
		int most = std::min(game->damage, game->tech / REPAIR_COST);
		if (most == 0)
		{
			Say("수리", {"기술력이 부족합니다!"});
		}
		else
		{
			int amount = AskNumber("선체 수리", most, most,
				[](int value) {
					return "기술력 " +
						std::to_string(value * REPAIR_COST) + " 소모";
				});
			if (amount < 0)
				return Outcome::STAY;
			if (amount > 0 && game->Repair(amount))
			{
				cancelled = Outcome::END_TURN;
				effects.Popup(MapPoint(game->player),
					"+" + std::to_string(amount), GOOD);
			}
		}
	}
	int most = std::min(100 - game->beam, game->tech);
	if (most == 0)
	{
		if (game->beam < 100 && game->damage == 0)
			Say("빔 충전", {"기술력이 부족합니다!"});
		return cancelled;
	}
	int amount = AskNumber("빔 에너지 충전", most, most, [](int value) {
		return "기술력 " + std::to_string(value) + " 소모";
	});
	if (amount > 0 && game->ChargeBeam(amount))
		return Outcome::END_TURN;
	return cancelled;
}

/**
 * @brief Shoot at an enemy from a distance.
 * @return What happens next.
 */
EnhancedMode::Outcome EnhancedMode::SnipeCommand()
{
	const Weapon WEAPONS[] = {WEAPON_MISSILE, WEAPON_BOMB, WEAPON_NAPALM,
		WEAPON_BEAM};
	Weapon weapon = WEAPON_MISSILE;
	Cell target;
	int item = 0;
	while (true)
	{
		std::vector<Item> items;
		for (Weapon each : WEAPONS)
		{
			int left = each == WEAPON_BEAM ? game->beam :
				game->stock[each];
			items.push_back({WeaponName(each) + " " +
				std::to_string(left) + "  사정거리 " +
				std::to_string(Game::SnipeRange(each)),
				game->HasWeapon(each)});
		}
		item = Choose("저격 무기", items, item);
		if (item < 0)
			return Outcome::STAY;
		weapon = WEAPONS[item];
		int range = Game::SnipeRange(weapon);
		panel = Panel();
		panel.title = "저격: " + WeaponName(weapon);
		panel.lines = {"최대 사정거리는 " + std::to_string(range) +
			"칸입니다."};

		// Start on the closest target within reach
		Cell start = game->player;
		int best = range + 1;
		for (const Enemy& enemy : game->enemies)
		{
			int distance = std::max(
				std::abs(enemy.cell.col - game->player.col),
				std::abs(enemy.cell.row - game->player.row));
			if (enemy.alive && distance < best)
			{
				best = distance;
				start = enemy.cell;
			}
		}
		if (PickCell(range, false, start, &target))
			break;
	}

	int enemy = game->FindEnemy(target);
	if (enemy < 0)
	{
		Say("저격", {"공격 목표물이 없습니다!"});
		return Outcome::STAY;
	}
	int before = game->enemies[enemy].damage;
	frozen = *game;
	SnipeResult result = game->Snipe(enemy, weapon);
	shotFrom = MapPoint(game->player);
	shotTo = MapPoint(target);
	shotColor = SHOT_BLUE;
	app.speaker.Tone(900, 60);
	app.speaker.Tone(600, 60);
	app.Animate(300, [this](float t) {
		shotPower = 1 - t;
	});
	frozen.reset();
	if (!result.hit)
	{
		effects.Popup(shotTo, "빗나감", WHITE);
		Say("저격", {"이번 공격은", "효과가 없었습니다..."});
		return Outcome::STAY;
	}
	app.speaker.Rumble(0, 12, 0);
	effects.Explode(shotTo, result.destroyed ? 60.0f : 30.0f);
	effects.Popup(shotTo,
		"-" + std::to_string(std::min(game->enemies[enemy].damage, 100) -
		before), BAD);
	Say("저격", {result.destroyed ? "적함을 격침했습니다!" :
		"명중했습니다!"});
	return Outcome::END_TURN;
}

/**
 * @brief Build weapons.
 * @return What happens next.
 */
EnhancedMode::Outcome EnhancedMode::MakeCommand()
{
	int item = 0;
	while (true)
	{
		std::vector<Item> items;
		for (int i = 0; i < STOCK_COUNT; i++)
		{
			int cost = Game::BuildCost(static_cast<Weapon>(i));
			items.push_back({WeaponName(static_cast<Weapon>(i)) +
				"  1기에 기술력 " + std::to_string(cost),
				game->tech >= cost});
		}
		item = Choose("생산할 무기", items, item);
		if (item < 0)
			return Outcome::STAY;
		Weapon weapon = static_cast<Weapon>(item);
		int cost = Game::BuildCost(weapon);
		int count = AskNumber(WeaponName(weapon) + " 생산", 1,
			game->tech / cost, [cost](int value) {
				return "기술력 " + std::to_string(value * cost) + " 소모";
			});
		if (count <= 0)
			continue;
		if (game->Build(weapon, count))
		{
			app.speaker.Tone(600, 60);
			app.speaker.Tone(800, 60);
			return Outcome::END_TURN;
		}
		Say("생산", {"더 실을 수 없습니다!"});
	}
}

/**
 * @brief Save, load and settings.
 * @return What happens next.
 */
EnhancedMode::Outcome EnhancedMode::OptionCommand()
{
	int item = 0;
	while (true)
	{
		item = Choose("설정", {{"저장", true}, {"불러오기", true},
			{"메시지 시간", true}, {"턴 넘기기", true},
			{"타이틀로 돌아가기", true}}, item);
		switch (item)
		{
		case 0:
			SaveCommand();
			break;
		case 1:
			if (LoadCommand())
				return Outcome::MAP;
			break;
		case 2:
		{
			int value = AskNumber("메시지 시간 (1~9)", messageWait, 9,
				[](int time) {
					return std::to_string(
						std::max(time, 1) * WAIT_UNIT_MS / 10 * 10) +
						"ms 동안 표시합니다.";
				});
			if (value > 0)
				messageWait = value;
			break;
		}
		case 3:
			return Outcome::END_TURN;
		case 4:
			if (Confirm("저장하지 않은 진행은 사라집니다"))
				return Outcome::LEAVE;
			break;
		default:
			return Outcome::STAY;
		}
	}
}

/**
 * @brief Let the player pick a save slot.
 * @param title Heading.
 * @param filledOnly Allow only slots with a valid campaign.
 * @return Slot number, or 0 if Esc was pressed.
 */
int EnhancedMode::ChooseSlot(const std::string& title, bool filledOnly)
{
	std::vector<Item> items;
	for (int slot = 1; slot <= SAVE_SLOTS; slot++)
	{
		std::string text;
		Game saved(1, Difficulty::NORMAL, 0);
		bool filled = app.ReadSave(slot, &text) &&
			saved.Deserialize(text);
		items.push_back({filled ? std::to_string(saved.scenario) + "장 " +
			std::to_string(saved.year) + "년 적함 " +
			std::to_string(saved.LiveEnemies()) : "비어 있음",
			filled || !filledOnly});
	}
	return Choose(title, items) + 1;
}

/**
 * @brief Ask for a slot and save.
 */
void EnhancedMode::SaveCommand()
{
	int slot = ChooseSlot("저장할 곳", false);
	if (slot == 0)
		return;
	bool saved = app.WriteSave(slot, game->Serialize());
	Say("저장", {saved ? "데이터가 저장되었습니다." :
		"저장하지 못했습니다!"});
}

/**
 * @brief Ask for a slot and load it.
 * @return True if a campaign was loaded.
 */
bool EnhancedMode::LoadCommand()
{
	int slot = ChooseSlot("불러올 게임", true);
	std::string text;
	if (slot == 0)
		return false;
	if (app.ReadSave(slot, &text) && game->Deserialize(text))
		return true;
	Say("불러오기", {"불러오지 못했습니다!"});
	return false;
}

/**
 * @brief Let a group of enemies act.
 * @return STAY when the turn is over, or the result of a battle.
 */
EnhancedMode::Outcome EnhancedMode::EnemyPhase()
{
	for (int index : game->EnemyGroup())
	{
		std::string name = std::string("적함 ") +
			std::to_string(index + 1) + "호 (" +
			static_cast<char>('@' + game->enemies[index].type) + "형)";
		panel = Panel();
		panel.title = "적의 차례";
		int before = game->damage;
		frozen = *game;
		EnemyStep step = game->StepEnemy(index);
		switch (step.kind)
		{
		case EnemyStepKind::MOVE:
			frozen.reset();
			panel.lines = {name, "이동합니다."};
			GlideOnMap(index, step.from, step.to);
			if (step.contact)
				return Battle(index, true);
			break;
		case EnemyStepKind::SNIPE:
			panel.lines = {name, "저격합니다!"};
			shotFrom = MapPoint(step.from);
			shotTo = MapPoint(step.to);
			shotColor = SHOT_RED;
			app.speaker.Tone(500, 60);
			app.speaker.Tone(350, 60);
			app.Animate(450, [this](float t) {
				shotPower = 1 - t;
			});
			frozen.reset();
			if (step.hit)
			{
				app.speaker.Rumble(0, 8, 20);
				effects.Explode(shotTo, 34);
				effects.ShakeScreen(8);
				effects.Popup(shotTo,
					"-" + std::to_string(game->damage - before), BAD);
				Say("적의 차례", {name, "함에 적중했습니다!"});
			}
			else
			{
				effects.Popup(shotTo, "빗나감", WHITE);
				Say("적의 차례", {name, "충격은 없습니다."});
			}
			if (game->IsDefeated())
				return Outcome::LOST;
			break;
		default:
			frozen.reset();
			break;
		}
	}
	game->EndTurn();
	return Outcome::STAY;
}
