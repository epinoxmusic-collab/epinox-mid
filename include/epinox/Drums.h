// EPINOX MIDI - PERCUSSAO (Fase 7, camada "Percussao" do mockup). Pista unica no canal MIDI 10 (indice 9), mapa GM:
// kick 36, clap 39, snare 38, rim 37, hat fechado 42, hat aberto 46, shaker 70, conga alta 63 / baixa 64.
// O padrao de cada vertente e fixo (bumbo em todas as batidas, claps nas batidas 2 e 4, hat aberto no contratempo...);
// a seed e a densidade so decidem os hats fantasma, a percussao e as viradas. As pausas fazem parte do padrao ritmico
// da percussao (nao ha linha melodica a manter continua). Opcional: desligada por padrao em generateComposition.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include "epinox/GenParams.h"
#include "epinox/Midi.h"
#include "epinox/Rhythm.h"
#include "epinox/Rng.h"

namespace epinox::gen {

inline constexpr int kDrumChannel = 9;  // canal 10 (indice 9)
namespace drum {
inline constexpr int Kick = 36, Rim = 37, Snare = 38, Clap = 39, ClosedHat = 42, OpenHat = 46, Shaker = 70,
                     CongaHigh = 63, CongaLow = 64;
}

inline midi::Track generateDrums(const GenParams& p) {
    p.validate();
    midi::Track t;
    t.name = "Drums";
    Rng rng(p.seed ^ 0xD2A55D2A55ULL);
    const int spb = p.beatsPerBar * 4;  // passos de semicolcheia por compasso
    const double barBeats = p.beatsPerBar;
    const double density = std::clamp(p.density, 0.0, 1.0);
    const double variation = std::clamp(p.variation, 0.0, 1.0);
    const Genre g = p.genre;

    const bool tribalLike = g == Genre::Tribal || g == Genre::AfroHouse;
    const bool snareInstead = g == Genre::Trance;
    const bool softClap = g == Genre::DeepHouse || g == Genre::MelodicTechno;
    const bool shaker = g == Genre::House || g == Genre::DeepHouse || g == Genre::AfroHouse;

    auto add = [&](int bar, int step, int pitch, int vel, double len = 0.12) {
        midi::Note n;
        n.pitch = pitch;
        n.start = bar * barBeats + step * kStepBeats + rhythm::swingOffsetBeats(step, kStepBeats, p.swing);
        n.length = len;
        n.velocity = std::clamp(vel, 1, 127);
        n.channel = kDrumChannel;
        t.notes.push_back(n);
    };

    // percussao euclidiana (tribal/afro tocam mais; as outras so com densidade alta)
    const int congaHiPulses = tribalLike ? 5 + rng.range(0, 2) : 0;
    const int congaLoPulses = tribalLike ? 3 + rng.range(0, 2) : 0;
    const int rimPulses = (!tribalLike && density > 0.55) ? 3 : 0;
    const int rot = rng.range(0, 3);
    std::vector<bool> hi, lo, rim;
    if (spb >= 4) {
        hi = rhythm::euclidean(std::min(congaHiPulses, spb), spb, rot);
        lo = rhythm::euclidean(std::min(congaLoPulses, spb), spb, rot + 2);
        rim = rhythm::euclidean(std::min(rimPulses, spb), spb, rot + 1);
    }

    for (int bar = 0; bar < p.bars; ++bar) {
        const bool fillBar = (bar % 4 == 3) && rng.chance(variation);
        for (int s = 0; s < spb; ++s) {
            const int inBeat = s % 4;
            const int beat = s / 4;
            if (inBeat == 0) add(bar, s, drum::Kick, beat == 0 ? 118 : 108);                          // quatro no chao
            if (inBeat == 0 && !tribalLike && beat % 2 == 1)                                           // batidas 2 e 4
                add(bar, s, snareInstead ? drum::Snare : drum::Clap, softClap ? 84 : 100);
            if (inBeat == 2) add(bar, s, drum::OpenHat, 82);                                           // contratempo
            if (inBeat % 2 == 1 && rng.chance(density * (shaker ? 1.0 : 0.8)))                        // hats fantasma
                add(bar, s, shaker ? drum::Shaker : drum::ClosedHat, inBeat == 1 ? 58 : 66, 0.08);
            if (!hi.empty() && hi[static_cast<std::size_t>(s)]) add(bar, s, drum::CongaHigh, 82);
            if (!lo.empty() && lo[static_cast<std::size_t>(s)]) add(bar, s, drum::CongaLow, 74);
            if (!rim.empty() && rim[static_cast<std::size_t>(s)] && s % 4 != 0) add(bar, s, drum::Rim, 70);
            const bool backbeatHere = inBeat == 0 && !tribalLike && beat % 2 == 1;                     // clap/snare ja toca aqui
            if (fillBar && beat == p.beatsPerBar - 1 && inBeat != 1 && !backbeatHere)                  // virada na ultima batida
                add(bar, s, snareInstead ? drum::Snare : drum::Clap, 78 + inBeat * 8, 0.1);
        }
    }
    t.sortByStart();
    return t;
}

}  // namespace epinox::gen
