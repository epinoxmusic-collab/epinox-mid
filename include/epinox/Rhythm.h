// EPINOX MIDI - Rhythm Engine: padroes euclidianos, swing e humanizacao.
#pragma once

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "epinox/Midi.h"
#include "epinox/Rng.h"

namespace epinox::rhythm {

// Distribui `pulses` golpes o mais uniformemente possivel em `steps` passos; `rotation` desloca o padrao.
inline std::vector<bool> euclidean(int pulses, int steps, int rotation = 0) {
    if (steps <= 0) throw std::invalid_argument("steps deve ser > 0");
    if (pulses < 0 || pulses > steps) throw std::invalid_argument("pulses fora de 0..steps");
    std::vector<bool> p(static_cast<std::size_t>(steps), false);
    for (int i = 0; i < steps; ++i) {
        const int src = ((i + rotation) % steps + steps) % steps;
        p[static_cast<std::size_t>(i)] = (static_cast<long long>(src) * pulses) % steps < pulses;
    }
    return p;
}

inline std::vector<bool> rotated(const std::vector<bool>& p, int by) {
    if (p.empty()) return p;
    const int n = static_cast<int>(p.size());
    std::vector<bool> r(p.size());
    for (int i = 0; i < n; ++i) r[static_cast<std::size_t>(((i + by) % n + n) % n)] = p[static_cast<std::size_t>(i)];
    return r;
}

// Atraso (em beats) dos passos impares da grade. swing 0..1; 1 = atraso de metade do passo.
inline double swingOffsetBeats(int stepIndex, double stepBeats, double swing) {
    return (stepIndex % 2 != 0) ? std::clamp(swing, 0.0, 1.0) * stepBeats * 0.5 : 0.0;
}

// Variacoes pequenas de timing (beats) e velocity. Mantem start >= 0 e velocity 1..127.
inline void humanize(midi::Track& t, Rng& rng, double timingBeats, int velocityRange) {
    for (auto& n : t.notes) {
        const double dt = (rng.uniform() * 2.0 - 1.0) * timingBeats;
        n.start = std::max(0.0, n.start + dt);
        n.velocity = std::clamp(n.velocity + rng.range(-velocityRange, velocityRange), 1, 127);
    }
    t.sortByStart();
}

}  // namespace epinox::rhythm
