// EPINOX MIDI - presets de fabrica (sem JUCE, testavel). Cada preset e um ponto de partida completo:
// vertente, tonalidade, escala, tamanho, clima e todos os controles. Mantem as oitavas e a seed do usuario.
#pragma once

#include <vector>

#include "epinox/GenParams.h"
#include "epinox/Genre.h"
#include "epinox/Scale.h"

namespace epinox::gen {

struct FactoryPreset {
    const char* name;
    Genre genre;
    int key;      // 0 = C ... 11 = B
    int scaleId;  // theory::ScaleId
    int bars;     // 1, 2, 4, 8, 16, 32 ou 64
    int bpm;      // sugestao (o plugin segue o BPM do host)
    double density, variation, swing, tension, complexity, groove, humanize, evolve;
    Mood mood;
    bool arrange;
    bool drums;
};

inline const std::vector<FactoryPreset>& factoryPresets() {
    using namespace theory::ScaleId;
    static const std::vector<FactoryPreset> table = {
        {"Melodic Techno Cosmos", Genre::MelodicTechno, 0, Phrygian, 16, 124, 0.55, 0.40, 0.05, 0.60, 0.60, 0.30, 0.30, 0.60, Mood::Dark, true, true},
        {"Dark Warehouse", Genre::Techno, 5, Minor, 8, 134, 0.65, 0.30, 0.00, 0.35, 0.40, 0.20, 0.20, 0.30, Mood::Dark, false, true},
        {"Peak Time Driver", Genre::Techno, 9, Phrygian, 16, 136, 0.70, 0.35, 0.00, 0.40, 0.55, 0.40, 0.25, 0.50, Mood::Dark, true, true},
        {"Hypnotic Minimal", Genre::Minimal, 7, Minor, 8, 127, 0.60, 0.20, 0.05, 0.25, 0.30, 0.30, 0.40, 0.20, Mood::Neutral, false, true},
        {"Sunrise Progressive", Genre::ProgressiveHouse, 2, Dorian, 16, 124, 0.45, 0.45, 0.05, 0.55, 0.55, 0.20, 0.30, 0.60, Mood::Bright, true, true},
        {"Deep Midnight", Genre::DeepHouse, 9, Dorian, 8, 121, 0.35, 0.30, 0.30, 0.55, 0.45, 0.50, 0.50, 0.30, Mood::Neutral, false, true},
        {"Soulful Groove", Genre::House, 7, Mixolydian, 8, 124, 0.50, 0.30, 0.25, 0.50, 0.50, 0.50, 0.40, 0.30, Mood::Bright, false, true},
        {"Tribal Ritual", Genre::Tribal, 2, Phrygian, 8, 128, 0.60, 0.40, 0.15, 0.30, 0.50, 0.40, 0.40, 0.30, Mood::Dark, false, true},
        {"Afro Sunset", Genre::AfroHouse, 4, MinorPentatonic, 16, 122, 0.55, 0.45, 0.20, 0.45, 0.55, 0.50, 0.50, 0.40, Mood::Bright, true, true},
        {"Uplifting Trance", Genre::Trance, 9, HarmonicMinor, 32, 138, 0.65, 0.30, 0.00, 0.55, 0.50, 0.20, 0.15, 0.70, Mood::Neutral, true, true},
        {"Cinematic Intro", Genre::MelodicTechno, 4, Dorian, 8, 122, 0.30, 0.50, 0.00, 0.70, 0.70, 0.10, 0.50, 0.50, Mood::Dark, false, false},
    };
    return table;
}

inline const FactoryPreset& factoryPreset(int index) {
    const auto& t = factoryPresets();
    const int i = index < 0 ? 0 : (index >= static_cast<int>(t.size()) ? static_cast<int>(t.size()) - 1 : index);
    return t[static_cast<std::size_t>(i)];
}

// Aplica o preset sobre `base`: mantem seed, oitavas e respiros; ajusta o resto conforme a vertente do preset.
inline GenParams applyFactoryPreset(GenParams base, int index) {
    const auto& f = factoryPreset(index);
    const auto& pr = genreProfile(f.genre);
    base.genre = f.genre;
    base.scale = theory::Scale(f.key, f.scaleId);
    base.bars = f.bars;
    base.density = f.density; base.variation = f.variation; base.swing = f.swing; base.tension = f.tension;
    base.complexity = f.complexity; base.groove = f.groove; base.humanize = f.humanize; base.evolve = f.evolve;
    base.mood = f.mood; base.arrange = f.arrange;
    base.arpDirection = pr.arpDirection; base.arpOctaves = pr.arpOctaves;
    base.leadSequenced = pr.leadSequenced; base.bassFollowsHarmony = pr.bassFollowsHarmony;
    base.lockHarmony = false;
    return base;
}

}  // namespace epinox::gen
