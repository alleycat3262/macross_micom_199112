#ifndef SRC_PLATFORM_SPEAKER_H_
#define SRC_PLATFORM_SPEAKER_H_

#include <SDL3/SDL.h>

#include <string>

// Length of one Rumble() step
constexpr int RUMBLE_MS = 55;

/**
 * @brief PC speaker imitation: one square wave voice played from a queue.
 */
class Speaker
{
public:
	Speaker() = default;
	~Speaker();
	Speaker(const Speaker&) = delete;
	Speaker& operator=(const Speaker&) = delete;

	bool Open();
	void Tone(double frequency, int milliseconds);
	void Rumble(int first, int count, int pitch);
	void Play(const std::string& music);
	void Stop();

private:
	SDL_AudioStream* stream = nullptr;
	double phase = 0.0;

	// PLAY settings persist between calls, as in GW-BASIC
	int octave = 4;
	int length = 4;
	int tempo = 120;
	double articulation = 7.0 / 8.0;
};

#endif // SRC_PLATFORM_SPEAKER_H_
