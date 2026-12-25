#ifndef SRC_CORE_RNG_H_
#define SRC_CORE_RNG_H_

#include <cstdint>
#include <random>

/**
 * @brief Random source that reproduces the CINT(RND*n) idiom of the original.
 */
class Rng
{
public:
	explicit Rng(uint32_t seed);

	int Roll(int n);

private:
	std::mt19937 engine;
};

#endif // SRC_CORE_RNG_H_
