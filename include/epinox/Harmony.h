// EPINOX MIDI - Music Theory Engine: progressao harmonica compartilhada.
// A progressao (grau da tonica do acorde em cada compasso) e a "memoria" harmonica que Lead, Arp
// (e, nas proximas fases, Chords/Pads) consultam para soarem coerentes entre si.
#pragma once

#include <vector>

#include "epinox/GenParams.h"
#include "epinox/Rng.h"

namespace epinox::harmony {

// Um grau (0..size-1) por compasso. Progressoes-base em graus da escala, reduzidas ao tamanho dela.
inline std::vector<int> progression(const gen::GenParams& p) {
    p.validate();
    static const int presets[][4] = {{0, 5, 2, 6}, {0, 3, 5, 4}, {0, 6, 5, 6}, {0, 0, 5, 3}, {0, 4, 5, 3}};
    Rng rng((p.lockHarmony ? p.harmonySeed : p.seed) ^ 0xC0FFEE1234567ULL);
    const int n = p.scale.size();
    const auto& allowed = gen::genreProfile(p.genre).progressions;
    const auto& base = presets[allowed[static_cast<std::size_t>(rng.range(0, static_cast<int>(allowed.size()) - 1))]];
    std::vector<int> out;
    out.reserve(static_cast<std::size_t>(p.bars));
    for (int bar = 0; bar < p.bars; ++bar) {
        int deg = base[bar % 4] % n;
        if (bar % 4 == 3 && rng.chance(p.variation * 0.5)) deg = 4 % n;  // fim de frase: dominante
        out.push_back(deg);
    }
    return out;
}

// Graus do acorde (tercas empilhadas dentro da escala) a partir do grau-raiz.
inline std::vector<int> chordDegrees(int rootDegree, int voices = 3) {
    std::vector<int> c;
    for (int i = 0; i < voices; ++i) c.push_back(rootDegree + 2 * i);
    return c;
}

// Classes de altura (0..11) do acorde do compasso.
inline std::vector<int> chordPitchClasses(const gen::GenParams& p, int rootDegree, int voices = 3) {
    std::vector<int> pcs;
    const int root = p.scale.rootMidi(4);
    for (int d : chordDegrees(rootDegree, voices)) pcs.push_back(((p.scale.degreeToPitch(d, root) % 12) + 12) % 12);
    return pcs;
}

}  // namespace epinox::harmony
