#ifndef SRC_GFX_IMAGE_H_
#define SRC_GFX_IMAGE_H_

#include <vector>

struct Point
{
	float x;
	float y;
};

struct Rgb
{
	float r;
	float g;
	float b;
};

/**
 * @brief Color picture with premultiplied alpha.
 *
 * Light that is added on top of the background has color but no alpha.
 */
struct Image
{
	Image() = default;
	Image(int width, int height);

	void Blend(int x, int y, Rgb color, float alpha);
	void AddLight(int x, int y, Rgb color, float amount);
	void AddGlow(Point center, float radiusX, float radiusY, Rgb color);
	void Compose(const Image& top, int left, int up);
	Image Shrink(int factor) const;

	int width = 0;
	int height = 0;
	std::vector<float> pixels;      // Red, green, blue, alpha; 0 to 1
};

/**
 * @brief Single channel picture, used for shapes and height maps.
 */
struct Mask
{
	Mask(int width, int height);

	float At(int x, int y) const;
	Mask Blur(int radius) const;
	Mask DistanceInside() const;

	int width;
	int height;
	std::vector<float> values;
};

Mask FillPolygon(int width, int height, const std::vector<Point>& outline);
float Noise(float x, float y, unsigned seed);
float Clouds(float x, float y, unsigned seed);

#endif // SRC_GFX_IMAGE_H_
