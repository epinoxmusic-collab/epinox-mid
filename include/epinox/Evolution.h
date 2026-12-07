// EPINOX MIDI - Fase 6: PATTERN EVOLUTION. A composicao "cresce" a cada frase de 4 compassos:
//  - dinamica: a velocity sobe compasso a compasso dentro da frase (0, +6, +12, +18 com evolve = 1);
//  - virada: no ultimo compasso da frase, a ultima batida do Lead e do Arp pode subir uma oitava.
// So mexe em velocity e em oitavas (mesma classe de altura): nao cria nem remove notas, nao muda o ritmo.
// Com amount = 0 a composicao sai identica.
#pragma once

#include <algorithm>
#include <cmath>

#include "epinox/Humanize.h"
#include "epinox/Midi.h"
#include "epinox/Rng.h"

namespace epinox::gen {

inline void applyEvolution(midi::Composition& c, double amount, std::uint64_t seed) {
    if (amount <= 0.0) return;
    const double bpb = c.beatsPerBar;
    int ti = 0;
    for (auto& t : c.tracks) {
        Rng rng(seed * 2654435761ULL + static_cast<std::uint64_t>(ti++) * 40503ULL + 99ULL);
        t.sortByStart();
        const bool liftable = t.name == "Lead" || t.name == "Arp";
        for (auto& n : t.notes) {
            const int bar = static_cast<int>(std::floor(n.start / bpb + 1e-9));
            const int pos = bar % 4;  // posicao dentro da frase
            n.velocity = detail::clampVel(n.velocity + static_cast<int>(std::lround(6.0 * pos * amount)));
            const double inBar = n.start - bar * bpb;
            if (liftable && pos == 3 && inBar >= bpb - 1.0 - 1e-9 && n.pitch + 12 <= 108 && rng.chance(0.5 * amount))
                n.pitch += 12;
        }
    }
}

}  // namespace epinox::gen
