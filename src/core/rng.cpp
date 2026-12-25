#include "core/rng.h"

/**
 * @brief Create a generator with a fixed seed.
 * @param seed Seed value; equal seeds give equal games.
 */
Rng::Rng(uint32_t seed) : engine(seed)
{
}

/**
 * @brief Roll like CINT(RND*n).
 *
 * The result is rounded, so 0 and n come up half as often as the values
 * between them. The original odds depend on this.
 *
 * @param n Upper bound, inclusive.
 * @return Value from 0 to n.
 */
int Rng::Roll(int n)
{
	if (n <= 0)
		return 0;
	// Half steps keep the arithmetic exact on every platform
	uint32_t half = static_cast<uint32_t>(
		(static_cast<uint64_t>(engine()) * (2u * n)) >> 32);
	return static_cast<int>((half + 1) / 2);
}
