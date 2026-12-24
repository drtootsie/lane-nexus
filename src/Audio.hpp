#pragma once

#include "Types.hpp"
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#include <array>
#include <cstdint>

namespace ln {

/// Procedural SDL2 audio synthesizer for SFX and ambient MOBA BGM.
/// Zero external asset or SDL2_mixer dependencies; safe no-op if audio device is unavailable.
class AudioEngine {
public:
    AudioEngine() = default;
    ~AudioEngine();

    AudioEngine(const AudioEngine&) = delete;
    AudioEngine& operator=(const AudioEngine&) = delete;

    bool init();
    void shutdown();

    void play(SoundEvent ev);
    void setSettings(const AudioSettings& settings);
    void setInMatch(bool inMatch);

private:
    enum class Wave : uint8_t { Sine = 0, Square, Triangle, Saw, Noise };

    struct Voice {
        bool active = false;
        Wave wave = Wave::Sine;
        float freqStart = 440.0f;
        float freqEnd = 440.0f;
        float duration = 0.1f;
        float elapsed = 0.0f;
        float gain = 0.25f;
        float phase = 0.0f;
    };

    static void audioCallback(void* userdata, Uint8* stream, int len);
    void mix(float* out, int sampleCount);
    void spawnVoice(Wave wave, float freqStart, float freqEnd, float duration, float gain);

    SDL_AudioDeviceID dev_ = 0;
    int sampleRate_ = 44100;
    AudioSettings settings_{};
    bool inMatch_ = false;
    double bgmTime_ = 0.0;
    uint32_t noiseState_ = 0x12345678u;
    std::array<Voice, 16> voices_{};
};

} // namespace ln
