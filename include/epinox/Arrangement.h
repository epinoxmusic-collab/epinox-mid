// EPINOX MIDI - FULL COMPOSITION ENGINE (Fase 5): arranjo por secoes.
// Divide a composicao em secoes de 4 compassos (Intro, Build, Drop, Breakdown, Build 2, Drop 2, Outro) e
// define quais pistas tocam em cada uma. E opcional (GenParams::arrange): desligado, todas as pistas tocam
// do inicio ao fim. Dentro de uma secao ativa a pista nao tem pausas: so entra ou sai nas fronteiras.
#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "epinox/Midi.h"

namespace epinox::gen {

enum TrackBit : unsigned { kBass = 1, kSub = 2, kLead = 4, kArp = 8, kChords = 16, kPads = 32, kDrums = 64, kAllTracks = 127 };

struct Section {
    const char* name;
    int startBar;
    int bars;
    unsigned mask;  // pistas ativas (TrackBit)
};

inline unsigned trackBit(const std::string& name) {
    if (name == "Bass") return kBass;
    if (name == "Sub Bass") return kSub;
    if (name == "Lead") return kLead;
    if (name == "Arp") return kArp;
    if (name == "Chords") return kChords;
    if (name == "Pads") return kPads;
    if (name == "Drums") return kDrums;
    return kAllTracks;  // pista desconhecida: nao filtra
}

inline std::vector<Section> makeArrangement(int totalBars) {
    if (totalBars < 1) throw std::invalid_argument("totalBars deve ser >= 1");
    struct Tpl { const char* name; int weight; unsigned mask; };
    static const Tpl all[] = {
        {"Intro", 1, kBass | kPads | kDrums},
        {"Build", 1, kBass | kArp | kChords | kPads | kDrums},
        {"Drop", 2, kAllTracks},
        {"Breakdown", 1, kLead | kChords | kPads},
        {"Build 2", 1, kBass | kSub | kArp | kChords | kPads | kDrums},
        {"Drop 2", 2, kAllTracks},
        {"Outro", 1, kBass | kSub | kPads | kDrums},
    };
    const int blocks = totalBars / 4;  // blocos de 4 compassos (frases)
    if (blocks < 1) return {{"Drop", 0, totalBars, kAllTracks}};

    std::vector<int> pick;  // indices de `all`
    switch (std::min(blocks, 6)) {
        case 1: pick = {2}; break;
        case 2: pick = {0, 2}; break;
        case 3: pick = {0, 1, 2}; break;
        case 4: pick = {0, 1, 2, 6}; break;
        case 5: pick = {0, 1, 2, 3, 5}; break;
        default: pick = {0, 1, 2, 3, 4, 5}; break;
    }
    int sumW = 0, maxW = 0;
    for (int i : pick) { sumW += all[i].weight; maxW = std::max(maxW, all[i].weight); }
    std::vector<int> counts;
    int used = 0;
    for (int i : pick) {
        counts.push_back(std::max(1, blocks * all[i].weight / sumW));
        used += counts.back();
    }
    std::vector<std::size_t> heavy;  // secoes de maior peso (os Drops) recebem as sobras
    for (std::size_t k = 0; k < pick.size(); ++k)
        if (all[pick[k]].weight == maxW) heavy.push_back(k);
    for (std::size_t t = 0; used < blocks; ++t, ++used) ++counts[heavy[t % heavy.size()]];
    while (used > blocks) {  // por seguranca: tira de quem tem mais de 1 bloco
        auto it = std::max_element(counts.begin(), counts.end());
        if (*it <= 1) break;
        --*it;
        --used;
    }

    std::vector<Section> out;
    int bar = 0;
    for (std::size_t k = 0; k < pick.size(); ++k) {
        out.push_back({all[pick[k]].name, bar, counts[k] * 4, all[pick[k]].mask});
        bar += counts[k] * 4;
    }
    out.back().bars += totalBars - bar;  // compassos que sobram (total nao multiplo de 4) vao para a ultima secao
    return out;
}

// Remove as notas de pistas inativas em cada secao e corta as que passariam do fim da secao.
inline void applyArrangement(midi::Composition& c, const std::vector<Section>& sections) {
    if (sections.empty()) return;
    const double bpb = c.beatsPerBar;
    for (auto& track : c.tracks) {
        const unsigned bit = trackBit(track.name);
        std::vector<midi::Note> kept;
        for (auto n : track.notes) {
            const int bar = static_cast<int>(std::floor(n.start / bpb + 1e-9));
            const Section* sec = &sections.back();
            for (const auto& s : sections)
                if (bar >= s.startBar && bar < s.startBar + s.bars) { sec = &s; break; }
            if (!(sec->mask & bit)) continue;
            const double limit = (sec->startBar + sec->bars) * bpb;
            n.length = std::max(0.01, std::min(n.length, limit - n.start));
            kept.push_back(n);
        }
        track.notes = std::move(kept);
    }
}

}  // namespace epinox::gen
