// EPINOX MIDI - gerador pseudoaleatorio deterministico (SplitMix64).
// Mesma semente => mesma saida em qualquer compilador/plataforma.
#pragma once

#include <cstdint>

namespace epinox {

class Rng {
public:
    explicit Rng(std::uint64_t seed = 1) : state_(seed) {}

    std::uint64_t next() {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ULL);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    }

    // [0, 1)
    double uniform() { return static_cast<double>(next() >> 11) * (1.0 / 9007199254740992.0); }

    // inteiro em [lo, hi] (inclusivo)
    int range(int lo, int hi) {
        if (hi <= lo) return lo;
        return lo + static_cast<int>(next() % static_cast<std::uint64_t>(hi - lo + 1));
    }

    bool chance(double p) { return uniform() < p; }

private:
    std::uint64_t state_;
};

}  // namespace epinox
