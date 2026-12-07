// EPINOX MIDI - RANDOMIZE e presets por vertente (sem JUCE, testavel).
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "epinox/GenParams.h"
#include "epinox/Genre.h"
#include "epinox/Rng.h"
#include "epinox/Scale.h"

namespace epinox::gen {

namespace detail {
inline double round2(double v) { return std::round(v * 100.0) / 100.0; }  // passo dos parametros do plugin
}

// Sorteia tudo que e "musical" dentro do perfil da vertente: tonalidade, escala, densidade, variacao, swing,
// direcao e oitavas do arpejo e seed. Mantem bars, beatsPerBar e as oitavas do baixo/lead.
inline GenParams randomizeParams(GenParams base, Genre genre, Rng& rng) {
    const auto& pr = genreProfile(genre);
    auto between = [&](double a, double b) { return detail::round2(a + (b - a) * rng.uniform()); };
    base.genre = genre;
    // Mood: entre as escalas da vertente, prefere as escuras (Dark) ou as claras (Bright)
    std::vector<int> pool;
    for (int id : pr.scales) {
        const bool darkScale = id == theory::ScaleId::Phrygian || id == theory::ScaleId::HarmonicMinor ||
                               id == theory::ScaleId::Locrian;
        const bool brightScale = id == theory::ScaleId::Major || id == theory::ScaleId::Lydian ||
                                 id == theory::ScaleId::Mixolydian || id == theory::ScaleId::Pentatonic;
        if (base.mood == Mood::Neutral || (base.mood == Mood::Dark && darkScale) ||
            (base.mood == Mood::Bright && brightScale))
            pool.push_back(id);
    }
    if (pool.empty()) pool = pr.scales;  // a vertente nao tem escala desse clima: usa todas
    base.scale = theory::Scale(rng.range(0, 11), pool[static_cast<std::size_t>(rng.range(0, static_cast<int>(pool.size()) - 1))]);
    base.density = between(pr.densityMin, pr.densityMax);
    base.variation = between(pr.variationMin, pr.variationMax);
    base.swing = between(pr.swingMin, pr.swingMax);
    base.arpDirection = rng.chance(0.5) ? pr.arpDirection : static_cast<ArpDirection>(rng.range(0, 3));
    base.arpOctaves = rng.range(1, 3);
    base.leadSequenced = pr.leadSequenced;
    base.bassFollowsHarmony = pr.bassFollowsHarmony;
    base.seed = static_cast<std::uint64_t>(rng.range(0, 9999));
    return base;
}

// SMART VARIATION: devolve uma variacao com os mesmos acordes (progressao travada na seed atual) e padroes novos
// (baixo, lead, arp, ritmo dos acordes). `index` >= 1 escolhe a variacao; a mesma entrada da a mesma saida.
inline GenParams smartVariation(GenParams base, int index) {
    if (!base.lockHarmony) {
        base.harmonySeed = base.seed;
        base.lockHarmony = true;
    }
    Rng rng(base.harmonySeed * 7919ULL + static_cast<std::uint64_t>(std::max(1, index)) * 104729ULL);
    base.seed = static_cast<std::uint64_t>(rng.range(0, 9999));
    return base;
}

// Preset da vertente: valores centrais do perfil. Mantem a tonalidade atual e a seed.
inline GenParams genreDefaults(GenParams base, Genre genre) {
    const auto& pr = genreProfile(genre);
    base.genre = genre;
    base.scale = theory::Scale(base.scale.root(), pr.scales.front());
    base.density = detail::round2((pr.densityMin + pr.densityMax) / 2.0);
    base.variation = detail::round2((pr.variationMin + pr.variationMax) / 2.0);
    base.swing = detail::round2((pr.swingMin + pr.swingMax) / 2.0);
    base.arpDirection = pr.arpDirection;
    base.arpOctaves = pr.arpOctaves;
    base.leadSequenced = pr.leadSequenced;
    base.bassFollowsHarmony = pr.bassFollowsHarmony;
    return base;
}

}  // namespace epinox::gen
