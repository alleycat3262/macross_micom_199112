#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "enhanced/enhanced_mode.h"

namespace
{

constexpr int FADE_MS = 300;
constexpr int MOVE_MS = 450;
constexpr int MAX_FLYERS = 12;
constexpr float CELL_WIDTH = 200;
constexpr float CELL_HEIGHT = 80;
constexpr float CRAFT_UNIT = 0.36f;
constexpr float MISSILE_UNIT = 0.32f;
constexpr double DEGREES = 57.29577951308232;
const Rgb BEAM_BLUE = {0.30f, 0.70f, 1.0f};
const Rgb BEAM_RED = {1.0f, 0.35f, 0.25f};
const Rgb SMOKE = {0.9f, 0.5f, 0.2f};
const Rgb PLAYER_HURT = {1.0f, 0.45f, 0.35f};
const Rgb ENEMY_HURT = {1.0f, 0.85f, 0.35f};

/**
 * @brief Follow a curve between two points.
 * @param from Start.
 * @param to End.
 * @param bend Height of the curve; negative goes above.
 * @param t Progress from 0 to 1.
 * @return Position.
 */
Point Curve(Point from, Point to, float bend, float t)
{
	return {from.x + (to.x - from.x) * t,
		from.y + (to.y - from.y) * t + bend * 4 * t * (1 - t)};
}

/**
 * @brief Get the direction of a movement.
 * @param from Start.
 * @param to End.
 * @return Clockwise angle in degrees, 0 to the right.
 */
double Heading(Point from, Point to)
{
	return std::atan2(to.y - from.y, to.x - from.x) * DEGREES;
}

/**
 * @brief Find room for a rising text next to a ship.
 * @param ship Center of the ship.
 * @return Position above it, or below it in the top row.
 */
Point NoteSpot(Point ship)
{
	constexpr float DISTANCE = 70;
	return {ship.x, ship.y > 100 ? ship.y - DISTANCE : ship.y + DISTANCE};
}

} // namespace

/**
 * @brief Fight one battle.
 * @param enemy Index of the enemy.
 * @param enemyFirst True if the enemy came to the player.
 * @return MAP when the map continues, or LOST.
 */
EnhancedMode::Outcome EnhancedMode::Battle(int enemy, bool enemyFirst)
{
	app.speaker.Tone(700, 90);
	app.speaker.Tone(500, 90);
	app.speaker.Tone(700, 90);
	Say("경보", {"적함 발견!"});
	game->StartBattle(enemy);
	app.Animate(FADE_MS, [this](float t) {
		fade = t;
	});
	screen = Screen::BATTLE;
	effects.Clear();
	flyers.clear();
	scenery = static_cast<uint32_t>(effects.Random(0, 100000));
	playerAlpha = 1;
	enemyAlpha = 1;
	panel = Panel();
	panel.title = "전투 개시";

	// Both ships fly in from the sides
	Point player = FieldPoint(game->battlePlayer);
	Point target = FieldPoint(game->battleTarget);
	app.Animate(800, [&](float t) {
		float rest = (1 - t) * (1 - t);
		fade = std::max(0.0f, 1 - t * 2);
		playerAt = {player.x - 300 * rest, player.y};
		enemyAt = {target.x + 300 * rest, target.y};
	});

	auto leave = [this]() {
		app.Animate(FADE_MS, [this](float t) {
			fade = t;
		});
		screen = Screen::MAP;
		effects.Clear();
		panel = Panel();
		app.Animate(FADE_MS, [this](float t) {
			fade = 1 - t;
		});
		return Outcome::MAP;
	};

	bool playerTurn = !enemyFirst;
	int item = 0;
	while (true)
	{
		if (playerTurn)
		{
			bool done = false;
			item = std::max(0, Choose("명령", {{"이동", true},
				{"공격", true}, {"후퇴", true}, {"대기", true}}, item));
			switch (item)
			{
			case 0:
				done = BattleMove();
				break;
			case 1:
				done = BattleAttack();
				break;
			case 2:
				if (BattleFlee())
					return leave();
				break;
			case 3:
				done = true;
				break;
			default:
				break;
			}
			if (!done)
				continue;
			if (game->FinishIfDestroyed())
			{
				panel = Panel();
				panel.title = "승리";
				panel.lines = {"우와! 이겼다!"};
				ShowDestruction(enemyAt, &enemyAlpha);
				app.WaitMessage(MessageTime());
				return leave();
			}
		}
		playerTurn = true;
		EnemyBattleTurn();
		if (game->IsDefeated())
			return Outcome::LOST;
	}
}

/**
 * @brief Move in battle.
 * @return True if the turn was used.
 */
bool EnhancedMode::BattleMove()
{
	while (true)
	{
		panel = Panel();
		panel.title = "이동";
		panel.lines = {"움직일 방향의 방향키를", "누르십시오."};
		int dCol = 0;
		int dRow = 0;
		switch (app.WaitKey())
		{
		case KEY_UP:
			dRow = -1;
			break;
		case KEY_DOWN:
			dRow = 1;
			break;
		case KEY_LEFT:
			dCol = -1;
			break;
		case KEY_RIGHT:
			dCol = 1;
			break;
		case KEY_ESCAPE:
			return false;
		default:
			continue;
		}
		if (game->MoveInBattle(dCol, dRow))
		{
			GlideInBattle(&playerAt, FieldPoint(game->battlePlayer));
			return true;
		}
		Say("이동", {"그쪽으로는", "움직일 수 없습니다."});
	}
}

/**
 * @brief Attack in battle.
 * @return True if the turn was used.
 */
bool EnhancedMode::BattleAttack()
{
	int item = 0;
	Weapon weapon = WEAPON_MISSILE;
	int count = 0;
	while (true)
	{
		std::vector<Item> items;
		for (int i = 0; i <= WEAPON_BEAM; i++)
		{
			Weapon each = static_cast<Weapon>(i);
			int left = each == WEAPON_BEAM ? game->beam : game->stock[i];
			items.push_back({WeaponName(each) + "  " +
				std::to_string(left), game->HasWeapon(each)});
		}
		item = Choose("공격 무기", items, item);
		if (item < 0)
			return false;
		weapon = static_cast<Weapon>(item);
		if (weapon != WEAPON_VALKYRIE)
			break;
		count = AskNumber("발키리 출격", game->stock[weapon],
			game->stock[weapon], [](int value) {
				return std::to_string(value) + "대를 출격시킵니다.";
			});
		if (count > 0)
			break;
	}

	int before = game->enemies[game->battleEnemy].damage;
	frozen = *game;
	AttackResult result = game->PlayerAttack(weapon, count);
	panel = Panel();
	panel.title = WeaponName(weapon) + " 공격";
	panel.lines = {weapon == WEAPON_VALKYRIE ? "발진!!!" : "발사!!!"};
	ShowAttack(weapon, result, true);
	frozen.reset();
	if (result.hit)
	{
		int now = std::min(100,
			game->enemies[game->battleEnemy].damage);
		ShowDamage(false, now - before);
		panel.lines = {"명중했습니다!"};
	}
	else if (!result.aimed)
	{
		panel.lines = {"공격 범위에", "목표물이 없습니다!"};
	}
	else
	{
		effects.Popup(NoteSpot(enemyAt), "빗나감", WHITE);
		panel.lines = {"이번 공격은", "효과가 없었습니다..."};
	}
	if (weapon == WEAPON_VALKYRIE)
	{
		panel.lines.push_back(std::to_string(result.launched) +
			"대가 출격하여");
		panel.lines.push_back(std::to_string(result.returned) +
			"대가 귀환했습니다.");
	}
	app.WaitMessage(MessageTime());
	return true;
}

/**
 * @brief Try to leave the battle.
 * @return True if the player got away.
 */
bool EnhancedMode::BattleFlee()
{
	if (!Confirm("후퇴하시겠습니까?"))
		return false;
	if (!game->TryFlee())
	{
		Say("후퇴", {"후퇴가 불가능합니다!"});
		return false;
	}
	panel = Panel();
	panel.title = "후퇴";
	panel.lines = {"후퇴합니다..."};
	Point from = playerAt;
	app.Animate(900, [&](float t) {
		playerAt.x = from.x - t * t * (from.x + 200);
	});
	return true;
}

/**
 * @brief Let the enemy move or attack.
 */
void EnhancedMode::EnemyBattleTurn()
{
	if (game->EnemyWantsToMove())
	{
		game->MoveEnemyInBattle();
		panel = Panel();
		panel.title = "적의 차례";
		panel.lines = {"적함이 이동합니다."};
		GlideInBattle(&enemyAt, FieldPoint(game->battleTarget));
		return;
	}

	Weapon weapon = game->ChooseEnemyWeapon();
	std::string name = weapon == WEAPON_VALKYRIE ? "배틀 포드" :
		WeaponName(weapon);
	Say("적의 공격!", {name});
	int before = game->damage;
	frozen = *game;
	AttackResult result = game->EnemyAttack(weapon);
	if (weapon == WEAPON_VALKYRIE)
	{
		panel.lines = {"배틀 포드 " + std::to_string(result.launched) +
			"대가", "공격해 옵니다!"};
	}
	ShowAttack(weapon, result, false);
	frozen.reset();
	if (result.hit)
	{
		ShowDamage(true, game->damage - before);
		panel.lines = {"함에 적중했습니다!"};
	}
	else
	{
		if (result.aimed)
			effects.Popup(NoteSpot(playerAt), "회피", WHITE);
		panel.lines = {"마크로스엔", "충격이 없습니다."};
	}
	if (weapon == WEAPON_VALKYRIE)
	{
		panel.lines.push_back(std::to_string(result.launched) +
			"대가 출격해서");
		panel.lines.push_back(std::to_string(result.returned) +
			"대가 귀환했습니다.");
	}
	app.WaitMessage(MessageTime());
}

/**
 * @brief Slide a ship to its new cell.
 * @param ship Position to change.
 * @param to Destination.
 */
void EnhancedMode::GlideInBattle(Point* ship, Point to)
{
	Point from = *ship;
	app.Animate(MOVE_MS, [&](float t) {
		float part = t * t * (3 - 2 * t);
		*ship = {from.x + (to.x - from.x) * part,
			from.y + (to.y - from.y) * part};
	});
}

/**
 * @brief Play the animation of an attack.
 * @param weapon Weapon in use.
 * @param result Outcome from the rules.
 * @param fromPlayer True if the player attacks.
 */
void EnhancedMode::ShowAttack(Weapon weapon, const AttackResult& result,
	bool fromPlayer)
{
	switch (weapon)
	{
	case WEAPON_MISSILE:
		ShowMissile(fromPlayer, result.hit);
		break;
	case WEAPON_BOMB:
		ShowBlasts(result.blasts);
		break;
	case WEAPON_NAPALM:
		ShowNapalm(fromPlayer);
		break;
	case WEAPON_VALKYRIE:
		ShowSquadron(fromPlayer, result);
		break;
	case WEAPON_BEAM:
		ShowBeam(fromPlayer, result.hit);
		break;
	default:
		break;
	}
}

/**
 * @brief Fly a missile to the other ship.
 * @param fromPlayer True if the player shoots.
 * @param hit False lets it pass the target.
 */
void EnhancedMode::ShowMissile(bool fromPlayer, bool hit)
{
	Point from = fromPlayer ? playerAt : enemyAt;
	Point to = fromPlayer ? enemyAt : playerAt;
	if (!hit)
	{
		// Fly past the target and out of the picture
		float side = to.x >= from.x ? 1.0f : -1.0f;
		to = {to.x + side * 500, to.y - 90};
	}
	flyers = {{PICTURE_MISSILE, from, MISSILE_UNIT, false,
		Heading(from, to), true}};
	app.speaker.Tone(300, 60);
	app.speaker.Tone(420, 60);
	app.Animate(850, [&](float t) {
		float part = t * t * 0.6f + t * 0.4f;
		Point at = Curve(from, to, -50, part);
		Flyer& missile = flyers[0];
		if (part > 0.01f)
			missile.angle = Heading(missile.at, at);
		missile.at = at;
		effects.Trail(at, SMOKE, 9);
	});
	flyers.clear();
}

/**
 * @brief Show a bomb run.
 * @param blasts Cells hit, in order.
 */
void EnhancedMode::ShowBlasts(const std::vector<Cell>& blasts)
{
	for (const Cell& cell : blasts)
	{
		app.speaker.Rumble(0, 4, 0);
		effects.Explode(FieldPoint(cell), 65);
		effects.ShakeScreen(4);
		app.Delay(RUMBLE_MS * 4);
	}
}

/**
 * @brief Burn the rows above and below the attacker.
 * @param fromPlayer True if the player attacks.
 */
void EnhancedMode::ShowNapalm(bool fromPlayer)
{
	Cell from = fromPlayer ? game->battlePlayer : game->battleTarget;
	int direction = fromPlayer ? 1 : -1;
	for (int col = from.col; col >= 0 && col < FIELD_COLS;
		col += direction)
	{
		app.speaker.Rumble(col, 2, 0);
		for (int row : {from.row - 1, from.row + 1})
		{
			if (row >= 0 && row < FIELD_ROWS)
			{
				effects.Fire(FieldPoint({col, row}), CELL_WIDTH,
					CELL_HEIGHT);
			}
		}
		app.Delay(RUMBLE_MS * 2);
	}
	app.Delay(300);
}

/**
 * @brief Send out fighters and let the survivors return.
 * @param fromPlayer True for Valkyries, false for battle pods.
 * @param result Number of fighters and the outcome.
 */
void EnhancedMode::ShowSquadron(bool fromPlayer,
	const AttackResult& result)
{
	Point home = fromPlayer ? playerAt : enemyAt;
	Point target = fromPlayer ? enemyAt : playerAt;
	int count = std::min(result.launched, MAX_FLYERS);
	int losses = result.launched - result.returned;
	int back = std::max(result.returned > 0 ? 1 : 0, count - losses);
	back = std::min(back, result.returned);
	const Rgb& light = fromPlayer ? BEAM_BLUE : BEAM_RED;
	flyers.assign(count, {fromPlayer ? PICTURE_FIGHTER : PICTURE_POD,
		home, CRAFT_UNIT, false, 0, false});

	// Everybody has an own place around the target
	auto place = [&](int i) -> Point {
		float angle = 6.2832f * i / count + 0.6f;
		return {target.x + std::cos(angle) * 115,
			target.y + std::sin(angle) * 48};
	};
	auto fly = [&](int number, bool returning, float t) {
		for (int i = 0; i < count; i++)
		{
			Flyer& craft = flyers[i];
			float own = std::clamp(t * 1.5f - 0.5f * i / count, 0.0f, 1.0f);
			craft.visible = i < number && own > 0 && own < 1;
			if (!returning && own >= 1)
				craft.visible = i < number;
			if (!craft.visible)
				continue;
			float bend = (i % 2 == 0 ? -1.0f : 1.0f) * (30 + i % 4 * 18);
			Point next = returning ? Curve(place(i), home, bend, own) :
				Curve(home, place(i), bend, own);
			craft.mirrored = (next.x < craft.at.x) == fromPlayer;
			craft.at = next;
			effects.Trail(next, light, 5);
		}
	};

	int launchTones = std::min(count, 5);
	for (int i = 0; i < launchTones; i++)
	{
		app.speaker.Tone(200 + i * 40, 90);
	}
	app.Animate(1300, [&](float t) {
		fly(count, false, t);
	});
	for (Flyer& craft : flyers)
	{
		craft.mirrored = (craft.at.x > target.x) == fromPlayer;
	}
	for (int volley = 0; volley < 5; volley++)
	{
		const Flyer& shooter = flyers[volley * 5 % count];
		shotFrom = shooter.at;
		shotTo = {target.x + effects.Random(-60, 60),
			target.y + effects.Random(-20, 20)};
		shotColor = light;
		app.speaker.Tone(900, 30);
		effects.Explode(shotTo, 14);
		app.Animate(110, [this](float t) {
			shotPower = 1 - t;
		});
	}
	for (int i = back; i < count; i++)
	{
		effects.Explode(flyers[i].at, 26);
		flyers[i].visible = false;
	}
	app.Animate(1000, [&](float t) {
		fly(back, true, t);
	});
	flyers.clear();
}

/**
 * @brief Fire a beam along the row.
 * @param fromPlayer True if the player shoots.
 * @param hit True if it ends at the target.
 */
void EnhancedMode::ShowBeam(bool fromPlayer, bool hit)
{
	float side = fromPlayer ? 1.0f : -1.0f;
	Point from = fromPlayer ? playerAt : enemyAt;
	Point target = fromPlayer ? enemyAt : playerAt;
	from = {from.x + side * 96, from.y - 5};
	Point to = hit ? Point{target.x - side * 60, from.y} :
		Point{fromPlayer ? SCENE_WIDTH + 50.0f : -50.0f, from.y};
	shotColor = fromPlayer ? BEAM_BLUE : BEAM_RED;

	// Charge, fire, fade
	app.Animate(350, [&](float t) {
		float angle = effects.Random(0, 6.2832f);
		effects.Trail({from.x + std::cos(angle) * 40 * (1 - t),
			from.y + std::sin(angle) * 40 * (1 - t)}, shotColor, 10);
	});
	for (int i = 0; i < 8; i++)
	{
		app.speaker.Tone(900 - i * 60, 60);
	}
	shotFrom = from;
	app.Animate(180, [&](float t) {
		shotTo = {from.x + (to.x - from.x) * t, to.y};
		shotPower = 1;
	});
	app.Animate(450, [&](float) {
		if (hit)
		{
			effects.Explode({to.x + effects.Random(-10, 30) * side,
				to.y + effects.Random(-14, 14)}, 12);
		}
	});
	app.Animate(200, [this](float t) {
		shotPower = 1 - t;
	});
}

/**
 * @brief Show a hit on a ship.
 * @param onPlayer True if the player was hit.
 * @param amount Damage points.
 */
void EnhancedMode::ShowDamage(bool onPlayer, int amount)
{
	Point at = onPlayer ? playerAt : enemyAt;
	app.speaker.Rumble(0, 12, 0);
	effects.ShakeScreen(static_cast<float>(std::min(4 + amount / 3, 18)));
	effects.Popup(NoteSpot(at), "-" + std::to_string(amount),
		onPlayer ? PLAYER_HURT : ENEMY_HURT);
	int blasts = std::clamp(1 + amount / 10, 1, 5);
	for (int i = 0; i < blasts; i++)
	{
		effects.Explode({at.x + effects.Random(-60, 60),
			at.y + effects.Random(-18, 18)}, effects.Random(28, 48));
		app.Delay(110);
	}
}

/**
 * @brief Blow up a ship.
 * @param at Center of the ship.
 * @param alpha Opacity of the ship; ends at 0.
 */
void EnhancedMode::ShowDestruction(Point at, float* alpha)
{
	app.speaker.Rumble(0, 20, 0);
	for (int i = 0; i < 7; i++)
	{
		effects.Explode({at.x + effects.Random(-80, 80),
			at.y + effects.Random(-20, 20)}, effects.Random(30, 55));
		effects.ShakeScreen(6);
		app.Delay(120);
	}
	effects.Explode(at, 170);
	effects.ShakeScreen(18);
	app.Animate(900, [&](float t) {
		*alpha = std::max(0.0f, 1 - t * 3);
	});
}
