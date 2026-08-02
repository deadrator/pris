// bnrl_tool — Phase 1 CLI entry point.
// Currently a foundation self-test stub that exercises the Layer 0 modules
// (vec3 conventions + RNG statistics). Replaced by the full pipeline once the
// BinauralPhysicsEngine lands: load vocals.wav -> render at static XYZ ->
// write test_output.wav.

#include "dsp/rng.hpp"
#include "math/vec3.hpp"
#include "util/log.hpp"

#include <cmath>

int main() {
    bnrl::logInfo("BNRL foundation self-test");
    bnrl::logInfo("----------------------------");

    // vec3 coordinate conventions (physics.md §1).
    constexpr double kDeg = 57.29577951308232;
    bnrl::Vec3 front{0, 0, 1}, right{1, 0, 0}, back{0, 0, -1}, up{0, 1, 0};
    bnrl::logInfo("front  az=%6.2f°  el=%6.2f°  (expect 0, 0)", front.azimuth() * kDeg, front.elevation() * kDeg);
    bnrl::logInfo("right  az=%6.2f°  el=%6.2f°  (expect +90, 0)", right.azimuth() * kDeg, right.elevation() * kDeg);
    bnrl::logInfo("back   az=%6.2f°  el=%6.2f°  (expect ±180, 0)", back.azimuth() * kDeg, back.elevation() * kDeg);
    bnrl::logInfo("up     az=%6.2f°  el=%6.2f°  (expect 0, +90)", up.azimuth() * kDeg, up.elevation() * kDeg);

    // Gaussian statistics check (Box–Muller correctness).
    bnrl::Gaussian g(42u);
    constexpr int kN = 200000;
    double sum = 0.0, sumSq = 0.0;
    for (int i = 0; i < kN; ++i) {
        double v = g();
        sum += v;
        sumSq += v * v;
    }
    double mean = sum / kN;
    double stddev = std::sqrt(sumSq / kN - mean * mean);
    bnrl::logInfo("gaussian mean=%.4f std=%.4f (expect ~0.000, ~1.000)", mean, stddev);

    return 0;
}
