// EPINOX MIDI - Fase 6: GROOVE e HUMANIZE aplicados sobre a composicao pronta.
// Ambos so mexem em velocity e em microtiming: nao criam nem removem notas e nao mudam alturas
// (a regra "sem respiros" continua valendo). Com amount = 0 a composicao sai identica.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "epinox/Midi.h"
#include "epinox/Rng.h"

namespace epinox::gen {

namespace detail {
inline bool isMonophonicTrack(const std::string& name) {
    return name == "Bass" || name == "Sub Bass" || name == "Lead" || name == "Arp";
}
inline int clampVel(int v) { return std::clamp(v, 1, 127); }
}  // namespace detail

// GROOVE: acentos fixos na grade de semicolcheias (batida forte > contratempo > fraca) e um pequeno
// atraso nas semicolcheias de numero impar ("push/lag"). Sem aleatoriedade.
inline void applyGroove(midi::Composition& c, double amount) {
    if (amount <= 0.0) return;
    static const int accent[4] = {10, -8, 5, -6};  // posicao da semicolcheia dentro da batida
    for (auto& t : c.tracks) {
        const bool mono = detail::isMonophonicTrack(t.name);
        for (auto& n : t.notes) {
            const int step = static_cast<int>(std::lround(n.start / 0.25));
            const bool onGrid = std::fabs(n.start - step * 0.25) < 1e-6;
            if (!onGrid) continue;
            n.velocity = detail::clampVel(n.velocity + static_cast<int>(std::lround(accent[((step % 4) + 4) % 4] * amount)));
            if (mono && (step % 2 != 0)) {  // so as semicolcheias fracas atrasam, o fim da nota nao muda
                const double lag = 0.03 * amount;
                n.start += lag;
                n.length = std::max(0.01, n.length - lag);
            }
        }
        t.sortByStart();
    }
}

// HUMANIZE: variacao aleatoria (deterministica pela seed) de timing e velocity. Notas que comecam juntas
// (acordes) recebem o mesmo desvio de timing. O fim de cada nota nunca passa do original; pistas monofonicas
// nunca se sobrepoem.
inline void applyHumanize(midi::Composition& c, double amount, std::uint64_t seed) {
    if (amount <= 0.0) return;
    const double maxShift = 0.03 * amount;  // beats (~15 ms a 120 BPM com amount = 1)
    const int velRange = static_cast<int>(std::lround(14 * amount));
    int ti = 0;
    for (auto& t : c.tracks) {
        Rng rng(seed * 1000003ULL + static_cast<std::uint64_t>(ti++) * 7919ULL + 17ULL);
        t.sortByStart();
        double lastStart = -1.0, lastDt = 0.0;
        for (auto& n : t.notes) {
            double dt;
            if (std::fabs(n.start - lastStart) < 1e-9) dt = lastDt;
            else { dt = (rng.uniform() * 2.0 - 1.0) * maxShift; lastStart = n.start; lastDt = dt; }
            const double end = n.start + n.length;
            n.start = std::max(0.0, n.start + dt);
            n.length = std::max(0.01, end - n.start);  // o fim nao se move
            n.velocity = detail::clampVel(n.velocity + rng.range(-velRange, velRange));
        }
        t.sortByStart();
        if (detail::isMonophonicTrack(t.name))
            for (std::size_t i = 0; i + 1 < t.notes.size(); ++i) {
                const double gap = t.notes[i + 1].start - t.notes[i].start;
                if (gap > 0.0 && t.notes[i].length > gap) t.notes[i].length = gap;
            }
    }
}

}  // namespace epinox::gen
