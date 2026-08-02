#pragma once
#include <cmath>
#include <cstdint>

namespace bnrl {

// xorshift32 PRNG — fast, deterministic, allocation-free (WASM-safe).
class XorShift32 {
public:
    explicit XorShift32(uint32_t seed = 0x9E3779B9u) : state_(seed ? seed : 0x9E3779B9u) {}

    uint32_t next() {
        state_ ^= state_ << 13;
        state_ ^= state_ >> 17;
        state_ ^= state_ << 5;
        return state_;
    }
    // Uniform in [0, 1).
    float nextFloat() { return (next() >> 8) * (1.0f / 16777216.0f); }

private:
    uint32_t state_;
};

// Gaussian N(0, 1) via Box–Muller. Scale by sigma externally (micro-motion).
class Gaussian {
public:
    explicit Gaussian(uint32_t seed = 12345u) : rng_(seed) {}

    float operator()() {
        float u1 = rng_.nextFloat();
        float u2 = rng_.nextFloat();
        if (u1 < 1e-9f) u1 = 1e-9f;  // guard log(0)
        constexpr float kTwoPi = 6.283185307179586f;
        return std::sqrt(-2.0f * std::log(u1)) * std::cos(kTwoPi * u2);
    }

private:
    XorShift32 rng_;
};

// Sine LFO with phase accumulator (control-rate micro-motion term).
class LFO {
public:
    explicit LFO(float freqHz = 1.0f) : freqHz_(freqHz) {}

    void setFrequency(float f) { freqHz_ = f; }
    void setPhase(float p) { phase_ = p; }

    // Advance one control block at `sampleRate`; returns sin in [-1, 1].
    float next(float sampleRate) {
        float out = std::sin(kTwoPi * phase_);
        phase_ += freqHz_ / sampleRate;
        if (phase_ >= 1.0f) phase_ -= 1.0f;
        return out;
    }

private:
    static constexpr float kTwoPi = 6.283185307179586f;
    float freqHz_;
    float phase_ = 0.0f;
};

}  // namespace bnrl
