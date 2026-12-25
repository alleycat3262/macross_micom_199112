#include "gfx/image.h"

#include <algorithm>
#include <cmath>

namespace
{

constexpr int CHANNELS = 4;
constexpr float FAR_AWAY = 1e9f;

/**
 * @brief Get a repeatable random number for a grid point.
 * @param x Grid column.
 * @param y Grid row.
 * @param seed Selects the pattern.
 * @return Value from 0 to 1.
 */
float HashPoint(int x, int y, unsigned seed)
{
	unsigned h = static_cast<unsigned>(x) * 374761393u +
		static_cast<unsigned>(y) * 668265263u + seed * 2246822519u;
	h = (h ^ (h >> 13)) * 1274126177u;
	h ^= h >> 16;
	return static_cast<float>(h & 0xFFFFFF) / 0xFFFFFF;
}

/**
 * @brief Squared distance transform of one row or column.
 * @param line Squared distances so far; replaced by the result.
 */
void TransformLine(std::vector<float>& line)
{
	int count = static_cast<int>(line.size());
	std::vector<float> source = line;
	std::vector<int> centers(count);
	std::vector<float> starts(count + 1);
	int last = 0;
	centers[0] = 0;
	starts[0] = -FAR_AWAY;
	starts[1] = FAR_AWAY;
	for (int i = 1; i < count; i++)
	{
		float cross = 0;
		while (true)
		{
			int c = centers[last];
			cross = ((source[i] + static_cast<float>(i) * i) -
				(source[c] + static_cast<float>(c) * c)) / (2 * (i - c));
			if (cross > starts[last] || last == 0)
				break;
			last--;
		}
		last++;
		centers[last] = i;
		starts[last] = cross;
		starts[last + 1] = FAR_AWAY;
	}
	int at = 0;
	for (int i = 0; i < count; i++)
	{
		while (starts[at + 1] < i)
		{
			at++;
		}
		float d = static_cast<float>(i - centers[at]);
		line[i] = d * d + source[centers[at]];
	}
}

} // namespace

/**
 * @brief Create a transparent picture.
 * @param width Width in pixels.
 * @param height Height in pixels.
 */
Image::Image(int width, int height) :
	width(width),
	height(height),
	pixels(static_cast<size_t>(width) * height * CHANNELS, 0.0f)
{
}

/**
 * @brief Paint over one pixel.
 * @param x Column.
 * @param y Row.
 * @param color Paint.
 * @param alpha Opacity from 0 to 1.
 */
void Image::Blend(int x, int y, Rgb color, float alpha)
{
	if (x < 0 || y < 0 || x >= width || y >= height)
		return;
	float* p = &pixels[(static_cast<size_t>(y) * width + x) * CHANNELS];
	p[0] = p[0] * (1 - alpha) + color.r * alpha;
	p[1] = p[1] * (1 - alpha) + color.g * alpha;
	p[2] = p[2] * (1 - alpha) + color.b * alpha;
	p[3] = p[3] * (1 - alpha) + alpha;
}

/**
 * @brief Brighten one pixel.
 * @param x Column.
 * @param y Row.
 * @param color Light color.
 * @param amount Strength.
 */
void Image::AddLight(int x, int y, Rgb color, float amount)
{
	if (x < 0 || y < 0 || x >= width || y >= height)
		return;
	float* p = &pixels[(static_cast<size_t>(y) * width + x) * CHANNELS];
	p[0] += color.r * amount;
	p[1] += color.g * amount;
	p[2] += color.b * amount;
}

/**
 * @brief Add a soft elliptic light.
 * @param center Center in pixels.
 * @param radiusX Horizontal reach.
 * @param radiusY Vertical reach.
 * @param color Light color.
 */
void Image::AddGlow(Point center, float radiusX, float radiusY, Rgb color)
{
	for (int y = static_cast<int>(center.y - radiusY);
		y <= center.y + radiusY; y++)
	{
		for (int x = static_cast<int>(center.x - radiusX);
			x <= center.x + radiusX; x++)
		{
			float dx = (x + 0.5f - center.x) / radiusX;
			float dy = (y + 0.5f - center.y) / radiusY;
			float fall = 1 - std::sqrt(dx * dx + dy * dy);
			if (fall > 0)
				AddLight(x, y, color, fall * fall * fall);
		}
	}
}

/**
 * @brief Lay another picture on top.
 * @param top Picture to add.
 * @param left Column of its left edge.
 * @param up Row of its top edge.
 */
void Image::Compose(const Image& top, int left, int up)
{
	for (int y = std::max(0, -up);
		y < std::min(top.height, height - up); y++)
	{
		for (int x = std::max(0, -left);
			x < std::min(top.width, width - left); x++)
		{
			const float* s = &top.pixels[
				(static_cast<size_t>(y) * top.width + x) * CHANNELS];
			float* d = &pixels[(static_cast<size_t>(y + up) * width +
				x + left) * CHANNELS];
			float keep = 1 - s[3];
			for (int c = 0; c < CHANNELS; c++)
			{
				d[c] = d[c] * keep + s[c];
			}
		}
	}
}

/**
 * @brief Average blocks of pixels, which smooths all edges.
 * @param factor Block size.
 * @return Smaller picture.
 */
Image Image::Shrink(int factor) const
{
	Image result(width / factor, height / factor);
	float scale = 1.0f / (factor * factor);
	for (int y = 0; y < result.height * factor; y++)
	{
		for (int x = 0; x < result.width * factor; x++)
		{
			const float* s =
				&pixels[(static_cast<size_t>(y) * width + x) * CHANNELS];
			float* d = &result.pixels[
				(static_cast<size_t>(y / factor) * result.width +
				x / factor) * CHANNELS];
			for (int c = 0; c < CHANNELS; c++)
			{
				d[c] += std::min(s[c], 1.0f) * scale;
			}
		}
	}
	return result;
}

/**
 * @brief Create an empty mask.
 * @param width Width in pixels.
 * @param height Height in pixels.
 */
Mask::Mask(int width, int height) :
	width(width),
	height(height),
	values(static_cast<size_t>(width) * height, 0.0f)
{
}

/**
 * @brief Read a value; outside of the picture the edge continues.
 * @param x Column.
 * @param y Row.
 * @return Value.
 */
float Mask::At(int x, int y) const
{
	x = std::clamp(x, 0, width - 1);
	y = std::clamp(y, 0, height - 1);
	return values[static_cast<size_t>(y) * width + x];
}

/**
 * @brief Soften the mask with two passes of a box filter.
 * @param radius Box radius in pixels.
 * @return Softened mask.
 */
Mask Mask::Blur(int radius) const
{
	Mask result = *this;
	if (radius <= 0)
		return result;
	float scale = 1.0f / (2 * radius + 1);
	for (int pass = 0; pass < 4; pass++)
	{
		Mask source = result;
		bool across = pass % 2 == 0;
		int lines = across ? height : width;
		int count = across ? width : height;
		for (int line = 0; line < lines; line++)
		{
			auto at = [&](int i) {
				return across ? source.At(i, line) : source.At(line, i);
			};
			float sum = 0;
			for (int i = -radius; i <= radius; i++)
			{
				sum += at(i);
			}
			for (int i = 0; i < count; i++)
			{
				size_t index = across ?
					static_cast<size_t>(line) * width + i :
					static_cast<size_t>(i) * width + line;
				result.values[index] = sum * scale;
				sum += at(i + radius + 1) - at(i - radius);
			}
		}
	}
	return result;
}

/**
 * @brief Measure how far each pixel is from the edge of the shape.
 * @return Distances in pixels, 0 outside.
 */
Mask Mask::DistanceInside() const
{
	constexpr float HUGE_DISTANCE = 1e7f;
	Mask result(width, height);
	for (size_t i = 0; i < values.size(); i++)
	{
		result.values[i] = values[i] > 0.5f ? HUGE_DISTANCE : 0;
	}
	std::vector<float> line(width);
	for (int y = 0; y < height; y++)
	{
		auto row = result.values.begin() + static_cast<long>(y) * width;
		std::copy(row, row + width, line.begin());
		TransformLine(line);
		std::copy(line.begin(), line.end(), row);
	}
	line.resize(height);
	for (int x = 0; x < width; x++)
	{
		for (int y = 0; y < height; y++)
		{
			line[y] = result.At(x, y);
		}
		TransformLine(line);
		for (int y = 0; y < height; y++)
		{
			result.values[static_cast<size_t>(y) * width + x] =
				std::sqrt(line[y]);
		}
	}
	return result;
}

/**
 * @brief Rasterize a closed polygon.
 * @param width Mask width.
 * @param height Mask height.
 * @param outline Corners in pixels.
 * @return Mask that is 1 inside.
 */
Mask FillPolygon(int width, int height, const std::vector<Point>& outline)
{
	Mask result(width, height);
	std::vector<float> crossings;
	for (int y = 0; y < height; y++)
	{
		float center = y + 0.5f;
		crossings.clear();
		for (size_t i = 0; i < outline.size(); i++)
		{
			Point a = outline[i];
			Point b = outline[(i + 1) % outline.size()];
			if ((a.y <= center) != (b.y <= center))
			{
				crossings.push_back(a.x +
					(center - a.y) * (b.x - a.x) / (b.y - a.y));
			}
		}
		std::sort(crossings.begin(), crossings.end());
		for (size_t i = 0; i + 1 < crossings.size(); i += 2)
		{
			int from = std::max(0,
				static_cast<int>(std::ceil(crossings[i] - 0.5f)));
			int to = std::min(width,
				static_cast<int>(std::ceil(crossings[i + 1] - 0.5f)));
			for (int x = from; x < to; x++)
			{
				result.values[static_cast<size_t>(y) * width + x] = 1;
			}
		}
	}
	return result;
}

/**
 * @brief Smooth random pattern.
 * @param x Horizontal position; features are about one unit wide.
 * @param y Vertical position.
 * @param seed Selects the pattern.
 * @return Value from 0 to 1.
 */
float Noise(float x, float y, unsigned seed)
{
	int col = static_cast<int>(std::floor(x));
	int row = static_cast<int>(std::floor(y));
	float u = x - col;
	float v = y - row;
	u = u * u * (3 - 2 * u);
	v = v * v * (3 - 2 * v);
	float top = HashPoint(col, row, seed) * (1 - u) +
		HashPoint(col + 1, row, seed) * u;
	float bottom = HashPoint(col, row + 1, seed) * (1 - u) +
		HashPoint(col + 1, row + 1, seed) * u;
	return top * (1 - v) + bottom * v;
}

/**
 * @brief Cloud pattern made of several noise layers.
 * @param x Horizontal position.
 * @param y Vertical position.
 * @param seed Selects the pattern.
 * @return Value from 0 to 1.
 */
float Clouds(float x, float y, unsigned seed)
{
	float sum = 0;
	float weight = 0.5f;
	for (unsigned layer = 0; layer < 6; layer++)
	{
		sum += Noise(x, y, seed + layer) * weight;
		x = x * 2.03f + 17.1f;
		y = y * 2.03f + 9.7f;
		weight *= 0.5f;
	}
	return sum / (1 - 1.0f / 64);
}
