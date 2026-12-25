#include "platform/speaker.h"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <vector>

namespace
{

constexpr int SAMPLE_RATE = 44100;
constexpr int16_t AMPLITUDE = 3500;

} // namespace

/**
 * @brief Close the audio device.
 */
Speaker::~Speaker()
{
	if (stream != nullptr)
		SDL_DestroyAudioStream(stream);
}

/**
 * @brief Open the default audio device.
 * @return False if there is no usable device; the speaker stays silent.
 */
bool Speaker::Open()
{
	SDL_AudioSpec spec = {SDL_AUDIO_S16, 1, SAMPLE_RATE};
	stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
		&spec, nullptr, nullptr);
	return stream != nullptr && SDL_ResumeAudioStreamDevice(stream);
}

/**
 * @brief Queue a tone (SOUND).
 * @param frequency Pitch in Hz; 0 queues silence.
 * @param milliseconds Duration.
 */
void Speaker::Tone(double frequency, int milliseconds)
{
	if (stream == nullptr || milliseconds <= 0)
		return;
	std::vector<int16_t> samples(SAMPLE_RATE / 1000.0 * milliseconds);
	for (int16_t& sample : samples)
	{
		if (frequency <= 0.0)
		{
			sample = 0;
			continue;
		}
		sample = phase < 0.5 ? AMPLITUDE : -AMPLITUDE;
		phase = std::fmod(phase + frequency / SAMPLE_RATE, 1.0);
	}
	SDL_PutAudioStreamData(stream, samples.data(),
		static_cast<int>(samples.size() * sizeof(int16_t)));
}

/**
 * @brief Queue part of the original explosion sound.
 * @param first First step, starting at 0.
 * @param count Number of steps.
 * @param pitch Added to the frequency.
 */
void Speaker::Rumble(int first, int count, int pitch)
{
	const int STEPS[] = {37, 38, 39, 37, 38, 40, 37, 40, 38, 39,
		37, 39, 40, 37, 38, 39, 40, 37, 38, 39};
	for (int i = first; i < first + count; i++)
	{
		Tone(STEPS[i % 20] + pitch, RUMBLE_MS);
	}
}

/**
 * @brief Queue a tune (PLAY).
 * @param music Upper-case music string using T, O, L, M, P, <, > and notes.
 */
void Speaker::Play(const std::string& music)
{
	// Semitones of A to G above C
	const int SEMITONES[] = {9, 11, 0, 2, 4, 5, 7};
	size_t pos = 0;
	while (pos < music.size())
	{
		char command = music[pos++];
		if (command == 'M')
		{
			char mode = pos < music.size() ? music[pos++] : 'N';
			articulation = mode == 'L' ? 1.0 :
				mode == 'S' ? 3.0 / 4.0 : 7.0 / 8.0;
			continue;
		}
		int value = 0;
		while (pos < music.size() &&
			std::isdigit(static_cast<unsigned char>(music[pos])))
		{
			value = value * 10 + (music[pos++] - '0');
		}
		switch (command)
		{
		case 'T':
			tempo = value;
			continue;
		case 'O':
			octave = value;
			continue;
		case 'L':
			length = value;
			continue;
		case '<':
			octave--;
			continue;
		case '>':
			octave++;
			continue;
		default:
			break;
		}

		double duration = 240000.0 / tempo / (value > 0 ? value : length);
		double dot = duration;
		while (pos < music.size() && music[pos] == '.')
		{
			dot /= 2.0;
			duration += dot;
			pos++;
		}
		if (command == 'P')
		{
			Tone(0.0, static_cast<int>(duration));
		}
		else if (command >= 'A' && command <= 'G')
		{
			// Octave 3 starts at middle C, so its A is 440 Hz
			int semitone = SEMITONES[command - 'A'] - 9 +
				12 * (octave - 3);
			int sounding = static_cast<int>(duration * articulation);
			Tone(440.0 * std::pow(2.0, semitone / 12.0), sounding);
			Tone(0.0, static_cast<int>(duration) - sounding);
		}
	}
}

/**
 * @brief Drop everything that is still queued.
 */
void Speaker::Stop()
{
	if (stream != nullptr)
		SDL_ClearAudioStream(stream);
}
