#pragma once

#include <math.h>
#include <stdint.h>

struct PilotWave {
    float phase[2];
    float envelope[2];
    float cue;
    float boost_phase, boost_envelope;
    float navigation_phase, navigation_envelope;
    float drift_phase, drift_envelope;
};

static inline void PilotDriftFrame(struct PilotWave *wave, unsigned int rate, float strength,
    float output[4])
{
    if (strength <= 0) {
        wave->drift_phase = wave->drift_envelope = 0;
        return;
    }
    wave->drift_envelope += (strength - wave->drift_envelope) / (rate * 0.012f);
    const float sample = 0.13f * wave->drift_envelope * sinf(wave->drift_phase * 6.28318531f);
    output[2] += sample;
    output[3] += sample;
    wave->drift_phase += 55.f / rate;
    if (wave->drift_phase >= 1.f)
        wave->drift_phase -= 1.f;
}

static inline void PilotNavigationFrame(struct PilotWave *wave, unsigned int rate, float strength,
    float output[4])
{
    wave->navigation_envelope += (strength - wave->navigation_envelope) /
        (rate * (strength > wave->navigation_envelope ? 0.002f : 0.004f));
    if (!strength && wave->navigation_envelope < 0.0001f) {
        wave->navigation_envelope = wave->navigation_phase = 0;
        return;
    }
    const float click = sinf(wave->navigation_phase * 6.28318531f) * wave->navigation_envelope;
    output[2] += 0.13f * click;
    output[3] += 0.13f * click;
    wave->navigation_phase += 55.0f / rate;
    if (wave->navigation_phase >= 1.0f)
        wave->navigation_phase -= 1.0f;
}

static inline void PilotBoostFrame(struct PilotWave *wave, unsigned int rate, float strength, float output[4])
{
    wave->boost_envelope += (strength - wave->boost_envelope) /
        (rate * (strength > wave->boost_envelope ? 0.003f : 0.010f));
    if (!strength && wave->boost_envelope < 0.0001f) {
        wave->boost_envelope = wave->boost_phase = 0;
        return;
    }
    const float phase = wave->boost_phase * 6.28318531f;
    const float body = sinf(phase) * wave->boost_envelope;
    const float transient = sinf(2.0f * phase) * wave->boost_envelope * strength;
    output[2] += 0.24f * body + 0.045f * transient;
    output[3] += 0.19f * body + 0.050f * transient;
    wave->boost_phase += 54.0f / rate;
    if (wave->boost_phase >= 1.0f)
        wave->boost_phase -= 1.0f;
}

static inline void PilotWaveFrame(struct PilotWave *wave, unsigned int rate,
    uint16_t low, uint16_t high, float low_gain, float cue, float output[4])
{
    const float target[2] = {low / 65535.0f, high / 65535.0f};
    const float frequency[2] = {72.0f, 128.0f};
    float signal[2];
    for (int i = 0; i < 2; ++i) {
        const float seconds = target[i] > wave->envelope[i] ? 0.012f : 0.050f;
        wave->envelope[i] += (target[i] - wave->envelope[i]) / (rate * seconds);
        if (!target[i] && wave->envelope[i] < 0.0001f)
            wave->envelope[i] = 0;
        signal[i] = sinf(wave->phase[i] * 6.28318531f) * wave->envelope[i];
        wave->phase[i] += frequency[i] / rate;
        if (wave->phase[i] >= 1.0f)
            wave->phase[i] -= 1.0f;
    }
    signal[0] *= low_gain;
    wave->cue += (cue - wave->cue) / (rate * 0.012f);
    if (!cue && wave->cue < 0.0001f)
        wave->cue = 0;
    const float extra = 0.075f * wave->cue * sinf(wave->phase[0] * 6.28318531f);
    output[0] = output[1] = 0;
    output[2] = 0.22f * signal[0] + 0.03f * signal[1] + extra;
    output[3] = 0.08f * signal[0] + 0.10f * signal[1] + extra;
}
