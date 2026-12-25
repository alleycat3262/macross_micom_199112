#include "enhanced/effects.h"

#include <algorithm>
#include <cmath>

namespace
{

constexpr float WAVE_LIFE = 0.6f;
constexpr float NOTE_LIFE = 1.6f;
constexpr float NOTE_SIZE = 32;
constexpr size_t MAX_SPARKS = 1500;
const Rgb FLASH = {1.0f, 0.85f, 0.60f};
const Rgb FLAME = {1.0f, 0.50f, 0.15f};
const Rgb EMBER = {0.90f, 0.22f, 0.08f};

} // namespace

/**
 * @brief Start without anything to show.
 * @param seed Random seed for decoration.
 */
Effects::Effects(uint32_t seed) : random(seed)
{
}

/**
 * @brief Get a random number for decoration.
 * @param low Lower limit.
 * @param high Upper limit.
 * @return Random value.
 */
float Effects::Random(float low, float high)
{
	float part = static_cast<float>(random() - 1) / 2147483646.0f;
	return low + (high - low) * part;
}

/**
 * @brief Start an explosion.
 * @param at Center.
 * @param size Rough radius in pixels.
 */
void Effects::Explode(Point at, float size)
{
	waves.push_back({at, 0, size * 1.7f});
	sparks.push_back({at, {0, 0}, 0, 0.35f, size * 1.6f, FLASH});
	int count = std::clamp(static_cast<int>(size * 0.7f), 10, 90);
	for (int i = 0; i < count && sparks.size() < MAX_SPARKS; i++)
	{
		float angle = Random(0, 6.2832f);
		float speed = size * 3 * std::sqrt(Random(0, 1));
		bool ember = i % 3 == 0;
		sparks.push_back({at,
			{std::cos(angle) * speed, std::sin(angle) * speed * 0.8f}, 0,
			Random(0.3f, ember ? 1.3f : 0.8f),
			ember ? Random(2, 5) : size * Random(0.15f, 0.45f),
			ember ? FLASH : i % 3 == 1 ? FLAME : EMBER});
	}
}

/**
 * @brief Fill an area with flames.
 * @param at Center.
 * @param width Width in pixels.
 * @param height Height in pixels.
 */
void Effects::Fire(Point at, float width, float height)
{
	for (int i = 0; i < 26 && sparks.size() < MAX_SPARKS; i++)
	{
		Point from = {at.x + Random(-0.5f, 0.5f) * width,
			at.y + Random(-0.4f, 0.4f) * height};
		sparks.push_back({from, {Random(-30, 30), Random(-60, 10)}, 0,
			Random(0.4f, 1.1f), Random(14, 38), i % 2 ? FLAME : EMBER});
	}
}

/**
 * @brief Leave a glowing spot behind something that flies.
 * @param at Position.
 * @param color Light color.
 * @param size Radius.
 */
void Effects::Trail(Point at, Rgb color, float size)
{
	if (sparks.size() < MAX_SPARKS)
	{
		sparks.push_back({at, {Random(-12, 12), Random(-12, 12)}, 0,
			Random(0.25f, 0.6f), size, color});
	}
}

/**
 * @brief Show a rising text.
 * @param at Center of the text.
 * @param text Text.
 * @param color Text color.
 */
void Effects::Popup(Point at, const std::string& text, Rgb color)
{
	notes.push_back({at, 0, text, color});
}

/**
 * @brief Shake the whole screen for a moment.
 * @param strength Distance in pixels.
 */
void Effects::ShakeScreen(float strength)
{
	shake = std::max(shake, strength);
}

/**
 * @brief Remove everything.
 */
void Effects::Clear()
{
	sparks.clear();
	waves.clear();
	notes.clear();
	shake = 0;
}

/**
 * @brief Move everything along.
 * @param now Clock in milliseconds.
 */
void Effects::Update(uint64_t now)
{
	float time = std::min<uint64_t>(now - last, 250) / 1000.0f;
	last = now;
	float drag = std::exp(-2.5f * time);
	for (Spark& spark : sparks)
	{
		spark.age += time;
		spark.at.x += spark.speed.x * time;
		spark.at.y += spark.speed.y * time;
		spark.speed.x *= drag;
		spark.speed.y *= drag;
	}
	for (Wave& wave : waves)
	{
		wave.age += time;
	}
	for (Note& note : notes)
	{
		note.age += time;
	}
	shake *= std::exp(-6 * time);

	sparks.erase(std::remove_if(sparks.begin(), sparks.end(),
		[](const Spark& spark) {
			return spark.age >= spark.life;
		}), sparks.end());
	waves.erase(std::remove_if(waves.begin(), waves.end(),
		[](const Wave& wave) {
			return wave.age >= WAVE_LIFE;
		}), waves.end());
	notes.erase(std::remove_if(notes.begin(), notes.end(),
		[](const Note& note) {
			return note.age >= NOTE_LIFE;
		}), notes.end());
}

/**
 * @brief Draw everything.
 * @param painter Target.
 */
void Effects::Draw(Painter& painter) const
{
	for (const Spark& spark : sparks)
	{
		float rest = 1 - spark.age / spark.life;
		float size = spark.size * (0.6f + 0.4f * rest);
		painter.Glow(spark.at, size, size, spark.color, rest);
	}
	for (const Wave& wave : waves)
	{
		float t = wave.age / WAVE_LIFE;
		painter.Ring(wave.at, wave.size * std::sqrt(t), FLAME,
			(1 - t) * 0.8f);
	}
	for (const Note& note : notes)
	{
		float t = note.age / NOTE_LIFE;
		painter.TextCentered(note.at.x, note.at.y - 40 * t, NOTE_SIZE,
			note.text, note.color, std::min(1.0f, (1 - t) * 2));
	}
}

/**
 * @brief Get the current displacement of the screen.
 * @return Offset in pixels.
 */
Point Effects::Shake()
{
	if (shake < 0.5f)
		return {0, 0};
	return {Random(-shake, shake), Random(-shake, shake)};
}
