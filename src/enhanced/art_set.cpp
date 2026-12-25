#include "enhanced/art_set.h"

#include <future>
#include <vector>

#include "classic/artwork.h"
#include "enhanced/backdrop.h"

namespace
{

constexpr int PICTURE_SCALE = 4;
constexpr int FLAGSHIP_SCALE = 8;
constexpr int LOGO_SCALE = 10;
constexpr int ICON_SHRINK = 5;
constexpr int PLANET_RADIUS = 210;
constexpr int SPACE_WIDTH = 1280;
constexpr int SPACE_HEIGHT = 800;
constexpr float SMALL_UNIT = 0.5f;  // Below this the icons look better

/**
 * @brief Turn the original line drawing into a picture.
 * @return Macross in white pixels of double size.
 */
Image ClassicShip()
{
	constexpr int WIDTH = 104;
	constexpr int HEIGHT = 44;
	Canvas canvas;
	canvas.MoveTo(102, 2);
	canvas.Draw(MACROSS_DRAW);
	Image image(WIDTH * 4, HEIGHT * 4);
	for (int y = 0; y < image.height; y++)
	{
		for (int x = 0; x < image.width; x++)
		{
			if (canvas.GetPixel(x / 4, y / 4) != 0)
				image.Blend(x, y, WHITE, 1);
		}
	}
	return image;
}

} // namespace

/**
 * @brief Draw and upload everything, using several threads.
 * @param painter Owner of the textures.
 */
ArtSet::ArtSet(Painter& painter)
{
	if (!painter.IsActive())
		return;
	const Rgb PLANET_COLORS[PLANET_COUNT] = {{0.85f, 0.55f, 0.35f},
		{0.35f, 0.60f, 0.85f}, {0.70f, 0.42f, 0.62f},
		{0.45f, 0.70f, 0.50f}};
	auto start = [](auto work) {
		return std::async(std::launch::async, work);
	};
	std::future<Image> spaceImage = start([]() {
		return RenderSpace(SPACE_WIDTH, SPACE_HEIGHT, 7);
	});
	std::future<Image> logoImage = start([]() {
		return RenderLogo(LOGO_SCALE);
	});
	std::future<Image> flagshipImage = start([]() {
		return RenderShip(0, FLAGSHIP_SCALE);
	});
	std::future<std::vector<Image>> shipImages = start([]() {
		std::vector<Image> images;
		for (int i = 0; i < PICTURE_COUNT; i++)
		{
			images.push_back(RenderShip(i, PICTURE_SCALE));
		}
		return images;
	});
	for (int i = 0; i < PLANET_COUNT; i++)
	{
		planets[i] = painter.Upload(RenderPlanet(PLANET_RADIUS,
			PLANET_COLORS[i], 30 + i * 50));
	}
	classicShip = painter.Upload(ClassicShip());
	space = painter.Upload(spaceImage.get());
	logo = painter.Upload(logoImage.get());
	flagship = painter.Upload(flagshipImage.get());
	std::vector<Image> images = shipImages.get();
	for (int i = 0; i < PICTURE_COUNT; i++)
	{
		pictures[i] = painter.Upload(images[i]);
	}
	for (int i = 0; i < SHIP_COUNT; i++)
	{
		icons[i] = painter.Upload(images[i].Shrink(ICON_SHRINK));
	}
}

/**
 * @brief Draw a ship or a small craft.
 * @param painter Target.
 * @param picture 0 to 4 for ships, or a PICTURE_ constant.
 * @param center Center.
 * @param unit Pixels per unit of the original drawing.
 * @param alpha Opacity from 0 to 1.
 * @param mirrored Swap left and right.
 * @param angle Clockwise rotation in degrees.
 */
void ArtSet::DrawShip(Painter& painter, int picture, Point center,
	float unit, float alpha, bool mirrored, double angle) const
{
	float width = (SHIP_WIDTH + 2 * SHIP_MARGIN) * unit;
	float height = (SHIP_HEIGHT + 2 * SHIP_MARGIN) * unit;
	SDL_Texture* texture = pictures[picture];
	if (picture < SHIP_COUNT && unit < SMALL_UNIT)
	{
		texture = icons[picture];
	}
	else if (picture == 0 && unit > PICTURE_SCALE)
	{
		texture = flagship;
	}
	painter.Draw(texture, {center.x - width / 2, center.y - height / 2,
		width, height}, alpha, mirrored, angle);
}

/**
 * @brief Draw a planet.
 * @param painter Target.
 * @param index Planet number.
 * @param center Center.
 * @param radius Radius without the atmosphere.
 */
void ArtSet::DrawPlanet(Painter& painter, int index, Point center,
	float radius) const
{
	// The picture has some room for the atmosphere
	float half = radius * (PLANET_RADIUS + PLANET_RADIUS / 6 + 2) /
		PLANET_RADIUS;
	painter.Draw(planets[index], {center.x - half, center.y - half,
		half * 2, half * 2});
}
