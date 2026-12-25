#include "classic/classic_mode.h"

#include <algorithm>
#include <cstdlib>

#include "classic/artwork.h"

namespace
{

const char* const WEAPON_NAMES[] =
	{"MISSILE", "BOMB", "NAPALM", "VALKYRIE", "BEAM"};
const std::vector<uint8_t> STRIPES = {0x55};

constexpr int MENU_COUNT = 5;
constexpr int TEXT_COL = 45;
constexpr int TEXT_WIDTH = 32;
constexpr int SAVE_SLOTS = 5;
constexpr int SOUND_MS = 55;
constexpr int FLASH_MS = 16;

const int RUMBLE[] = {37, 38, 39, 37, 38, 40, 37, 40, 38, 39,
	37, 39, 40, 37, 38, 39, 40, 37, 38, 39};

/**
 * @brief Format a number like PRINT does.
 * @param value Number to format.
 * @return Text with a sign column and a trailing space.
 */
std::string Num(int value)
{
	return (value < 0 ? "" : " ") + std::to_string(value) + " ";
}

/**
 * @brief Get the left edge of a star map cell.
 * @param cell Map cell.
 * @return Pixel column.
 */
int MapX(Cell cell)
{
	return 106 + cell.col * 20;
}

/**
 * @brief Get the top edge of a star map cell.
 * @param cell Map cell.
 * @return Pixel row.
 */
int MapY(Cell cell)
{
	return 31 + cell.row * 10;
}

} // namespace

/**
 * @brief Make a fully lit sprite.
 * @param width Width in pixels.
 * @param height Height in pixels.
 * @return Sprite.
 */
Sprite SolidSprite(int width, int height)
{
	Sprite sprite;
	sprite.width = width;
	sprite.height = height;
	sprite.pixels.assign(width * height, 1);
	return sprite;
}

/**
 * @brief Prepare the mode.
 * @param app Window to use; must outlive this object.
 * @param seed Random seed of the first campaign.
 */
ClassicMode::ClassicMode(App& app, uint32_t seed) :
	app(app), canvas(app.canvas), seed(seed)
{
	for (int i = 0; i < 5; i++)
	{
		mapSprites[i] = LoadMapSprite(i);
	}
}

/**
 * @brief Run from the title until the player leaves.
 */
void ClassicMode::Run()
{
	while (Title())
	{
		menuItem = 0;
		if (!PlayMap())
			return;
	}
}

/**
 * @brief Wait for one of several keys.
 * @param accepted Accepted ASCII codes.
 * @return The key, or KEY_ESCAPE.
 */
int ClassicMode::ReadKeyOf(const std::string& accepted)
{
	while (true)
	{
		int key = app.WaitKey();
		if (key == KEY_ESCAPE ||
			(key > 0 && key < 128 && accepted.find(static_cast<char>(key))
			!= std::string::npos))
		{
			return key;
		}
	}
}

/**
 * @brief Wait for Y or N.
 * @param yes Receives the answer.
 * @return False if Esc was pressed.
 */
bool ClassicMode::ReadYesNo(bool* yes)
{
	int key = ReadKeyOf("yn");
	*yes = key == 'y';
	return key != KEY_ESCAPE;
}

/**
 * @brief Let the player type a number (INPUT).
 * @param row Text row.
 * @param col Text column.
 * @param digits Most digits accepted.
 * @return The number; 0 for no input or Esc.
 */
int ClassicMode::InputNumber(int row, int col, int digits)
{
	std::string text;
	while (true)
	{
		canvas.Print(row, col, text + "_" +
			std::string(digits - text.size(), ' '));
		int key = app.WaitKey();
		if (key == KEY_ESCAPE)
			return 0;
		if (key == KEY_ENTER)
			return text.empty() ? 0 : std::stoi(text);
		if (key == KEY_BACKSPACE && !text.empty())
			text.pop_back();
		if (key >= '0' && key <= '9' &&
			static_cast<int>(text.size()) < digits)
		{
			text.push_back(static_cast<char>(key));
		}
	}
}

/**
 * @brief Get the time a message stays up.
 * @return Milliseconds, from the "Display wait" option.
 */
int ClassicMode::MessageTime() const
{
	return LoopMs(displayWait * 1000);
}

/**
 * @brief Queue part of the explosion sound.
 * @param first First step, starting at 0.
 * @param count Number of steps.
 * @param pitch Added to the frequency.
 */
void ClassicMode::Rumble(int first, int count, int pitch)
{
	for (int i = first; i < first + count; i++)
	{
		app.speaker.Tone(RUMBLE[i % 20] + pitch, SOUND_MS);
	}
}

/**
 * @brief Draw the logo.
 */
void ClassicMode::DrawTitle()
{
	const int INSIDE[][2] = {{80, 160}, {180, 165}, {250, 175},
		{340, 165}, {410, 160}, {500, 170}, {570, 170}};
	canvas.Clear();
	canvas.MoveTo(CANVAS_WIDTH / 2, CANVAS_HEIGHT / 2);
	canvas.Draw(TITLE_DRAW);
	canvas.MoveTo(40, 120);
	canvas.Draw("R30G30");
	canvas.Paint(50, 130, STRIPES);
	for (const int (&point)[2] : INSIDE)
	{
		canvas.Paint(point[0], point[1]);
	}
}

/**
 * @brief Show the title and set up a campaign.
 * @return False if the player wants to leave.
 */
bool ClassicMode::Title()
{
	DrawTitle();
	canvas.Print(20, 30, "MONOEYE SOFTWARE,Inc.");
	if (app.WaitKey() == KEY_ESCAPE)
		return false;

	while (true)
	{
		const std::string blank(60, ' ');
		canvas.Print(20, 10, blank);
		for (int i = 1; i <= SCENARIO_COUNT; i++)
		{
			canvas.Print(15 + i, 30, std::to_string(i) + ". " +
				GetScenario(i).name);
		}
		canvas.Print(21, 10, blank);
		canvas.Print(21, 28, "시나리오를 선택하십시오(1-4)");
		int scenario = ReadKeyOf("1234");
		if (scenario == KEY_ESCAPE)
			return false;

		canvas.Print(21, 10, blank);
		canvas.Print(21, 26, "난이도를 선택하십시오(1.보통 2.쉬움)");
		int level = ReadKeyOf("12");
		if (level == KEY_ESCAPE)
			continue;
		game = std::make_unique<Game>(scenario - '0',
			level == '1' ? Difficulty::NORMAL : Difficulty::EASY, seed++);
		return true;
	}
}

/**
 * @brief Show the ending.
 */
void ClassicMode::Ending()
{
	canvas.Clear();
	Rng rng(seed);
	for (int i = 0; i < 300; i++)
	{
		int x = rng.Roll(CANVAS_WIDTH);
		canvas.SetPixel(x, rng.Roll(CANVAS_HEIGHT));
	}
	canvas.Print(10, 36, "축하합니다 !");
	app.Delay(LoopMs(1000));
	canvas.Print(15, 20, "만든이        Monoeye software");
	canvas.Print(17, 38, "정 도진");
	canvas.Print(19, 34, "1990년 10월 제작");
	canvas.Print(21, 36, "감사합니다.");
	app.speaker.Play(ENDING_MUSIC);
	app.WaitKey();
	app.speaker.Stop();
}

/**
 * @brief Show the defeat.
 * @return True if the player wants to try again.
 */
bool ClassicMode::GameOver()
{
	app.WaitMessage(MessageTime());
	if (macross.pixels.empty())
	{
		// No battle was fought yet, so the ship was never drawn
		game->battleEnemy = 0;
		DrawShips();
	}
	canvas.Clear();
	canvas.PutXor(290, 170, macross);
	int height = 30;
	for (int x = 1; x <= 300; x += 10)
	{
		canvas.Fill(x, 190, x + 10, 190 + height);
		height--;
		app.Delay(FLASH_MS);
	}
	Rumble(0, 20, 0);
	for (int size = 80; size <= 320; size += 40)
	{
		canvas.Fill(320 - size, 200 - size, 320 + size, 200 + size);
		app.Delay(SOUND_MS * 2);
	}
	app.WaitMessage(MessageTime());
	canvas.Print(13, 36, "GAME OVER");
	app.WaitKey();
	canvas.Print(13, 25, "다시 하시겠습니까 (y/n) ?");
	bool yes = false;
	return ReadYesNo(&yes) && yes;
}

/**
 * @brief Play a campaign to its end.
 * @return False if the player wants to leave the game.
 */
bool ClassicMode::PlayMap()
{
	DrawMap();
	while (true)
	{
		if (game->LiveEnemies() == 0)
		{
			Ending();
			return true;
		}
		UpdatePanel();
		Outcome outcome = RunCommand(ChooseMapMenu());
		if (outcome == Outcome::END_TURN && game->LiveEnemies() > 0)
			outcome = EnemyPhase();
		if (outcome == Outcome::LOST)
			return GameOver();
		if (outcome == Outcome::REDRAW && game->LiveEnemies() > 0)
			DrawMap();
	}
}

/**
 * @brief Draw the whole star map screen.
 */
void ClassicMode::DrawMap()
{
	const char* const ITEMS[] =
		{"MOVE", "REPAIR", "SNIPE", "MAKE", "OPTION"};
	canvas.Clear();
	canvas.Box(100, 20, 620, 280);
	canvas.Box(0, 280, 620, 360);
	canvas.Box(0, 20, 620, 360);
	canvas.Box(105, 25, 615, 275);
	canvas.Paint(103, 23, STRIPES);
	canvas.Box(5, 285, 615, 355);
	canvas.Box(5, 25, 95, 170);
	canvas.Box(5, 175, 95, 275);
	canvas.Paint(3, 283);
	canvas.Paint(3, 23, STRIPES);
	canvas.Fill(330, 285, 340, 355);

	canvas.Print(3, 3, "* MENU *");
	for (int i = 0; i < MENU_COUNT; i++)
	{
		canvas.Print(5 + i, 3, ITEMS[i]);
	}
	for (int i = 0; i < STOCK_COUNT; i++)
	{
		canvas.Print(19 + i, 3, WEAPON_NAMES[i]);
	}
	canvas.Print(19, 18, "Technical Point");
	canvas.Print(20, 18, "Beam Energy");
	canvas.Print(21, 18, "DAMAGE");
	canvas.Print(22, 18, "Efficiency Point");
	canvas.Print(12, 2, "YEAR");
	canvas.Print(14, 2, "ENEMY");
	UpdatePanel();

	for (int x = 125; x <= 605; x += 20)
	{
		for (int y = 30; y <= 270; y += 10)
		{
			canvas.Line(x - 3, y, x + 3, y);
			canvas.Line(x, y - 2, x, y + 2);
		}
	}
	for (const Enemy& enemy : game->enemies)
	{
		if (enemy.alive)
		{
			canvas.PutXor(MapX(enemy.cell), MapY(enemy.cell),
				mapSprites[enemy.type]);
		}
	}
	canvas.PutXor(MapX(game->player), MapY(game->player), mapSprites[0]);
}

/**
 * @brief Print the current numbers on the star map screen.
 */
void ClassicMode::UpdatePanel()
{
	for (int i = 0; i < STOCK_COUNT; i++)
	{
		canvas.Print(19 + i, 13, "     ");
		canvas.Print(19 + i, 13, Num(game->stock[i]));
	}
	const int VALUES[] = {game->tech, game->beam, game->damage,
		game->efficiency};
	for (int i = 0; i < 4; i++)
	{
		std::string text = Num(VALUES[i]);
		text.resize(5, ' ');
		canvas.Print(19 + i, 36, text);
	}
	canvas.Print(12, 6, Num(game->year));
	canvas.Print(14, 7, Num(game->LiveEnemies()));
}

/**
 * @brief Let the player pick a map command.
 * @return Item index from the top.
 */
int ClassicMode::ChooseMapMenu()
{
	const Sprite CURSOR = SolidSprite(87, 17);
	while (true)
	{
		int y = 64 + menuItem * 16;
		canvas.PutXor(7, y, CURSOR);
		int key = app.WaitKey();
		canvas.PutXor(7, y, CURSOR);
		if (key == KEY_UP)
		{
			menuItem = (menuItem + MENU_COUNT - 1) % MENU_COUNT;
		}
		else if (key == KEY_DOWN)
		{
			menuItem = (menuItem + 1) % MENU_COUNT;
		}
		else if (key == KEY_ENTER)
		{
			return menuItem;
		}
	}
}

/**
 * @brief Run a map command with its menu entry highlighted.
 * @param item Item index from ChooseMapMenu().
 * @return What happens next.
 */
ClassicMode::Outcome ClassicMode::RunCommand(int item)
{
	const Sprite CURSOR = SolidSprite(87, 17);
	int y = 64 + item * 16;
	canvas.PutXor(7, y, CURSOR);
	Outcome outcome = Outcome::STAY;
	switch (item)
	{
	case 0:
		outcome = MoveCommand();
		break;
	case 1:
		outcome = RepairCommand();
		break;
	case 2:
		outcome = SnipeCommand();
		break;
	case 3:
		outcome = MakeCommand();
		break;
	case 4:
		outcome = OptionCommand();
		break;
	default:
		break;
	}
	if (outcome != Outcome::REDRAW)
	{
		canvas.PutXor(7, y, CURSOR);
		ClearMapText();
		UpdatePanel();
	}
	return outcome;
}

/**
 * @brief Clear the message area of the star map screen.
 */
void ClassicMode::ClearMapText()
{
	for (int row = 19; row <= 22; row++)
	{
		canvas.Print(row, TEXT_COL, std::string(TEXT_WIDTH, ' '));
	}
}

/**
 * @brief Print one line in the message area, replacing the old text.
 * @param row Text row.
 * @param text Message.
 */
void ClassicMode::MapMessage(int row, const std::string& text)
{
	canvas.Print(row, TEXT_COL, std::string(TEXT_WIDTH, ' '));
	canvas.Print(row, TEXT_COL, text);
}

/**
 * @brief Move a cursor over the star map.
 * @param range Allowed distance from the player.
 * @param diamond Count rows and columns together instead of separately.
 * @param cell Receives the chosen cell.
 * @return False if Esc was pressed.
 */
bool ClassicMode::PickCell(int range, bool diamond, Cell* cell)
{
	const Sprite CURSOR = SolidSprite(21, 9);
	*cell = game->player;
	while (true)
	{
		canvas.PutXor(MapX(*cell), MapY(*cell), CURSOR);
		int key = app.WaitKey();
		canvas.PutXor(MapX(*cell), MapY(*cell), CURSOR);
		if (key == KEY_ENTER)
			return true;
		if (key == KEY_ESCAPE)
			return false;

		Cell next = *cell;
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
			*cell = next;
		}
	}
}

/**
 * @brief Animate a sprite across the map, columns first.
 * @param from Start cell.
 * @param to End cell.
 * @param sprite Sprite; it is not left on the canvas.
 * @param stepDelay Time per cell in milliseconds.
 */
void ClassicMode::SlideOnMap(Cell from, Cell to, const Sprite& sprite,
	int stepDelay)
{
	Cell at = from;
	while (true)
	{
		canvas.PutXor(MapX(at), MapY(at), sprite);
		app.Delay(stepDelay);
		canvas.PutXor(MapX(at), MapY(at), sprite);
		if (at.col != to.col)
		{
			at.col += at.col < to.col ? 1 : -1;
		}
		else if (at.row != to.row)
		{
			at.row += at.row < to.row ? 1 : -1;
		}
		else
		{
			return;
		}
	}
}

/**
 * @brief MOVE command.
 * @return What happens next.
 */
ClassicMode::Outcome ClassicMode::MoveCommand()
{
	canvas.Print(19, 50, "MOVE");
	MapMessage(20, "최대 이동거리는" + Num(game->MoveRange()) +
		"입니다.");
	Cell target;
	if (!PickCell(game->MoveRange(), true, &target))
		return Outcome::STAY;

	Cell from = game->player;
	canvas.PutXor(MapX(from), MapY(from), mapSprites[0]);
	SlideOnMap(from, target, mapSprites[0], LoopMs(200));
	canvas.PutXor(MapX(target), MapY(target), mapSprites[0]);
	int enemy = game->MovePlayer(target);
	return enemy >= 0 ? Battle(enemy, false) : Outcome::END_TURN;
}

/**
 * @brief REPAIR command: fix the hull, then charge the beam.
 * @return What happens next.
 */
ClassicMode::Outcome ClassicMode::RepairCommand()
{
	canvas.Print(19, 50, "REPAIR");
	MapMessage(20, "함의 수리를 원하십니까(Y/N)?");
	bool yes = false;
	if (!ReadYesNo(&yes) || !yes)
		return Outcome::STAY;

	// Work already done uses up the turn even if the rest is cancelled
	Outcome cancelled = Outcome::STAY;
	MapMessage(20, "DAMAGE :" + Num(game->damage) + "%");
	if (game->damage == 0)
	{
		MapMessage(21, "손상된 부분은 없습니다.");
		app.WaitMessage(MessageTime());
	}
	while (game->damage > 0)
	{
		MapMessage(21, "손상 복구 (" + Num(game->damage) + "~ 0 )");
		int amount = InputNumber(21, 72, 3);
		if (amount == 0 || amount > game->damage)
			return Outcome::STAY;
		if (game->Repair(amount))
		{
			cancelled = Outcome::END_TURN;
			UpdatePanel();
			break;
		}
		MapMessage(21, "기술력이 부족합니다 !");
		app.WaitMessage(MessageTime());
	}

	MapMessage(20, "Beam Energy :" + Num(game->beam) + "%");
	if (game->beam == 100)
	{
		MapMessage(21, "빔 에너지는 충분합니다.");
		app.WaitMessage(MessageTime());
		return Outcome::END_TURN;
	}
	while (true)
	{
		int room = 100 - game->beam;
		MapMessage(21, "빔 에너지 충전 (" + Num(room) + "~ 0 )");
		int amount = InputNumber(21, 72, 3);
		if (amount == 0 || amount > room)
			return cancelled;
		if (game->ChargeBeam(amount))
			return Outcome::END_TURN;
		MapMessage(21, "기술력이 부족합니다 !");
		app.WaitMessage(MessageTime());
	}
}

/**
 * @brief SNIPE command.
 * @return What happens next.
 */
ClassicMode::Outcome ClassicMode::SnipeCommand()
{
	canvas.Print(19, 50, "SNIPE");
	Weapon weapon = WEAPON_MISSILE;
	Cell target;
	while (true)
	{
		MapMessage(20, "What :");
		MapMessage(21, "1.MISSILE 2.BOMB 3.NAPALM 4.BEAM");
		int key = ReadKeyOf("1234");
		if (key == KEY_ESCAPE)
			return Outcome::STAY;
		weapon = key == '4' ? WEAPON_BEAM :
			static_cast<Weapon>(key - '1');
		if (!game->HasWeapon(weapon))
		{
			MapMessage(21, "그 무기는 함내에 없습니다 !");
			app.WaitMessage(MessageTime());
			continue;
		}
		MapMessage(20, std::string("WEAPON:") + WEAPON_NAMES[weapon]);
		MapMessage(21, "최대 사정거리는" +
			Num(Game::SnipeRange(weapon)) + "입니다.");
		if (PickCell(Game::SnipeRange(weapon), false, &target))
			break;
	}

	int enemy = game->FindEnemy(target);
	if (enemy < 0)
	{
		MapMessage(21, "공격 목표물이 없습니다 !");
		app.WaitMessage(MessageTime());
		return Outcome::STAY;
	}
	SnipeResult result = game->Snipe(enemy, weapon);
	if (!result.hit)
	{
		MapMessage(21, "이번 공격은 효과가 없었습니다...");
		app.WaitMessage(MessageTime());
		return Outcome::STAY;
	}
	Rumble(0, 20, 0);
	const Sprite FLASH = SolidSprite(21, 9);
	for (int i = 0; i < 8; i++)
	{
		canvas.PutXor(MapX(target), MapY(target), FLASH);
		app.Delay(LoopMs(300));
		canvas.PutXor(MapX(target), MapY(target), FLASH);
		app.Delay(LoopMs(300));
	}
	if (result.destroyed)
	{
		canvas.PutXor(MapX(target), MapY(target),
			mapSprites[game->enemies[enemy].type]);
	}
	return Outcome::END_TURN;
}

/**
 * @brief MAKE command.
 * @return What happens next.
 */
ClassicMode::Outcome ClassicMode::MakeCommand()
{
	canvas.Print(19, 50, "MAKE");
	MapMessage(20, "무기 제조를 원하십니까(Y/N)?");
	bool yes = false;
	if (!ReadYesNo(&yes) || !yes)
		return Outcome::STAY;

	while (true)
	{
		MapMessage(20, "What:");
		MapMessage(21, "1.MISSILE 2.BOMB");
		MapMessage(22, "3.NAPALM 4.VALKYRIE");
		int key = ReadKeyOf("1234");
		if (key == KEY_ESCAPE)
			return Outcome::STAY;
		Weapon weapon = static_cast<Weapon>(key - '1');
		MapMessage(20, std::string(WEAPON_NAMES[weapon]) + ":1기당" +
			Num(Game::BuildCost(weapon)) + "가 필요합니다.");
		MapMessage(22, "");
		while (true)
		{
			MapMessage(21, "몇 기를 생산할까요 ?");
			int count = InputNumber(21, 66, 3);
			if (count == 0)
				break;
			if (game->Build(weapon, count))
				return Outcome::END_TURN;
			MapMessage(21, "기술력이 부족합니다 !");
			app.WaitMessage(MessageTime());
		}
	}
}

/**
 * @brief OPTION command.
 * @return What happens next.
 */
ClassicMode::Outcome ClassicMode::OptionCommand()
{
	while (true)
	{
		ClearMapText();
		canvas.Print(19, 50, "OPTION");
		MapMessage(20, "1.Save   2.Load   3.Display wait");
		MapMessage(21, "4.Pass");
		switch (ReadKeyOf("1234"))
		{
		case '1':
			SaveCommand();
			break;
		case '2':
			if (LoadCommand())
				return Outcome::REDRAW;
			break;
		case '3':
		{
			MapMessage(20, "Now Display wait is" + Num(displayWait) +
				".");
			MapMessage(21, "Input new Display wait :");
			int value = InputNumber(21, 70, 1);
			if (value > 0)
				displayWait = value;
			break;
		}
		case '4':
			return Outcome::END_TURN;
		default:
			return Outcome::STAY;
		}
	}
}

/**
 * @brief Ask for a slot and save.
 */
void ClassicMode::SaveCommand()
{
	ClearMapText();
	canvas.Print(20, TEXT_COL, "SAVE>Input number(1-5):");
	int slot = InputNumber(20, 69, 1);
	if (slot < 1 || slot > SAVE_SLOTS)
		return;
	bool saved = app.WriteSave(slot, game->Serialize());
	MapMessage(22, saved ? "데이터가 저장되었습니다." :
		"<Error:Can't save>");
	app.WaitMessage(MessageTime());
}

/**
 * @brief Ask for a slot and load it.
 * @return True if a campaign was loaded.
 */
bool ClassicMode::LoadCommand()
{
	ClearMapText();
	canvas.Print(20, TEXT_COL, "LOAD>Input number(1-5):");
	int slot = InputNumber(20, 69, 1);
	if (slot < 1 || slot > SAVE_SLOTS)
		return false;
	std::string text;
	if (app.ReadSave(slot, &text) && game->Deserialize(text))
		return true;
	app.speaker.Tone(1000, SOUND_MS);
	MapMessage(22, "<Error:Can't load>");
	app.WaitMessage(MessageTime());
	return false;
}

/**
 * @brief Let a group of enemies act.
 * @return STAY when the turn is over, or the result of a battle.
 */
ClassicMode::Outcome ClassicMode::EnemyPhase()
{
	ClearMapText();
	for (int index : game->EnemyGroup())
	{
		const Sprite& sprite = mapSprites[game->enemies[index].type];
		std::string name = "Enemy unit" + Num(index + 1);
		EnemyStep step = game->StepEnemy(index);
		switch (step.kind)
		{
		case EnemyStepKind::MOVE:
			MapMessage(20, name + "moving.");
			canvas.PutXor(MapX(step.from), MapY(step.from), sprite);
			SlideOnMap(step.from, step.to, sprite, LoopMs(200));
			canvas.PutXor(MapX(step.to), MapY(step.to), sprite);
			if (step.contact)
				return Battle(index, true);
			break;
		case EnemyStepKind::SNIPE:
			MapMessage(20, name + "snipes.");
			SlideOnMap(step.from, step.to, SolidSprite(21, 9),
				LoopMs(150));
			if (step.hit)
			{
				Rumble(0, 8, 20);
				MapMessage(20, "으으윽 !");
				app.WaitMessage(MessageTime());
				MapMessage(20, "함에 적중했습니다 !");
				UpdatePanel();
			}
			else
			{
				MapMessage(20, "충격은 없습니다.");
			}
			app.WaitMessage(MessageTime());
			if (game->IsDefeated())
				return Outcome::LOST;
			break;
		default:
			break;
		}
	}
	ClearMapText();
	game->EndTurn();
	return Outcome::STAY;
}
