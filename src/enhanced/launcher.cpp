#include "enhanced/launcher.h"

#include <cmath>

namespace
{

constexpr float CARD_WIDTH = 520;
constexpr float CARD_HEIGHT = 330;
constexpr float CARD_TOP = 290;
const Rgb BORDER = {0.30f, 0.55f, 0.85f};
const Rgb GOLD = {1.0f, 0.82f, 0.45f};
const Rgb GRAY = {0.65f, 0.72f, 0.82f};

} // namespace

/**
 * @brief Let the player pick a game mode.
 * @param app Window.
 * @param painter Painter for that window.
 * @param art Pictures.
 * @param start Mode selected at first.
 * @return Chosen mode, or QUIT if Esc was pressed.
 */
ModeChoice ChooseMode(App& app, Painter& painter, const ArtSet& art,
	ModeChoice start)
{
	static const char* const NAMES[] = {"1 강화 모드", "2 충실 모드"};
	static const char* const NOTES[] = {"고해상도 그래픽과 한글 메뉴",
		"1991년 원작 그대로의 화면"};
	int selected = start == ModeChoice::CLASSIC ? 1 : 0;
	app.SetScene([&]() {
		float beat = 0.7f + 0.3f * std::sin(app.Now() * 0.005f);
		painter.Draw(art.space, {0, 0, SCENE_WIDTH, SCENE_HEIGHT});
		painter.Draw(art.logo, {SCENE_WIDTH / 2 - 540, 14, 1080, 256});
		for (int i = 0; i < 2; i++)
		{
			bool active = i == selected;
			float x = i == 0 ? 100.0f : 660.0f;
			float center = x + CARD_WIDTH / 2;
			SDL_FRect card = {x, CARD_TOP, CARD_WIDTH, CARD_HEIGHT};
			painter.Fill(card, {0.03f, 0.06f, 0.14f},
				active ? 0.85f : 0.6f);
			painter.Frame(card, active ? GOLD : BORDER,
				active ? beat : 0.4f);
			if (i == 0)
			{
				art.DrawShip(painter, 0, {center, 410}, 4);
			}
			else
			{
				painter.Draw(art.classicShip, {center - 208, 330, 416, 176});
			}
			painter.TextCentered(center, 530, 32, NAMES[i],
				active ? GOLD : GRAY);
			painter.TextCentered(center, 575, 24, NOTES[i],
				active ? WHITE : GRAY);
		}
		painter.TextCentered(SCENE_WIDTH / 2, 680, 24,
			"방향키로 고르고 Enter로 시작합니다. Esc는 종료", GRAY);
	});

	ModeChoice choice = ModeChoice::QUIT;
	bool done = false;
	while (!done)
	{
		int key = app.WaitKey();
		if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP ||
			key == KEY_DOWN)
		{
			selected = 1 - selected;
			continue;
		}
		if (key == '1' || key == '2')
			selected = key - '1';
		if (key == KEY_ENTER || key == '1' || key == '2')
		{
			choice = selected == 0 ? ModeChoice::ENHANCED :
				ModeChoice::CLASSIC;
			done = true;
		}
		else if (key == KEY_ESCAPE)
		{
			done = true;
		}
	}
	app.SetScene(nullptr);
	return choice;
}
