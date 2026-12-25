#include "enhanced/backdrop.h"

#include <algorithm>
#include <cmath>
#include <random>

/**
 * @brief Draw stars and nebulae.
 * @param width Width in pixels.
 * @param height Height in pixels.
 * @param seed Selects the scene.
 * @return Opaque picture.
 */
Image RenderSpace(int width, int height, unsigned seed)
{
	Image image(width, height);
	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			float u = x / 330.0f;
			float v = y / 330.0f;
			float bend = Clouds(u, v, seed + 40);
			float blue = Clouds(u + bend, v + bend, seed);
			float red = Clouds(u * 1.3f - bend, v * 1.3f, seed + 20);
			blue = std::max(0.0f, blue - 0.42f) * 1.5f;
			red = std::max(0.0f, red - 0.48f) * 1.3f;
			image.Blend(x, y, {0.012f + blue * 0.22f + red * 0.60f,
				0.016f + blue * 0.38f + red * 0.14f,
				0.040f + blue * 0.80f + red * 0.42f}, 1);
		}
	}

	std::minstd_rand random(seed + 1);
	auto pick = [&random](float limit) {
		return limit * static_cast<float>(random() - 1) / 2147483646.0f;
	};
	int count = width * height / 900;
	for (int i = 0; i < count; i++)
	{
		Point at = {pick(static_cast<float>(width)),
			pick(static_cast<float>(height))};
		float power = std::pow(pick(1), 5.0f);
		float warm = pick(1);
		Rgb color = {0.7f + 0.3f * warm, 0.85f, 1.0f - 0.3f * warm};
		image.AddLight(static_cast<int>(at.x), static_cast<int>(at.y),
			color, 0.25f + 0.75f * power);
		if (power > 0.82f)
		{
			Rgb halo = {color.r * 0.5f, color.g * 0.5f, color.b * 0.5f};
			image.AddGlow(at, 7, 7, halo);
			image.AddGlow(at, 16 * power, 1.3f, halo);
			image.AddGlow(at, 1.3f, 16 * power, halo);
		}
	}
	return image;
}

/**
 * @brief Draw a planet that is lit from the upper left.
 * @param radius Radius in pixels.
 * @param color Main color.
 * @param seed Selects the surface.
 * @return Picture with room for the atmosphere.
 */
Image RenderPlanet(int radius, Rgb color, unsigned seed)
{
	int half = radius + radius / 6 + 2;
	Image image(half * 2, half * 2);
	for (int y = 0; y < half * 2; y++)
	{
		for (int x = 0; x < half * 2; x++)
		{
			float dx = (x + 0.5f - half) / radius;
			float dy = (y + 0.5f - half) / radius;
			float distance = std::sqrt(dx * dx + dy * dy);
			float side = -0.62f * dx - 0.55f * dy;
			float air = std::max(0.0f, 1 - (distance - 1) * 7);
			if (distance > 1)
			{
				image.AddLight(x, y, color,
					air * air * std::max(0.0f, side + 0.15f) * 0.6f);
			}
			float cover = std::clamp((1 - distance) * radius + 0.5f,
				0.0f, 1.0f);
			if (cover <= 0)
				continue;
			float dz = std::sqrt(std::max(0.0f, 1 - distance * distance));
			float light = std::max(0.0f, side + 0.56f * dz);
			float bend = Clouds(dx * 2 + 9, dy * 2 + 9, seed);
			float bands = Clouds(dx * 0.9f / (dz + 0.5f) + 5 + bend,
				dy * 4.5f + 5 + bend * 1.5f, seed + 10);
			float tone = (0.35f + 1.2f * bands) * light;
			float edge = std::pow(1 - dz, 3.0f) * light;
			image.Blend(x, y, {color.r * tone + edge * 0.4f,
				color.g * tone + edge * 0.5f,
				color.b * tone + edge * 0.7f}, cover);
		}
	}
	return image;
}
