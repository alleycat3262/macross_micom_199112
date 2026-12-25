#include "enhanced/ship_art.h"

#include <algorithm>
#include <cmath>

namespace
{

constexpr int LARGE_SCALE = 8;  // Needs less smoothing

struct Part
{
	std::vector<Point> outline;
	Rgb color;
	float roundness;    // Width of the curved edge
	float plate;        // Size of the armor plates, 0 for none
	std::vector<Point> hole = {};
};

struct Stroke
{
	Point from;
	Point to;
	float width;
	Rgb color;
	bool light;         // Shines instead of being painted
};

struct Glow
{
	Point center;
	float radiusX;
	float radiusY;
	Rgb color;
};

struct ShipArt
{
	std::vector<Part> parts;    // From back to front
	std::vector<Stroke> strokes;
	std::vector<Glow> glows;
};

const Rgb SEAM = {0.05f, 0.06f, 0.09f};
const Rgb WINDOW = {1.0f, 0.86f, 0.50f};
const Rgb HULL = {0.66f, 0.70f, 0.78f};
const Rgb HULL_DARK = {0.42f, 0.46f, 0.56f};
const Rgb NAVY = {0.16f, 0.25f, 0.52f};
const Rgb RED = {0.72f, 0.16f, 0.14f};
const Rgb ENGINE_BLUE = {0.35f, 0.65f, 1.0f};
const Rgb OLIVE = {0.36f, 0.47f, 0.30f};
const Rgb OLIVE_DARK = {0.24f, 0.32f, 0.23f};
const Rgb OLIVE_LIGHT = {0.52f, 0.60f, 0.36f};
const Rgb PLUM = {0.44f, 0.32f, 0.48f};
const Rgb PLUM_DARK = {0.29f, 0.21f, 0.35f};
const Rgb PLUM_LIGHT = {0.62f, 0.46f, 0.58f};
const Rgb GUN = {0.34f, 0.34f, 0.38f};
const Rgb ENGINE_ORANGE = {1.0f, 0.50f, 0.18f};
const Rgb ENGINE_PINK = {1.0f, 0.35f, 0.55f};
const Rgb RUST = {0.62f, 0.44f, 0.24f};
const Rgb RUST_DARK = {0.40f, 0.28f, 0.18f};
const Rgb RUST_LIGHT = {0.80f, 0.62f, 0.34f};
const Rgb CRIMSON = {0.52f, 0.17f, 0.17f};
const Rgb CRIMSON_DARK = {0.32f, 0.12f, 0.15f};
const Rgb GOLD = {0.80f, 0.60f, 0.26f};
const Rgb ENGINE_GREEN = {0.35f, 1.0f, 0.50f};
const Rgb ENGINE_RED = {1.0f, 0.30f, 0.15f};
const Rgb LOGO_BLUE = {0.50f, 0.66f, 0.95f};
const Rgb EYE = {1.0f, 0.25f, 0.15f};

// Coordinates are those of the original DRAW strings, where a ship fills a
// box of 100 by 40 pixels. Macross faces right and the enemies face left.
const ShipArt MACROSS =
{
	{
		// Bridge tower
		{{{17, 17}, {17, 14}, {16, 14}, {16, 11}, {18, 11}, {18, 10},
			{21, 10}, {23, 8}, {26, 8}, {28, 10}, {30, 7}, {34, 7},
			{34, 10}, {33, 11}, {38, 11}, {41, 13}, {38, 19}, {23, 19}},
			HULL_DARK, 2.5f, 3.5f},
		{{{29.5f, 7.8f}, {33.2f, 7.8f}, {33.2f, 9.6f}, {28.6f, 9.6f}},
			NAVY, 0.8f, 0},
		// Gun below the hull
		{{{42, 29.4f}, {58, 29.4f}, {58, 30.6f}, {42, 30.6f}},
			GUN, 0.6f, 0},
		// Main hull and the twin booms of the main gun
		{{{29, 17}, {34, 17}, {38, 13}, {45, 13}, {45, 12}, {50, 12},
			{55, 15}, {98, 15}, {98, 18}, {86, 21}, {83, 24}, {78, 24},
			{77, 23}, {72, 23}, {71, 24}, {66, 24}, {64, 22}, {62, 24},
			{57, 24}, {56, 25}, {51, 25}, {36, 23}, {30, 19}},
			HULL, 3.5f, 5},
		{{{45.6f, 12.7f}, {49.8f, 12.7f}, {53.2f, 14.8f},
			{45.6f, 14.8f}}, RED, 0.8f, 0},
		{{{61, 16}, {78, 16}, {78, 22}, {63, 21.6f}, {63, 18}},
			NAVY, 1.6f, 4},
		// Leg block with the engines
		{{{2, 16}, {4, 16}, {7, 19}, {7, 17}, {18, 17}, {20, 18},
			{30, 18}, {34, 20}, {36, 22}, {51, 22}, {51, 25}, {48, 28},
			{43, 28}, {43, 31}, {38, 31}, {36, 29}, {26, 29}, {24, 27},
			{19, 27}, {9, 30}, {4, 30}, {2, 26}, {2, 24}, {4, 24},
			{2, 22}}, HULL, 4, 5},
		{{{8, 16}, {18, 16}, {20, 18}, {18, 20}, {8, 20}, {7, 18}},
			HULL_DARK, 1.8f, 0},
		{{{22, 20.5f}, {31, 20.5f}, {34, 23.5f}, {31, 26}, {22, 25}},
			NAVY, 1.4f, 0},
		{{{37.5f, 23.6f}, {48, 23.6f}, {46, 26.2f}, {37.5f, 26.2f}},
			HULL_DARK, 1, 0},
	},
	{
		{{79, 17.6f}, {97.6f, 16.7f}, 0.5f, SEAM, false},
		{{57, 17}, {57, 23}, 0.25f, SEAM, false},
		{{11, 22}, {11, 28}, 0.25f, SEAM, false},
		{{6, 22}, {6, 29}, 0.35f, SEAM, false},
		{{9, 28}, {19, 25.4f}, 0.6f, RED, false},
		{{86, 16}, {90, 16}, 0.6f, RED, false},
		{{42, 18}, {44, 18}, 0.7f, WINDOW, true},
		{{46, 18}, {47, 18}, 0.7f, WINDOW, true},
		{{49, 18}, {50, 18}, 0.7f, WINDOW, true},
		{{70, 18}, {72, 18}, 0.7f, WINDOW, true},
		{{74, 18}, {76, 18}, 0.7f, WINDOW, true},
		{{21, 12.5f}, {26, 12.5f}, 0.5f, WINDOW, true},
		{{21, 14.3f}, {24, 14.3f}, 0.5f, WINDOW, true},
		{{30, 13.5f}, {33, 13.5f}, 0.5f, WINDOW, true},
	},
	{
		{{2, 19}, 9, 3.2f, ENGINE_BLUE},
		{{2, 27}, 9, 3.2f, ENGINE_BLUE},
		{{2, 19}, 3.5f, 1.8f, {0.9f, 0.9f, 0.9f}},
		{{2, 27}, 3.5f, 1.8f, {0.9f, 0.9f, 0.9f}},
	},
};

const ShipArt WARSHIP_A =
{
	{
		// Tail boom, mast and landing strut
		{{{72, 17.6f}, {83, 17.6f}, {83, 18.5f}, {72, 18.5f}},
			GUN, 0.5f, 0},
		{{{72, 20}, {90, 20}, {90, 22}, {72, 22}}, OLIVE_DARK, 0.9f, 0},
		{{{31, 24}, {33, 24}, {33, 33}, {31, 33}}, GUN, 0.9f, 0},
		{{{29, 28.5f}, {34, 28.5f}, {34, 29.5f}, {29, 29.5f}},
			GUN, 0.5f, 0},
		{{{29, 30.5f}, {33, 30.5f}, {33, 31.5f}, {29, 31.5f}},
			GUN, 0.5f, 0},
		// Bridge
		{{{57, 20}, {57, 9}, {58, 9}, {59, 10}, {59, 14}, {69, 14},
			{71, 16}, {71, 20}}, OLIVE_DARK, 2, 3},
		// Lower hull
		{{{43, 18}, {71, 18}, {74, 21}, {74, 24}, {71, 27}, {61, 27},
			{61, 33}, {51, 33}, {41, 23}}, OLIVE, 4, 5},
		{{{52, 26}, {59, 26}, {59, 31}, {53, 31}, {50, 28}},
			OLIVE_DARK, 1.4f, 0},
		// Forward block with the hangar
		{{{12, 25}, {12, 13}, {16, 9}, {36, 9}, {39, 6}, {49, 6},
			{49, 16}, {51, 18}, {52, 20}, {50, 22}, {41, 23}, {31, 23},
			{31, 25}}, OLIVE, 4.5f, 5},
		{{{44.6f, 7.4f}, {48, 7.4f}, {48, 16.4f}, {50, 18.5f},
			{50, 20}, {44.6f, 20}}, OLIVE_LIGHT, 1.2f, 0},
		{{{14.5f, 16}, {28, 16}, {28, 22}, {14.5f, 22}},
			OLIVE_DARK, 1.5f, 0},
	},
	{
		{{39, 8}, {44, 8}, 0.35f, SEAM, false},
		{{44, 8}, {44, 20}, 0.35f, SEAM, false},
		{{43, 22}, {53, 22}, 0.35f, SEAM, false},
		{{53, 23}, {73, 23}, 0.4f, SEAM, false},
		{{16, 18}, {26.5f, 18}, 0.35f, SEAM, false},
		{{16, 20}, {26.5f, 20}, 0.35f, SEAM, false},
		{{17, 11}, {19, 11}, 0.7f, WINDOW, true},
		{{21, 11}, {23, 11}, 0.7f, WINDOW, true},
		{{25, 11}, {27, 11}, 0.7f, WINDOW, true},
		{{29, 11}, {31, 11}, 0.7f, WINDOW, true},
		{{17, 13}, {19, 13}, 0.7f, WINDOW, true},
		{{21, 13}, {23, 13}, 0.7f, WINDOW, true},
		{{25, 13}, {27, 13}, 0.7f, WINDOW, true},
		{{29, 13}, {31, 13}, 0.7f, WINDOW, true},
		{{33, 20}, {35, 20}, 0.7f, WINDOW, true},
		{{37, 20}, {39, 20}, 0.7f, WINDOW, true},
		{{61, 16}, {67, 16}, 0.6f, EYE, true},
	},
	{
		{{74, 23.5f}, 9, 3, ENGINE_ORANGE},
		{{61, 30}, 9, 3.4f, ENGINE_ORANGE},
		{{74, 23.5f}, 3, 1.5f, {0.9f, 0.8f, 0.6f}},
		{{61, 30}, 3, 1.8f, {0.9f, 0.8f, 0.6f}},
	},
};

const ShipArt WARSHIP_B =
{
	{
		// Mast
		{{{72, 13}, {72, 7}, {74, 7}, {75, 8}, {75, 13}},
			RUST_DARK, 1, 0},
		// Lower deck and belly
		{{{6, 19}, {60, 19}, {60, 22}, {6, 22}}, RUST_DARK, 1.2f, 4},
		{{{52, 20}, {66, 20}, {66, 24}, {64, 26}, {54, 26}, {52, 24}},
			RUST_DARK, 2, 3},
		{{{66, 21}, {78, 21}, {78, 23}, {77, 24}, {67, 24}},
			RUST_DARK, 1, 0},
		// Hull
		{{{5, 13}, {62, 13}, {66, 20}, {11, 20}, {11, 17}, {5, 17}},
			RUST, 2.5f, 5},
		// Stern
		{{{60, 12}, {85, 12}, {85, 14}, {88, 14}, {88, 16}, {85, 16},
			{85, 18}, {87, 18}, {87, 20}, {88, 21}, {88, 22}, {68, 22},
			{65, 19}, {60, 15}}, RUST, 3, 4},
		{{{66, 13.6f}, {82, 13.6f}, {82, 18.5f}, {70, 18.5f},
			{66, 15.5f}}, RUST_LIGHT, 1.3f, 0},
	},
	{
		{{25, 13}, {23, 11}, 0.7f, GUN, false},
		{{27, 13}, {25, 11}, 0.7f, GUN, false},
		{{29, 13}, {27, 11}, 0.7f, GUN, false},
		{{31, 13}, {29, 11}, 0.7f, GUN, false},
		{{35, 13}, {35, 10}, 0.7f, GUN, false},
		{{45, 13}, {43, 11}, 0.7f, GUN, false},
		{{47, 13}, {45, 11}, 0.7f, GUN, false},
		{{49, 13}, {47, 11}, 0.7f, GUN, false},
		{{51, 13}, {49, 11}, 0.7f, GUN, false},
		{{12, 18.2f}, {62, 18.2f}, 0.35f, SEAM, false},
		{{15, 15}, {17, 15}, 0.7f, WINDOW, true},
		{{19, 15}, {21, 15}, 0.7f, WINDOW, true},
		{{22, 15}, {24, 15}, 0.7f, WINDOW, true},
		{{43, 15}, {45, 15}, 0.7f, WINDOW, true},
		{{46, 15}, {48, 15}, 0.7f, WINDOW, true},
		{{72, 16}, {79, 16}, 0.6f, EYE, true},
		{{55, 23}, {62, 23}, 0.5f, EYE, true},
	},
	{
		{{88, 15}, 9, 2.8f, ENGINE_GREEN},
		{{88, 20.5f}, 9, 2.8f, ENGINE_GREEN},
		{{88, 15}, 3, 1.5f, {0.7f, 0.9f, 0.7f}},
		{{88, 20.5f}, 3, 1.5f, {0.7f, 0.9f, 0.7f}},
	},
};

const ShipArt WARSHIP_C =
{
	{
		// Belly
		{{{52, 21}, {83, 21}, {82, 23}, {79, 26}, {59, 30}, {56, 29},
			{53, 23}}, PLUM_DARK, 3, 5},
		// Hull
		{{{2, 16}, {3, 15}, {48, 15}, {50, 13}, {70, 12}, {75, 10},
			{80, 13}, {81, 12}, {85, 12}, {87, 14}, {92, 14}, {94, 16},
			{94, 19}, {93, 20}, {94, 21}, {94, 23}, {92, 25}, {89, 25},
			{69, 21}, {65, 21}, {50, 23}, {3, 23}, {2, 22}},
			PLUM, 4, 5},
		{{{37, 14.6f}, {50, 14.2f}, {67, 14}, {68, 15}, {78, 15},
			{77, 17}, {38, 17}, {36, 16}}, PLUM_LIGHT, 1.2f, 0},
		{{{4, 16.5f}, {8, 16.5f}, {10, 19}, {8, 21.6f}, {4, 21.6f}},
			PLUM_DARK, 1.2f, 0},
		// Engine block
		{{{81, 15}, {91, 15}, {93, 17}, {93, 19}, {92, 20}, {93, 21},
			{92, 23.6f}, {89, 23.6f}, {81, 21.6f}}, PLUM_DARK, 2, 3},
	},
	{
		{{9, 16}, {6, 13}, 0.7f, GUN, false},
		{{11, 16}, {8, 13}, 0.7f, GUN, false},
		{{21, 16}, {16, 11}, 0.9f, GUN, false},
		{{24, 16}, {19, 11}, 0.9f, GUN, false},
		{{29, 16}, {27, 14}, 0.7f, GUN, false},
		{{31, 16}, {29, 14}, 0.7f, GUN, false},
		{{33, 16}, {31, 14}, 0.7f, GUN, false},
		{{35, 16}, {33, 14}, 0.7f, GUN, false},
		{{9, 16.4f}, {35, 16.4f}, 0.5f, SEAM, false},
		{{82, 18}, {87, 18}, 0.35f, SEAM, false},
		{{87, 18}, {89, 20}, 0.35f, SEAM, false},
		{{89, 20}, {93, 20}, 0.35f, SEAM, false},
		{{26, 20}, {30, 20}, 0.7f, WINDOW, true},
		{{34, 20}, {36, 20}, 0.7f, WINDOW, true},
		{{37.5f, 20}, {41, 20}, 0.7f, WINDOW, true},
		{{42.5f, 20}, {45, 20}, 0.7f, WINDOW, true},
		{{46.5f, 20}, {49, 20}, 0.7f, WINDOW, true},
		{{77, 17}, {79, 17}, 0.6f, EYE, true},
		{{76, 19}, {79, 19}, 0.6f, EYE, true},
		{{77, 20}, {79, 20}, 0.6f, EYE, true},
		{{72, 12.8f}, {77, 12.8f}, 0.6f, EYE, true},
	},
	{
		{{94, 17.5f}, 9, 3.2f, ENGINE_PINK},
		{{94, 22.5f}, 9, 3.2f, ENGINE_PINK},
		{{94, 17.5f}, 3, 1.7f, {0.9f, 0.7f, 0.8f}},
		{{94, 22.5f}, 3, 1.7f, {0.9f, 0.7f, 0.8f}},
	},
};

const ShipArt WARSHIP_D =
{
	{
		// Keel and lower bow
		{{{2, 27}, {35, 27}, {31, 31}, {4, 31}, {2, 29}},
			CRIMSON_DARK, 1.6f, 4},
		{{{54, 24}, {83, 24}, {83, 30}, {78, 35}, {74, 37}, {59, 37},
			{58, 36}, {55, 28}}, CRIMSON_DARK, 3.5f, 5},
		{{{73, 30}, {80, 30}, {77, 35}, {74, 37}, {70, 37}, {71, 33}},
			CRIMSON, 1.8f, 0},
		// Dome behind the bridge
		{{{73, 10}, {77, 9}, {80, 9}, {82, 11}, {83, 14}, {80, 16},
			{76, 14}}, GOLD, 2.2f, 0},
		// Main hull
		{{{2, 25}, {5, 25}, {8, 22}, {18, 21}, {21, 18}, {26, 17},
			{29, 17}, {32, 15}, {34, 15}, {38, 17}, {38, 19}, {46, 19},
			{46, 18}, {54, 18}, {54, 16}, {62, 16}, {62, 18}, {64, 18},
			{71, 11}, {74, 10}, {79, 15}, {87, 14}, {88, 29}, {83, 30},
			{73, 30}, {56, 28}, {24, 27}, {2, 27}},
			CRIMSON, 4, 5},
		{{{24, 21.3f}, {46, 21.3f}, {46, 19.8f}, {57, 19.8f},
			{57, 21}, {52, 24}, {30, 24.4f}, {15, 24.4f}, {15, 23}},
			CRIMSON_DARK, 1.4f, 0},
		// Fin
		{{{64, 23}, {72, 16}, {77, 16}, {76, 17.5f}, {74.5f, 22},
			{77, 23}}, GOLD, 1.2f, 0},
		// Engine block
		{{{87, 13}, {95, 13}, {96, 14}, {96, 29}, {95, 30}, {85, 30},
			{84, 28}, {86, 25}, {87, 23}, {86, 21}, {87, 18}, {86, 15}},
			CRIMSON_DARK, 2.2f, 4},
	},
	{
		{{64, 18}, {54, 8}, 0.9f, GUN, false},
		{{66, 16}, {56, 6}, 0.9f, GUN, false},
		{{68, 14}, {58, 4}, 0.9f, GUN, false},
		{{52, 24}, {64, 23.2f}, 0.35f, SEAM, false},
		{{17, 24}, {21, 24}, 0.7f, WINDOW, true},
		{{30, 23}, {33, 23}, 0.6f, WINDOW, true},
		{{35, 23}, {38, 23}, 0.6f, WINDOW, true},
		{{40, 23}, {43, 23}, 0.6f, WINDOW, true},
		{{25, 19.5f}, {34, 19.5f}, 0.5f, EYE, true},
		{{63, 30}, {66, 30}, 0.7f, WINDOW, true},
		{{90, 16}, {90, 17.4f}, 0.8f, EYE, true},
		{{92, 16}, {92, 17.4f}, 0.8f, EYE, true},
		{{94, 16}, {94, 17.4f}, 0.8f, EYE, true},
		{{90, 19}, {90, 20.4f}, 0.8f, EYE, true},
		{{92, 19}, {92, 20.4f}, 0.8f, EYE, true},
		{{94, 19}, {94, 20.4f}, 0.8f, EYE, true},
		{{90, 22}, {90, 23.4f}, 0.8f, EYE, true},
		{{92, 22}, {92, 23.4f}, 0.8f, EYE, true},
		{{94, 22}, {94, 23.4f}, 0.8f, EYE, true},
		{{90, 25}, {90, 26.4f}, 0.8f, EYE, true},
		{{92, 25}, {92, 26.4f}, 0.8f, EYE, true},
		{{94, 25}, {94, 26.4f}, 0.8f, EYE, true},
	},
	{
		{{96, 17}, 9, 3.5f, ENGINE_RED},
		{{96, 25.5f}, 9, 3.5f, ENGINE_RED},
		{{96, 17}, 3, 1.8f, {0.9f, 0.8f, 0.6f}},
		{{96, 25.5f}, 3, 1.8f, {0.9f, 0.8f, 0.6f}},
	},
};

// The original shows small craft and missiles as plain blocks
const ShipArt FIGHTER =
{
	{
		{{{14, 19}, {4, 5}, {14, 5}, {32, 18}}, NAVY, 2, 0},
		{{{8, 17}, {30, 15}, {52, 14}, {60, 10}, {68, 10}, {77, 16},
			{99, 21}, {80, 24}, {40, 26}, {8, 24}}, HULL, 5, 0},
		{{{58, 14.5f}, {62, 11.5f}, {67, 11.5f}, {74, 16}},
			{0.25f, 0.55f, 0.75f}, 1.6f, 0},
		{{{12, 23}, {44, 23}, {40, 31}, {12, 31}}, HULL_DARK, 3, 0},
		{{{26, 21}, {62, 21}, {34, 25}, {16, 25}}, NAVY, 1.5f, 0},
	},
	{
		{{44, 18}, {56, 18}, 1.6f, RED, false},
	},
	{
		{{8, 20}, 10, 5, ENGINE_BLUE},
		{{10, 27}, 10, 5, ENGINE_BLUE},
	},
};

const ShipArt BATTLE_POD =
{
	{
		{{{52, 22}, {60, 22}, {70, 31}, {62, 39}, {57, 39}, {63, 31}},
			OLIVE_DARK, 2, 0},
		{{{44, 22}, {52, 22}, {58, 31}, {48, 39}, {43, 39}, {50, 31}},
			OLIVE, 2, 0},
		{{{38, 6}, {46, 2}, {56, 2}, {64, 6}, {67, 13}, {64, 20},
			{56, 25}, {46, 25}, {38, 20}, {35, 13}},
			OLIVE_LIGHT, 11, 0},
	},
	{
		{{40, 18}, {20, 21}, 2, GUN, false},
		{{46, 21}, {27, 26}, 2, GUN, false},
		{{41, 12}, {44, 12}, 4, EYE, true},
	},
	{
		{{66, 14}, 12, 6, ENGINE_ORANGE},
	},
};

const ShipArt MISSILE =
{
	{
		{{{10, 18}, {4, 9}, {16, 9}, {28, 18}}, RED, 2, 0},
		{{{10, 22}, {4, 31}, {16, 31}, {28, 22}}, RED, 2, 0},
		{{{8, 15}, {78, 15}, {78, 25}, {8, 25}}, HULL, 5, 0},
		{{{76, 15}, {84, 15.5f}, {96, 20}, {84, 24.5f}, {76, 25}},
			RED, 5, 0},
	},
	{
		{{66, 15.5f}, {66, 24.5f}, 1.2f, SEAM, false},
	},
	{
		{{6, 20}, 14, 9, ENGINE_ORANGE},
	},
};

const ShipArt* const PICTURES[] = {&MACROSS, &WARSHIP_A, &WARSHIP_B,
	&WARSHIP_C, &WARSHIP_D, &FIGHTER, &BATTLE_POD, &MISSILE};

// Letters of the original title, five of its pixels to a unit
const ShipArt LOGO =
{
	{
		{{{0, 0}, {6, 0}, {10, 6}, {14, 0}, {20, 0}, {20, 12}, {14, 12},
			{14, 8}, {12, 12}, {8, 12}, {6, 8}, {6, 12}, {0, 12}},
			LOGO_BLUE, 1.3f, 0},
		{{{25, 0}, {33, 0}, {37, 4}, {37, 12}, {31, 12}, {31, 10},
			{27, 10}, {27, 12}, {21, 12}, {21, 4}},
			LOGO_BLUE, 1.3f, 0,
			{{27, 8}, {31, 8}, {31, 4}, {30, 3}, {28, 3}, {27, 4}}},
		{{{42, 0}, {52, 0}, {55, 3}, {55, 5}, {49, 5}, {49, 4}, {48, 3},
			{45, 3}, {43, 5}, {43, 7}, {45, 9}, {48, 9}, {49, 8}, {49, 7},
			{55, 7}, {55, 9}, {52, 12}, {42, 12}, {38, 8}, {38, 4}},
			LOGO_BLUE, 1.3f, 0},
		{{{56, 0}, {68, 0}, {70, 2}, {70, 6}, {68, 8}, {70, 10}, {70, 12},
			{65, 12}, {65, 10}, {61, 10}, {61, 12}, {56, 12}},
			LOGO_BLUE, 1.3f, 0,
			{{61, 3}, {65, 3}, {65, 7}, {61, 7}}},
		{{{73, 0}, {83, 0}, {85, 2}, {85, 10}, {83, 12}, {73, 12},
			{71, 10}, {71, 2}},
			LOGO_BLUE, 1.3f, 0,
			{{77, 3}, {79, 3}, {80, 4}, {80, 8}, {79, 9}, {77, 9},
			{76, 8}, {76, 4}}},
		{{{88, 0}, {100, 0}, {100, 3.2f}, {90, 3.2f}, {89.6f, 3.6f},
			{89.6f, 4}, {90, 4.4f}, {99, 4.4f}, {100, 5.4f}, {100, 11},
			{99, 12}, {86, 12}, {86, 8.8f}, {96, 8.8f}, {96.4f, 8.4f},
			{96.4f, 8}, {96, 7.6f}, {87, 7.6f}, {86, 6.6f}, {86, 1},
			{87, 0}},
			LOGO_BLUE, 1.3f, 0},
		{{{103, 0}, {115, 0}, {115, 3.2f}, {105, 3.2f}, {104.6f, 3.6f},
			{104.6f, 4}, {105, 4.4f}, {114, 4.4f}, {115, 5.4f}, {115, 11},
			{114, 12}, {101, 12}, {101, 8.8f}, {111, 8.8f},
			{111.4f, 8.4f}, {111.4f, 8}, {111, 7.6f}, {102, 7.6f},
			{101, 6.6f}, {101, 1}, {102, 0}},
			LOGO_BLUE, 1.3f, 0},
	},
	{},
	{},
};

/**
 * @brief Get the brightness of the armor plates at a point.
 * @param u Horizontal position in drawing units.
 * @param v Vertical position in drawing units.
 * @param size Typical plate size.
 * @param seed Selects the pattern.
 * @return Factor for the brightness.
 */
float PlateTone(float u, float v, float size, unsigned seed)
{
	// Each row has its own plate length, so no brick pattern appears
	float height = size * 0.42f;
	float row = std::floor(v / height);
	float length = size * (1.2f + 3 * Noise(row, 3, seed));
	float shift = u / length + 5 * Noise(row, 7, seed);
	float col = std::floor(shift);
	float kind = Noise(col, row, seed + 50);
	float edgeU = (shift - col) * length;
	float edgeV = v - row * height;
	float tone = 0.93f + 0.14f * kind;
	bool joined = Noise(col, row, seed + 60) < 0.45f;
	if (edgeU < 0.12f || (edgeV < 0.12f && !joined))
		return tone * 0.80f;

	// A few plates carry a vent
	bool vent = kind > 0.80f && edgeU > 0.6f && edgeU < 2.2f &&
		edgeV > height * 0.3f && edgeV < height * 0.75f;
	if (vent && std::fmod(edgeU, 0.4f) < 0.22f)
		return tone * 0.55f;
	return tone;
}

/**
 * @brief Paint one hull part with curved edges and armor plates.
 * @param image Ship picture.
 * @param part Shape and color.
 * @param unit Pixels per drawing unit.
 * @param seed Selects the plate pattern.
 */
void PaintPart(Image& image, const Part& part, float unit, unsigned seed)
{
	// Work on the area around the part only
	constexpr float ROOM = 2;
	Point low = part.outline[0];
	Point high = low;
	for (Point p : part.outline)
	{
		low = {std::min(low.x, p.x), std::min(low.y, p.y)};
		high = {std::max(high.x, p.x), std::max(high.y, p.y)};
	}
	int left = static_cast<int>((low.x + SHIP_MARGIN - ROOM) * unit);
	int top = static_cast<int>((low.y + SHIP_MARGIN - ROOM) * unit);
	int width = static_cast<int>((high.x - low.x + 2 * ROOM) * unit);
	int height = static_cast<int>((high.y - low.y + 2 * ROOM) * unit);
	auto fill = [&](const std::vector<Point>& points) {
		std::vector<Point> outline;
		for (Point p : points)
		{
			outline.push_back({(p.x + SHIP_MARGIN) * unit - left,
				(p.y + SHIP_MARGIN) * unit - top});
		}
		return FillPolygon(width, height, outline);
	};
	Mask shape = fill(part.outline);
	if (!part.hole.empty())
	{
		Mask hole = fill(part.hole);
		for (size_t i = 0; i < shape.values.size(); i++)
		{
			shape.values[i] -= hole.values[i];
		}
	}
	Mask shadow = shape.Blur(static_cast<int>(unit * 0.4f));
	Mask relief = shape.DistanceInside();
	float round = part.roundness * unit;
	for (float& value : relief.values)
	{
		float rest = 1 - std::min(value / round, 1.0f);
		value = round * std::sqrt(1 - rest * rest);
	}
	relief = relief.Blur(static_cast<int>(unit * 0.12f));

	int drop = static_cast<int>(unit * 0.5f);
	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			size_t at = static_cast<size_t>(y) * width + x;
			if (shape.values[at] < 0.5f)
			{
				// Contact shadow on the parts behind
				float dark = shadow.At(x, y - drop) * 0.6f;
				size_t to = static_cast<size_t>(y + top) * image.width +
					x + left;
				float* p = &image.pixels[to * 4];
				for (int c = 0; c < 3; c++)
				{
					p[c] *= 1 - dark;
				}
				continue;
			}

			// Light comes from the upper left, in front of the ship
			float slopeX = (relief.At(x - 1, y) -
				relief.At(x + 1, y)) * 0.5f;
			float slopeY = (relief.At(x, y - 1) -
				relief.At(x, y + 1)) * 0.5f;
			float length = std::sqrt(slopeX * slopeX +
				slopeY * slopeY + 1);
			float facing = (slopeX * -0.25f + slopeY * -0.72f + 0.65f) /
				length;
			float shine = std::pow(std::max(facing, 0.0f), 24.0f);
			float tone = 0.16f + 0.95f * std::max(facing, 0.0f);

			float u = (x + left) / unit;
			float v = (y + top) / unit;
			tone *= 0.90f + 0.20f * Clouds(u * 0.6f, v * 1.5f, seed);
			if (part.plate > 0)
				tone *= PlateTone(u, v, part.plate, seed);

			// Faint blue light from below keeps the underside visible
			float rim = 0.45f * std::max(0.0f,
				slopeX * 0.25f + slopeY * 0.75f) / length;
			Rgb color = {
				part.color.r * (tone + rim * 0.5f) + shine * 0.25f,
				part.color.g * (tone + rim * 0.8f) + shine * 0.25f,
				part.color.b * (tone + rim * 1.4f) + shine * 0.28f};
			image.Blend(x + left, y + top, color, 1);
		}
	}
}

/**
 * @brief Draw a line with round ends.
 * @param image Ship picture.
 * @param stroke Line.
 * @param unit Pixels per drawing unit.
 */
void PaintStroke(Image& image, const Stroke& stroke, float unit)
{
	Point a = {(stroke.from.x + SHIP_MARGIN) * unit,
		(stroke.from.y + SHIP_MARGIN) * unit};
	Point b = {(stroke.to.x + SHIP_MARGIN) * unit,
		(stroke.to.y + SHIP_MARGIN) * unit};
	float half = stroke.width * unit * 0.5f;
	float reach = stroke.light ? half * 4 : half;
	float dx = b.x - a.x;
	float dy = b.y - a.y;
	float square = std::max(dx * dx + dy * dy, 0.001f);
	int right = static_cast<int>(std::max(a.x, b.x) + reach) + 1;
	int bottom = static_cast<int>(std::max(a.y, b.y) + reach) + 1;
	for (int y = static_cast<int>(std::min(a.y, b.y) - reach);
		y <= bottom; y++)
	{
		for (int x = static_cast<int>(std::min(a.x, b.x) - reach);
			x <= right; x++)
		{
			float px = x + 0.5f - a.x;
			float py = y + 0.5f - a.y;
			float t = std::clamp((px * dx + py * dy) / square,
				0.0f, 1.0f);
			float distance = std::hypot(px - t * dx, py - t * dy);
			if (distance <= half)
			{
				// Barrels are lit from above
				float tone = stroke.light ? 1.0f :
					1.0f - 0.6f * (py - t * dy) / half;
				Rgb color = {stroke.color.r * tone,
					stroke.color.g * tone, stroke.color.b * tone};
				image.Blend(x, y, color, 1);
			}
			else if (stroke.light && distance < reach)
			{
				float fall = 1 - (distance - half) / (reach - half);
				image.AddLight(x, y, stroke.color, fall * fall * 0.45f);
			}
		}
	}
}

/**
 * @brief Draw a whole picture.
 * @param art Parts, lines and lights.
 * @param unitsWide Width in drawing units without the margin.
 * @param unitsHigh Height in drawing units without the margin.
 * @param scale Pixels per drawing unit.
 * @param seed Selects the surface pattern.
 * @return Finished picture.
 */
Image RenderArt(const ShipArt& art, int unitsWide, int unitsHigh,
	int scale, unsigned seed)
{
	int smoothing = scale >= LARGE_SCALE ? 2 : 4;
	float unit = static_cast<float>(scale * smoothing);
	Image image((unitsWide + 2 * SHIP_MARGIN) * scale * smoothing,
		(unitsHigh + 2 * SHIP_MARGIN) * scale * smoothing);
	for (const Part& part : art.parts)
	{
		PaintPart(image, part, unit, seed++);
	}
	for (const Stroke& stroke : art.strokes)
	{
		PaintStroke(image, stroke, unit);
	}
	for (const Glow& glow : art.glows)
	{
		Point center = {(glow.center.x + SHIP_MARGIN) * unit,
			(glow.center.y + SHIP_MARGIN) * unit};
		image.AddGlow(center, glow.radiusX * unit, glow.radiusY * unit,
			glow.color);
	}
	return image.Shrink(smoothing);
}

} // namespace

/**
 * @brief Draw a ship.
 * @param index 0 for Macross, 1 to 4 for the enemy types, or one of
 *        the PICTURE_ constants.
 * @param scale Pixels per unit of the original drawing.
 * @return Picture with SHIP_MARGIN units of room on every side.
 */
Image RenderShip(int index, int scale)
{
	return RenderArt(*PICTURES[index], SHIP_WIDTH, SHIP_HEIGHT, scale,
		static_cast<unsigned>(index) * 100);
}

/**
 * @brief Draw the title lettering.
 * @param scale Pixels per drawing unit.
 * @return Picture with SHIP_MARGIN units of room on every side.
 */
Image RenderLogo(int scale)
{
	return RenderArt(LOGO, LOGO_WIDTH, LOGO_HEIGHT, scale, 900);
}
