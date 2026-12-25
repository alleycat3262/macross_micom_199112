#ifndef SRC_ENHANCED_EFFECTS_H_
#define SRC_ENHANCED_EFFECTS_H_

#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "platform/painter.h"

/**
 * @brief Sparks, shock waves and floating numbers.
 */
class Effects
{
public:
	explicit Effects(uint32_t seed);

	void Explode(Point at, float size);
	void Fire(Point at, float width, float height);
	void Trail(Point at, Rgb color, float size);
	void Popup(Point at, const std::string& text, Rgb color);
	void ShakeScreen(float strength);
	void Clear();

	void Update(uint64_t now);
	void Draw(Painter& painter) const;
	Point Shake();
	float Random(float low, float high);

private:
	struct Spark
	{
		Point at;
		Point speed;        // Pixels per second
		float age;
		float life;         // Seconds
		float size;
		Rgb color;
	};

	struct Wave
	{
		Point at;
		float age;
		float size;
	};

	struct Note
	{
		Point at;
		float age;
		std::string text;
		Rgb color;
	};

	std::vector<Spark> sparks;
	std::vector<Wave> waves;
	std::vector<Note> notes;
	float shake = 0;
	uint64_t last = 0;
	std::minstd_rand random;    // Never touches the rules
};

#endif // SRC_ENHANCED_EFFECTS_H_
