#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace bnrl {

// Deinterleaved mono float32 buffer with sample-rate metadata.
// The engine input format: one mono audio object at a time.
struct MonoBuffer {
    std::vector<float> samples;
    uint32_t sampleRate = 0;

    std::size_t size() const { return samples.size(); }
    bool empty() const { return samples.empty(); }
};

// One rendered output frame: interleaved stereo (headphone target, L/R).
struct StereoFrame {
    float left = 0.0f;
    float right = 0.0f;
};

}  // namespace bnrl
