#include <algorithm>

#include "classic/artwork.h"
#include "classic/classic_mode.h"

namespace
{

constexpr int TEXT_COL = 33;
constexpr int TEXT_WIDTH = 32;
constexpr int MENU_COUNT = 4;
constexpr int ENEMY_PITCH = 20;
constexpr int MAX_SHOWN_FIGHTERS = 5;
constexpr int GAUGE_TOP = 290;
constexpr int GAUGE_BOTTOM = 390;
const std::vector<uint8_t> CHECKER = {0x55, 0xAA};

/**
 * @brief Format a number like PRINT does.
 * @param value Number that is not negative.
 * @return Text with a sign column and a trailing space.
 */
std::string Num(int value)
{
	return " " + std::to_string(value) + " ";
}

/**
 * @brief Get the left edge of a battlefield cell.
 * @param cell Field cell.
 * @return Pixel column.
 */
int FieldX(Cell cell)
{
	return 20 + cell.col * 100;
}

/**
 * @brief Get the top edge of a battlefield cell.
 * @param cell Field cell.
 * @return Pixel row.
 */
int FieldY(Cell cell)
{
	return 20 + cell.row * 40;
}

} // namespace

/**
 * @brief Clear the message area of the battle screen.
 */
void ClassicMode::ClearBattleText()
{
	canvas.Fill(256, 296, 514, 384, 0);
}

/**
 * @brief Show a message on an empty panel and give time to read it.
 * @param text Message.
 */
void ClassicMode::BattleMessage(const std::string& text)
{
	ClearBattleText();
	canvas.Print(20, TEXT_COL, text);
	app.WaitMessage(MessageTime());
}

/**
 * @brief Draw both ships in the map panel and keep them as sprites.
 */
void ClassicMode::DrawShips()
{
	int type = game->enemies[game->battleEnemy].type;
	canvas.Fill(345, 288, 614, 354, 0);
	canvas.MoveTo(460, 310);
	canvas.Draw(MACROSS_DRAW);
	canvas.MoveTo(500, 310);
	canvas.Draw(WARSHIP_DRAW[type - 1]);
	macross = canvas.Grab(360, 310, 460, 350);
	warship = canvas.Grab(500, 310, 600, 350);
}

/**
 * @brief Draw the whole battle screen.
 */
void ClassicMode::DrawBattle()
{
	const char* const NAMES[] =
		{"MISSILE", "BOMB", "NAPALM", "VALKYRIE", "Beam Energy"};
	const std::vector<uint8_t> WAVES =
		{16, 32, 64, 128, 8, 4, 2, 1};
	canvas.Clear();
	canvas.Box(20, 20, 620, 260);
	canvas.Box(10, 10, 630, 270);
	canvas.Paint(15, 15, WAVES);
	canvas.Box(20, 20, 620, 260, 0);
	canvas.Box(10, 10, 630, 270, 0);

	canvas.Box(20, 289, 50, 392);
	canvas.Box(70, 289, 100, 392);
	canvas.Box(600, 289, 630, 392);
	canvas.Box(250, 290, 520, 390);
	canvas.Box(255, 295, 515, 385);
	canvas.Paint(252, 292);
	for (int i = 0; i <= STOCK_COUNT; i++)
	{
		canvas.Print(19 + i, 15, NAMES[i]);
	}
	int type = game->enemies[game->battleEnemy].type;
	canvas.Print(21, 67, "Warship");
	canvas.Print(22, 67, std::string("Type  ") +
		static_cast<char>('@' + type));
	UpdateGauges();

	// Scenery only, so it must not touch the random source of the rules
	Rng rng(seed + static_cast<uint32_t>(SDL_GetTicks()));
	int planets = 1 + rng.Roll(3);
	for (int i = 0; i < planets; i++)
	{
		int radius = 20 + rng.Roll(20);
		int x = std::clamp(20 + rng.Roll(600), 21 + radius, 619 - radius);
		int y = std::clamp(20 + rng.Roll(240), 21 + radius, 259 - radius);
		canvas.Circle(x, y, radius);
		canvas.Paint(x, y, rng.Roll(1) == 0 ? CHECKER :
			std::vector<uint8_t>{0xFF});
	}
	for (int i = 0; i < 200; i++)
	{
		int x = 20 + rng.Roll(600);
		canvas.SetPixel(x, 20 + rng.Roll(240));
	}
	for (int x = 120; x <= 520; x += 100)
	{
		for (int y = 60; y <= 220; y += 40)
		{
			canvas.Line(x - 5, y, x + 5, y);
			canvas.Line(x, y - 3, x, y + 3);
		}
	}
	canvas.PutXor(FieldX(game->battlePlayer), FieldY(game->battlePlayer),
		macross);
	canvas.PutXor(FieldX(game->battleTarget), FieldY(game->battleTarget),
		warship);
}

/**
 * @brief Show stocks, beam energy, hull and efficiency.
 */
void ClassicMode::UpdateGauges()
{
	for (int i = 0; i <= STOCK_COUNT; i++)
	{
		int value = i < STOCK_COUNT ? game->stock[i] : game->beam;
		int col = i < STOCK_COUNT ? 24 : 27;
		std::string text = Num(value);
		text.resize(5, ' ');
		canvas.Print(19 + i, col, text);
	}

	// Hull gauges run empty from the top
	int enemyDamage = std::min(100,
		game->enemies[game->battleEnemy].damage);
	canvas.Fill(22, GAUGE_TOP, 48, GAUGE_BOTTOM, 0);
	canvas.Fill(602, GAUGE_TOP, 628, GAUGE_BOTTOM, 0);
	canvas.Fill(72, GAUGE_TOP, 98, GAUGE_BOTTOM, 0);
	if (game->damage < 100)
		canvas.Fill(22, GAUGE_TOP + game->damage, 48, GAUGE_BOTTOM);
	if (enemyDamage < 100)
		canvas.Fill(602, GAUGE_TOP + enemyDamage, 628, GAUGE_BOTTOM);
	int top = GAUGE_BOTTOM - game->efficiency / 10;
	canvas.Box(72, top, 98, GAUGE_BOTTOM);
	canvas.Paint(90, GAUGE_BOTTOM - 1, {0x55});
}

/**
 * @brief Fight one battle.
 * @param enemy Index of the enemy.
 * @param enemyFirst True if the enemy came to the player.
 * @return REDRAW when the map continues, or LOST.
 */
ClassicMode::Outcome ClassicMode::Battle(int enemy, bool enemyFirst)
{
	ClearMapText();
	canvas.Print(19, 45, "적함 발견 !");
	app.Delay(MessageTime());
	game->StartBattle(enemy);
	DrawShips();
	canvas.Print(19, 45, "적함 발견 !");
	app.Delay(2 * MessageTime());
	DrawBattle();

	bool playerTurn = !enemyFirst;
	while (true)
	{
		if (playerTurn)
		{
			bool done = false;
			switch (ChooseBattleMenu())
			{
			case 0:
				done = BattleMove();
				break;
			case 1:
				done = BattleAttack();
				break;
			case 2:
				if (BattleFlee())
					return Outcome::REDRAW;
				break;
			case 3:
				BattleMessage("패스했습니다.");
				done = true;
				break;
			default:
				break;
			}
			if (!done)
				continue;
			UpdateGauges();
			if (game->FinishIfDestroyed())
			{
				BattleMessage("우와! 이겼다 !");
				return Outcome::REDRAW;
			}
		}
		playerTurn = true;
		EnemyBattleTurn();
		UpdateGauges();
		if (game->IsDefeated())
			return Outcome::LOST;
	}
}

/**
 * @brief Let the player pick a battle command.
 * @return Item index from the top.
 */
int ClassicMode::ChooseBattleMenu()
{
	const char* const ITEMS[] = {"MOVE", "ATTACK", "FLEE", "PASS"};
	int item = 0;
	while (true)
	{
		ClearBattleText();
		for (int i = 0; i < MENU_COUNT; i++)
		{
			canvas.Print(20 + i, TEXT_COL + 1, ITEMS[i]);
		}
		canvas.PutXor(260, 304 + item * 16, SolidSprite(211, 16));
		int key = app.WaitKey();
		if (key == KEY_UP)
		{
			item = (item + MENU_COUNT - 1) % MENU_COUNT;
		}
		else if (key == KEY_DOWN)
		{
			item = (item + 1) % MENU_COUNT;
		}
		else if (key == KEY_ENTER)
		{
			return item;
		}
	}
}

/**
 * @brief Animate a ship between two battlefield cells.
 * @param from Start cell.
 * @param to Neighboring end cell.
 * @param sprite Ship already shown at the start; left at the end.
 * @param stepDelay Time per step in milliseconds.
 */
void ClassicMode::SlideInBattle(Cell from, Cell to, const Sprite& sprite,
	int stepDelay)
{
	constexpr int STEPS = 10;
	int x = FieldX(from);
	int y = FieldY(from);
	int stepX = (FieldX(to) - x) / STEPS;
	int stepY = (FieldY(to) - y) / STEPS;
	for (int i = 0; i < STEPS; i++)
	{
		canvas.PutXor(x, y, sprite);
		x += stepX;
		y += stepY;
		canvas.PutXor(x, y, sprite);
		app.Delay(stepDelay);
	}
}

/**
 * @brief MOVE in battle.
 * @return True if the turn was used.
 */
bool ClassicMode::BattleMove()
{
	while (true)
	{
		ClearBattleText();
		canvas.Print(20, TEXT_COL, "MOVE");
		canvas.Print(21, TEXT_COL, "Input your direction to move:");
		int dCol = 0;
		int dRow = 0;
		const char* name = "";
		switch (app.WaitKey())
		{
		case KEY_UP:
			dRow = -1;
			name = "Up";
			break;
		case KEY_DOWN:
			dRow = 1;
			name = "Down";
			break;
		case KEY_LEFT:
			dCol = -1;
			name = "Left";
			break;
		case KEY_RIGHT:
			dCol = 1;
			name = "Right";
			break;
		case KEY_ESCAPE:
			return false;
		default:
			continue;
		}
		canvas.Print(22, TEXT_COL, name);
		Cell from = game->battlePlayer;
		if (game->MoveInBattle(dCol, dRow))
		{
			SlideInBattle(from, game->battlePlayer, macross, LoopMs(100));
			return true;
		}
		canvas.Print(22, TEXT_COL, "You can't move to that direction");
		app.WaitMessage(MessageTime());
	}
}

/**
 * @brief ATTACK in battle.
 * @return True if the turn was used.
 */
bool ClassicMode::BattleAttack()
{
	const char* const NAMES[] =
		{"MISSILE", "BOMB", "NAPALM", "VALKYRIE", "BEAM"};
	Weapon weapon = WEAPON_MISSILE;
	int count = 0;
	while (true)
	{
		ClearBattleText();
		canvas.Print(20, TEXT_COL, "ATTACK");
		canvas.Print(21, TEXT_COL, "1.MISSILE  2.BOMB  3.NAPALM");
		canvas.Print(22, TEXT_COL, "4.VALKYRIE  5.BEAM");
		int key = ReadKeyOf("12345");
		if (key == KEY_ESCAPE)
			return false;
		weapon = static_cast<Weapon>(key - '1');
		if (!game->HasWeapon(weapon))
		{
			canvas.Print(23, TEXT_COL, "You don't have that weapon !");
			app.WaitMessage(MessageTime());
			continue;
		}
		if (weapon != WEAPON_VALKYRIE)
			break;

		do
		{
			ClearBattleText();
			canvas.Print(20, TEXT_COL, "Weapon:VALKYRIE");
			canvas.Print(21, TEXT_COL, "Macross에 지금" +
				Num(game->stock[weapon]) + "대가 있습니다");
			canvas.Print(22, TEXT_COL, "몇 대를 출격시킬까요?");
			count = InputNumber(22, TEXT_COL + 23, 3);
		}
		while (count > game->stock[weapon]);
		if (count > 0)
			break;
	}

	Cell from = game->battlePlayer;
	Cell target = game->battleTarget;
	AttackResult result = game->PlayerAttack(weapon, count);
	if (weapon != WEAPON_VALKYRIE)
	{
		BattleMessage(std::string("Weapon:") + NAMES[weapon]);
		ClearBattleText();
		canvas.Print(20, TEXT_COL, "Fire !!!");
	}
	switch (weapon)
	{
	case WEAPON_MISSILE:
		ShowMissile(from, target, true);
		break;
	case WEAPON_BOMB:
		ShowBlasts(result.blasts, 0);
		break;
	case WEAPON_NAPALM:
		ShowNapalm(from, 1, 0);
		break;
	case WEAPON_VALKYRIE:
		ShowLaunch(macross, count, true);
		break;
	case WEAPON_BEAM:
		ShowBeam(from, 1);
		break;
	default:
		break;
	}
	if (result.hit)
	{
		ShowHit(target, 0);
	}
	else if (weapon == WEAPON_BEAM && !result.aimed)
	{
		BattleMessage("공격 목표물이 없습니다 !");
	}
	else
	{
		BattleMessage("이번 공격은 효과가 없었습니다...");
	}
	if (weapon == WEAPON_VALKYRIE)
	{
		ClearBattleText();
		canvas.Print(21, TEXT_COL, Num(result.launched) +
			"대가 출격하여");
		canvas.Print(22, TEXT_COL, Num(result.returned) +
			"대가 귀환했습니다.");
		app.WaitMessage(MessageTime());
	}
	return true;
}

/**
 * @brief FLEE in battle.
 * @return True if the player got away.
 */
bool ClassicMode::BattleFlee()
{
	ClearBattleText();
	canvas.Print(20, TEXT_COL, "후퇴하시겠습니까 (Y/N)?");
	bool yes = false;
	if (!ReadYesNo(&yes) || !yes)
		return false;
	bool escaped = game->TryFlee();
	BattleMessage(escaped ? "후퇴합니다..." : "후퇴가 불가능합니다 !");
	return escaped;
}

/**
 * @brief Let the enemy move or attack.
 */
void ClassicMode::EnemyBattleTurn()
{
	const char* const NAMES[] =
		{"MISSILE", "BOMB", "NAPALM", "Battle pod", "BEAM"};
	Cell from = game->battleTarget;
	if (game->EnemyWantsToMove())
	{
		BattleMessage("Enemy moves.");
		game->MoveEnemyInBattle();
		SlideInBattle(from, game->battleTarget, warship, LoopMs(200));
		return;
	}

	BattleMessage("적의 공격 !");
	Weapon weapon = game->ChooseEnemyWeapon();
	Cell target = game->battlePlayer;
	AttackResult result = game->EnemyAttack(weapon);
	BattleMessage(std::string("Weapon:") + NAMES[weapon]);
	ClearBattleText();
	if (weapon == WEAPON_VALKYRIE)
	{
		BattleMessage(Num(result.launched) +
			"Battle pod가 공격해 옵니다 !");
	}
	else
	{
		canvas.Print(20, TEXT_COL, "Fire !!!");
	}
	switch (weapon)
	{
	case WEAPON_MISSILE:
		ShowMissile(from, target, false);
		break;
	case WEAPON_BOMB:
		ShowBlasts(result.blasts, ENEMY_PITCH);
		break;
	case WEAPON_NAPALM:
		ShowNapalm(from, -1, ENEMY_PITCH);
		break;
	case WEAPON_VALKYRIE:
		ShowLaunch(warship, result.launched, false);
		break;
	case WEAPON_BEAM:
		ShowBeam(from, -1);
		break;
	default:
		break;
	}
	if (result.hit)
	{
		ShowHit(target, ENEMY_PITCH);
		BattleMessage("함에 적중했습니다 !");
	}
	else
	{
		BattleMessage("Macross엔 충격이 없습니다.");
	}
	if (weapon == WEAPON_VALKYRIE)
	{
		ClearBattleText();
		canvas.Print(21, TEXT_COL, Num(result.launched) +
			"대가 출격해서");
		canvas.Print(22, TEXT_COL, Num(result.returned) +
			"대가 귀환했습니다.");
		app.WaitMessage(MessageTime());
	}
}

/**
 * @brief Fly a missile from one ship to the other.
 * @param from Cell of the attacker.
 * @param to Cell of the target.
 * @param fromPlayer True if the player shoots.
 */
void ClassicMode::ShowMissile(Cell from, Cell to, bool fromPlayer)
{
	const Sprite MISSILE = SolidSprite(21, 6);
	int x = FieldX(from) + (fromPlayer ? 80 : 20);
	int y = FieldY(from) + 20;
	int endX = x;
	int endY = FieldY(to) + 20;
	if (to.col > from.col)
	{
		endX = FieldX(to) - 20;
	}
	else if (to.col < from.col)
	{
		endX = FieldX(to) + 80;
	}
	int steps = std::max({std::abs(endX - x) / 5,
		std::abs(endY - y) / 3, 1});
	for (int i = 0; i <= steps; i++)
	{
		int atX = x + (endX - x) * i / steps;
		int atY = y + (endY - y) * i / steps;
		canvas.PutXor(atX, atY, MISSILE);
		app.Delay(LoopMs(50));
		canvas.PutXor(atX, atY, MISSILE);
	}
}

/**
 * @brief Fire a beam along the row.
 * @param from Cell of the attacker.
 * @param direction 1 to the right, -1 to the left.
 */
void ClassicMode::ShowBeam(Cell from, int direction)
{
	const Sprite SEGMENT = SolidSprite(21, 6);
	int y = FieldY(from) + 20;
	int start = direction > 0 ? FieldX(from) + 100 : FieldX(from) - 21;

	// The first pass draws the beam, the second one removes it
	for (int pass = 0; pass < 2; pass++)
	{
		for (int x = start; x >= 20 && x <= 599; x += 21 * direction)
		{
			canvas.PutXor(x, y, SEGMENT);
			app.speaker.Tone(pass == 0 ? 900 - x % 300 : 300, 20);
			app.Delay(LoopMs(100));
		}
	}
}

/**
 * @brief Show a bomb run.
 * @param blasts Cells hit, in order.
 * @param pitch Added to the explosion frequency.
 */
void ClassicMode::ShowBlasts(const std::vector<Cell>& blasts, int pitch)
{
	const Sprite BLAST = SolidSprite(100, 40);
	for (const Cell& cell : blasts)
	{
		for (int i = 0; i < 4; i++)
		{
			app.speaker.Rumble(i, 1, pitch);
			canvas.PutXor(FieldX(cell), FieldY(cell), BLAST);
			app.Delay(RUMBLE_MS / 2);
			canvas.PutXor(FieldX(cell), FieldY(cell), BLAST);
			app.Delay(RUMBLE_MS / 2);
		}
	}
}

/**
 * @brief Burn the rows above and below the attacker.
 * @param from Cell of the attacker.
 * @param direction 1 to the right, -1 to the left.
 * @param pitch Added to the explosion frequency.
 */
void ClassicMode::ShowNapalm(Cell from, int direction, int pitch)
{
	const Sprite FIRE = SolidSprite(100, 40);
	for (int pass = 0; pass < 2; pass++)
	{
		for (int col = from.col; col >= 0 && col < FIELD_COLS;
			col += direction)
		{
			app.speaker.Rumble(col, 2, pitch);
			for (int row : {from.row - 1, from.row + 1})
			{
				if (row >= 0 && row < FIELD_ROWS)
				{
					Cell cell = {col, row};
					canvas.PutXor(FieldX(cell), FieldY(cell), FIRE);
				}
			}
			app.Delay(RUMBLE_MS * 2);
		}
	}
}

/**
 * @brief Show fighters leaving their ship.
 * @param ship Mother ship.
 * @param count Number of fighters.
 * @param toRight Flight direction.
 */
void ClassicMode::ShowLaunch(const Sprite& ship, int count, bool toRight)
{
	const Sprite FIGHTER = SolidSprite(6, 3);
	ClearBattleText();
	canvas.Print(20, TEXT_COL, "발진 !!!");
	app.WaitMessage(MessageTime());
	canvas.PutXor(toRight ? 340 : 370, 320, ship);
	int start = toRight ? 390 : 400;
	int direction = toRight ? 1 : -1;
	int shown = std::min(count, MAX_SHOWN_FIGHTERS);
	for (int i = 0; i < shown; i++)
	{
		int y = 361;
		for (; y < 376; y++)
		{
			canvas.PutXor(start, y, FIGHTER);
			app.Delay(LoopMs(70));
			canvas.PutXor(start, y, FIGHTER);
		}
		app.speaker.Tone(200, 120);
		for (int dx = 0; dx <= 90; dx += 2)
		{
			canvas.PutXor(start + dx * direction, y, FIGHTER);
			app.Delay(LoopMs(40));
			canvas.PutXor(start + dx * direction, y, FIGHTER);
		}
	}
	ClearBattleText();
}

/**
 * @brief Flash a cell that was hit.
 * @param cell Field cell.
 * @param pitch Added to the explosion frequency.
 */
void ClassicMode::ShowHit(Cell cell, int pitch)
{
	const Sprite FLASH = SolidSprite(100, 40);
	app.speaker.Rumble(0, 16, pitch);
	for (int i = 0; i < 16; i++)
	{
		canvas.PutXor(FieldX(cell), FieldY(cell), FLASH);
		app.Delay(RUMBLE_MS / 2);
		canvas.PutXor(FieldX(cell), FieldY(cell), FLASH);
		app.Delay(RUMBLE_MS / 2);
	}
}
