// EPINOX MIDI - ARP GENERATOR (Fase 3).
// Arpeja o acorde de cada compasso (4 vozes por tercas empilhadas, 1 a 3 oitavas).
// Direcoes: Up, Down, UpDown, Random. Densidade alta = semicolcheias, baixa = colcheias.
#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>

#include "epinox/GenParams.h"
#include "epinox/Harmony.h"
#include "epinox/Midi.h"
#include "epinox/Rhythm.h"
#include "epinox/Rng.h"
#include "epinox/Scale.h"

namespace epinox::gen {

inline midi::Track generateArp(const GenParams& p, const std::vector<int>& prog) {
    p.validate();
    if (prog.empty()) throw std::invalid_argument("progressao vazia");
    const double density = std::clamp(p.density, 0.0, 1.0);
    const double variation = std::clamp(p.variation, 0.0, 1.0);
    const double breath = std::clamp(p.breath, 0.0, 1.0);
    Rng rng(p.seed ^ 0xA2B2C2D2E2F2ULL);

    const int n = p.scale.size();
    const int spb = p.beatsPerBar * 4;
    const double barBeats = p.beatsPerBar;
    const int rate = density > genreProfile(p.genre).arpSixteenthAbove ? 1 : 2;  // passos por nota
    const int rootMidi = p.scale.rootMidi(p.arpOctave);

    midi::Track t;
    t.name = "Arp";

    for (int bar = 0; bar < p.bars; ++bar) {
        const int chordRoot = prog[static_cast<std::size_t>(bar) % prog.size()];

        std::vector<int> pool;  // graus, do mais grave ao mais agudo
        for (int o = 0; o < p.arpOctaves; ++o)
            for (int v = 0; v < 4; ++v) pool.push_back(chordRoot + 2 * v + n * o);

        // o compasso inteiro sobe/desce de oitava junto, para nao quebrar a ordem do arpejo
        int shift = 0;
        auto pitchOf = [&](int degree) { return p.scale.degreeToPitch(degree, rootMidi) + shift; };
        while (pitchOf(pool.back()) > 100) shift -= 12;
        while (pitchOf(pool.front()) < 36) shift += 12;

        ArpDirection dir = p.arpDirection;
        if (rng.chance(variation * 0.3)) {  // variacao: inverte a direcao neste compasso
            if (dir == ArpDirection::Up) dir = ArpDirection::Down;
            else if (dir == ArpDirection::Down) dir = ArpDirection::Up;
        }

        std::vector<int> seq = pool;
        if (dir == ArpDirection::Down) {
            std::reverse(seq.begin(), seq.end());
        } else if (dir == ArpDirection::UpDown) {
            for (int i = static_cast<int>(pool.size()) - 2; i >= 1; --i) seq.push_back(pool[static_cast<std::size_t>(i)]);
        }

        std::size_t k = 0;
        for (int s = 0; s < spb; s += rate) {
            if (s != 0 && breath > 0.0 && rng.chance(breath * 0.35)) continue;  // pausa so se o usuario pediu (breath)
            const int degree = (dir == ArpDirection::Random)
                                   ? pool[static_cast<std::size_t>(rng.range(0, static_cast<int>(pool.size()) - 1))]
                                   : seq[k % seq.size()];
            ++k;
            midi::Note note;
            note.pitch = std::clamp(pitchOf(degree), 0, 127);
            note.start = bar * barBeats + s * kStepBeats + rhythm::swingOffsetBeats(s, kStepBeats, p.swing);
            note.length = rate * kStepBeats * 0.8;
            note.velocity = std::clamp((s % 4 == 0 ? 100 : 80) + rng.range(-5, 5), 1, 127);
            note.channel = 3;
            t.notes.push_back(note);
        }
    }
    // monofonico: o swing atrasa o inicio das notas impares; nenhuma pode invadir a seguinte
    const double total = barBeats * p.bars;
    for (std::size_t i = 0; i < t.notes.size(); ++i) {
        const double limit = (i + 1 < t.notes.size()) ? t.notes[i + 1].start : total;
        t.notes[i].length = std::max(0.05, std::min(t.notes[i].length, limit - t.notes[i].start - 0.01));
    }
    return t;
}

}  // namespace epinox::gen
