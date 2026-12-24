#include "Audio.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace ln {

namespace {
constexpr float kTwoPi = 6.28318530718f;

float midiToFreq(int midi) {
    return 440.0f * std::pow(2.0f, static_cast<float>(midi - 69) / 12.0f);
}
} // namespace

AudioEngine::~AudioEngine() {
    shutdown();
}

bool AudioEngine::init() {
    if (dev_ != 0) return true;
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0) {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            SDL_Log("Audio init skipped: %s", SDL_GetError());
            return false;
        }
    }

    SDL_AudioSpec want{};
    want.freq = 44100;
    want.format = AUDIO_F32SYS;
    want.channels = 1;
    want.samples = 1024;
    want.callback = &AudioEngine::audioCallback;
    want.userdata = this;

    SDL_AudioSpec have{};
    dev_ = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (dev_ == 0) {
        SDL_Log("SDL_OpenAudioDevice failed: %s", SDL_GetError());
        return false;
    }
    sampleRate_ = (have.freq > 0) ? have.freq : 44100;
    SDL_PauseAudioDevice(dev_, 0);
    return true;
}

void AudioEngine::shutdown() {
    if (dev_ != 0) {
        SDL_CloseAudioDevice(dev_);
        dev_ = 0;
    }
}

void AudioEngine::setSettings(const AudioSettings& settings) {
    if (dev_ == 0) {
        settings_ = settings;
        return;
    }
    SDL_LockAudioDevice(dev_);
    settings_ = settings;
    SDL_UnlockAudioDevice(dev_);
}

void AudioEngine::setInMatch(bool inMatch) {
    if (dev_ == 0) {
        inMatch_ = inMatch;
        return;
    }
    SDL_LockAudioDevice(dev_);
    inMatch_ = inMatch;
    SDL_UnlockAudioDevice(dev_);
}

void AudioEngine::play(SoundEvent ev) {
    if (dev_ == 0 || settings_.sfxVolumePct <= 0) return;
    SDL_LockAudioDevice(dev_);
    switch (ev) {
    case SoundEvent::UiMove:
        spawnVoice(Wave::Sine, 660.0f, 700.0f, 0.045f, 0.14f);
        break;
    case SoundEvent::UiConfirm:
        spawnVoice(Wave::Triangle, 523.25f, 783.99f, 0.11f, 0.22f);
        break;
    case SoundEvent::AutoAttack:
        spawnVoice(Wave::Triangle, 230.0f, 110.0f, 0.07f, 0.18f);
        break;
    case SoundEvent::HitImpact:
        spawnVoice(Wave::Square, 150.0f, 55.0f, 0.08f, 0.16f);
        spawnVoice(Wave::Noise, 400.0f, 200.0f, 0.04f, 0.10f);
        break;
    case SoundEvent::AbilityQ:
        spawnVoice(Wave::Saw, 280.0f, 520.0f, 0.14f, 0.22f);
        break;
    case SoundEvent::AbilityW:
        spawnVoice(Wave::Sine, 440.0f, 660.0f, 0.18f, 0.22f);
        break;
    case SoundEvent::AbilityE:
        spawnVoice(Wave::Noise, 600.0f, 250.0f, 0.11f, 0.18f);
        spawnVoice(Wave::Triangle, 320.0f, 480.0f, 0.12f, 0.18f);
        break;
    case SoundEvent::AbilityR:
        spawnVoice(Wave::Saw, 180.0f, 90.0f, 0.28f, 0.28f);
        spawnVoice(Wave::Square, 360.0f, 540.0f, 0.24f, 0.20f);
        break;
    case SoundEvent::TowerShot:
        spawnVoice(Wave::Square, 185.0f, 92.0f, 0.11f, 0.15f);
        break;
    case SoundEvent::TowerDestroy:
        spawnVoice(Wave::Noise, 200.0f, 60.0f, 0.36f, 0.28f);
        spawnVoice(Wave::Saw, 110.0f, 36.0f, 0.42f, 0.30f);
        break;
    case SoundEvent::ChampKill:
        spawnVoice(Wave::Triangle, 440.0f, 659.25f, 0.24f, 0.26f);
        spawnVoice(Wave::Sine, 554.37f, 880.0f, 0.26f, 0.22f);
        break;
    case SoundEvent::LevelUp:
        spawnVoice(Wave::Sine, 523.25f, 1046.5f, 0.28f, 0.24f);
        break;
    case SoundEvent::ShopBuy:
        spawnVoice(Wave::Sine, 987.77f, 1318.5f, 0.12f, 0.20f);
        break;
    case SoundEvent::Victory:
        spawnVoice(Wave::Triangle, 523.25f, 783.99f, 0.38f, 0.28f);
        spawnVoice(Wave::Sine, 659.25f, 1046.5f, 0.42f, 0.24f);
        break;
    case SoundEvent::Defeat:
        spawnVoice(Wave::Saw, 293.66f, 146.83f, 0.42f, 0.24f);
        break;
    }
    SDL_UnlockAudioDevice(dev_);
}

void AudioEngine::spawnVoice(Wave wave, float freqStart, float freqEnd, float duration, float gain) {
    Voice* slot = nullptr;
    for (auto& v : voices_) {
        if (!v.active) {
            slot = &v;
            break;
        }
    }
    if (!slot) {
        slot = &voices_[0];
    }
    slot->active = true;
    slot->wave = wave;
    slot->freqStart = freqStart;
    slot->freqEnd = freqEnd;
    slot->duration = std::max(0.01f, duration);
    slot->elapsed = 0.0f;
    slot->gain = gain;
    slot->phase = 0.0f;
}

void AudioEngine::audioCallback(void* userdata, Uint8* stream, int len) {
    auto* self = static_cast<AudioEngine*>(userdata);
    const int sampleCount = len / static_cast<int>(sizeof(float));
    auto* out = reinterpret_cast<float*>(stream);
    std::memset(out, 0, static_cast<size_t>(len));
    if (self && sampleCount > 0) {
        self->mix(out, sampleCount);
    }
}

void AudioEngine::mix(float* out, int sampleCount) {
    const float dt = 1.0f / static_cast<float>(sampleRate_);
    const float sfxGain = std::clamp(static_cast<float>(settings_.sfxVolumePct) / 100.0f, 0.0f, 1.0f);
    const float bgmGain = std::clamp(static_cast<float>(settings_.bgmVolumePct) / 100.0f, 0.0f, 1.0f) *
                          (inMatch_ ? 0.10f : 0.06f);

    // D minor pentatonic bass + arp loop (120 BPM -> 0.25s per eighth note)
    static constexpr int kBassMidi[8] = {38, 38, 41, 41, 43, 43, 45, 41};
    static constexpr int kArpMidi[8]  = {62, 65, 69, 72, 69, 65, 64, 62};

    for (int i = 0; i < sampleCount; ++i) {
        float sample = 0.0f;

        if (bgmGain > 0.001f) {
            const double stepTime = bgmTime_ * 4.0; // 4 steps/sec
            const int step = static_cast<int>(stepTime) & 7;
            const float stepFrac = static_cast<float>(stepTime - std::floor(stepTime));
            const float env = std::exp(-stepFrac * 4.5f);
            const float bassFreq = midiToFreq(kBassMidi[step]);
            const float arpFreq = midiToFreq(kArpMidi[step]);
            const float bass = std::sin(static_cast<float>(bgmTime_) * kTwoPi * bassFreq);
            const float arp = std::sin(static_cast<float>(bgmTime_) * kTwoPi * arpFreq) * (inMatch_ ? 0.45f : 0.25f);
            sample += (bass * 0.7f + arp) * env * bgmGain;
            bgmTime_ += static_cast<double>(dt);
        }

        if (sfxGain > 0.001f) {
            for (auto& v : voices_) {
                if (!v.active) continue;
                const float t = v.elapsed / v.duration;
                if (t >= 1.0f) {
                    v.active = false;
                    continue;
                }
                const float freq = v.freqStart + (v.freqEnd - v.freqStart) * t;
                const float env = (t < 0.08f) ? (t / 0.08f) : (1.0f - (t - 0.08f) / 0.92f);
                v.phase += freq * dt;
                if (v.phase >= 1.0f) v.phase -= std::floor(v.phase);

                float osc = 0.0f;
                switch (v.wave) {
                case Wave::Sine:
                    osc = std::sin(v.phase * kTwoPi);
                    break;
                case Wave::Square:
                    osc = (v.phase < 0.5f) ? 0.65f : -0.65f;
                    break;
                case Wave::Triangle:
                    osc = 1.0f - 4.0f * std::abs(v.phase - 0.5f);
                    break;
                case Wave::Saw:
                    osc = 2.0f * v.phase - 1.0f;
                    break;
                case Wave::Noise:
                    noiseState_ = noiseState_ * 1664525u + 1013904223u;
                    osc = (static_cast<float>(noiseState_ >> 16) / 32767.5f) - 1.0f;
                    break;
                }

                sample += osc * env * v.gain * sfxGain;
                v.elapsed += dt;
            }
        }

        out[i] = std::clamp(sample, -0.85f, 0.85f);
    }
}

} // namespace ln
