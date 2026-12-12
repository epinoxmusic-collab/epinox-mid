// EPINOX MIDI - geracao em lote: N variacoes da mesma configuracao, cada uma com seed e variacao diferentes.
// Nao altera nenhum gerador: so escolhe os parametros de cada item e (opcionalmente) fica com uma unica pista.
// Deterministico: a mesma configuracao e o mesmo indice dao sempre a mesma saida.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#include "epinox/Composition.h"

namespace epinox::gen {

// Quais pistas entram quando o lote e da composicao completa.
struct LayerMask {
    bool lead = true, arp = true, chords = true, pads = true, bass = true, sub = true, drums = false;
};

// Parametros do item `index` (0-based). A seed muda a cada item (passo 7919, primo com 10000: sem repeticao para
// ate 10000 itens) e a variacao percorre 0.10..0.90 pela razao aurea (sem repeticao). Com `keepHarmony` a
// progressao fica travada na seed de partida (mesmos acordes, exceto o fim de frase, que depende da variacao).
inline GenParams batchParams(GenParams base, int index, bool keepHarmony) {
    if (keepHarmony && !base.lockHarmony) {
        base.harmonySeed = base.seed;
        base.lockHarmony = true;
    }
    const auto i1 = static_cast<std::uint64_t>(std::max(0, index)) + 1;
    base.seed = (base.seed + i1 * 7919ULL) % 10000ULL;
    const double f = std::fmod(base.variation + static_cast<double>(i1) * 0.6180339887498949, 1.0);
    base.variation = 0.10 + 0.80 * f;
    return base;
}

// Composicao do item `index`. Com `onlyTrack` ("Lead", "Arp", "Chords", "Pads", "Bass", "Sub Bass", "Drums")
// devolve so essa pista (ela e gerada mesmo que `mask` a desligue). Vazio = composicao completa conforme `mask`.
inline midi::Composition batchComposition(const GenParams& base, int index, bool keepHarmony, double bpm,
                                          LayerMask mask = {}, const std::string& onlyTrack = {}) {
    if (!onlyTrack.empty()) {
        mask = LayerMask{false, false, false, false, false, false, false};
        if (onlyTrack == "Lead") mask.lead = true;
        else if (onlyTrack == "Arp") mask.arp = true;
        else if (onlyTrack == "Chords") mask.chords = true;
        else if (onlyTrack == "Pads") mask.pads = true;
        else if (onlyTrack == "Bass") mask.bass = true;
        else if (onlyTrack == "Sub Bass") mask.sub = true;
        else if (onlyTrack == "Drums") mask.drums = true;
    }
    auto c = generateComposition(batchParams(base, index, keepHarmony), bpm, mask.lead, mask.arp, mask.chords, mask.pads,
                                 mask.bass, mask.sub, mask.drums);
    if (!onlyTrack.empty())
        c.tracks.erase(std::remove_if(c.tracks.begin(), c.tracks.end(), [&](const midi::Track& t) { return t.name != onlyTrack; }),
                       c.tracks.end());
    return c;
}

}  // namespace epinox::gen
