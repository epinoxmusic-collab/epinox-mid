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
        // ---- lote 2 (v0.12.0): 30 presets, 3 a 5 por vertente
        {"Industrial Pulse", Genre::Techno, 6, Phrygian, 8, 136, 0.72, 0.25, 0.00, 0.30, 0.35, 0.20, 0.15, 0.30, Mood::Dark, false, true},
        {"Rave Bunker", Genre::Techno, 0, HarmonicMinor, 16, 138, 0.75, 0.30, 0.00, 0.45, 0.50, 0.30, 0.20, 0.55, Mood::Dark, true, true},
        {"Rolling Tunnel", Genre::Techno, 2, Minor, 8, 133, 0.68, 0.35, 0.00, 0.30, 0.40, 0.25, 0.20, 0.40, Mood::Neutral, false, true},
        {"Acid Rain", Genre::Techno, 4, Minor, 8, 132, 0.65, 0.50, 0.10, 0.40, 0.65, 0.40, 0.30, 0.35, Mood::Dark, false, true},
        {"Berlin Basement", Genre::Techno, 8, Phrygian, 16, 135, 0.60, 0.25, 0.00, 0.35, 0.35, 0.15, 0.35, 0.30, Mood::Dark, true, true},
        {"Afterglow", Genre::MelodicTechno, 9, Minor, 16, 123, 0.50, 0.40, 0.05, 0.60, 0.60, 0.30, 0.30, 0.60, Mood::Neutral, true, true},
        {"Northern Lights", Genre::MelodicTechno, 2, Dorian, 16, 124, 0.45, 0.45, 0.05, 0.65, 0.65, 0.20, 0.35, 0.70, Mood::Bright, true, true},
        {"Crystal Horizon", Genre::MelodicTechno, 6, Minor, 32, 125, 0.50, 0.40, 0.00, 0.60, 0.55, 0.25, 0.30, 0.75, Mood::Neutral, true, true},
        {"Midnight Drive", Genre::MelodicTechno, 0, HarmonicMinor, 8, 126, 0.55, 0.35, 0.05, 0.55, 0.50, 0.35, 0.25, 0.40, Mood::Dark, false, true},
        {"Sunset Boulevard", Genre::ProgressiveHouse, 7, Mixolydian, 16, 124, 0.40, 0.50, 0.05, 0.50, 0.50, 0.20, 0.35, 0.60, Mood::Bright, true, true},
        {"Deep Forest", Genre::ProgressiveHouse, 4, Dorian, 16, 123, 0.35, 0.45, 0.10, 0.55, 0.55, 0.20, 0.40, 0.55, Mood::Neutral, true, true},
        {"Horizon Line", Genre::ProgressiveHouse, 9, Minor, 32, 126, 0.45, 0.40, 0.05, 0.50, 0.50, 0.25, 0.30, 0.70, Mood::Neutral, true, true},
        {"Chicago Classic", Genre::House, 0, Mixolydian, 8, 124, 0.50, 0.25, 0.30, 0.45, 0.40, 0.50, 0.40, 0.25, Mood::Bright, false, true},
        {"Piano House", Genre::House, 5, Major, 8, 122, 0.45, 0.30, 0.25, 0.50, 0.45, 0.40, 0.40, 0.30, Mood::Bright, false, true},
        {"Funky Disco", Genre::House, 9, Dorian, 8, 125, 0.55, 0.35, 0.35, 0.45, 0.50, 0.60, 0.45, 0.30, Mood::Neutral, false, true},
        {"Late Night Lounge", Genre::DeepHouse, 2, Dorian, 8, 120, 0.30, 0.30, 0.35, 0.55, 0.50, 0.50, 0.50, 0.30, Mood::Neutral, false, true},
        {"Velvet Room", Genre::DeepHouse, 7, MelodicMinor, 8, 121, 0.28, 0.35, 0.30, 0.60, 0.55, 0.45, 0.50, 0.35, Mood::Dark, false, true},
        {"Ocean Drive", Genre::DeepHouse, 0, Mixolydian, 16, 122, 0.32, 0.30, 0.30, 0.50, 0.45, 0.40, 0.45, 0.50, Mood::Bright, true, true},
        {"Jungle Drums", Genre::Tribal, 9, Phrygian, 8, 128, 0.65, 0.40, 0.15, 0.30, 0.50, 0.40, 0.40, 0.30, Mood::Dark, false, true},
        {"Shaman Dance", Genre::Tribal, 2, MinorPentatonic, 8, 126, 0.60, 0.45, 0.15, 0.25, 0.55, 0.45, 0.45, 0.35, Mood::Dark, false, true},
        {"Desert Caravan", Genre::Tribal, 4, HarmonicMinor, 16, 130, 0.62, 0.40, 0.10, 0.35, 0.50, 0.35, 0.35, 0.50, Mood::Neutral, true, true},
        {"Savanna Sunrise", Genre::AfroHouse, 0, Dorian, 16, 122, 0.50, 0.45, 0.20, 0.45, 0.50, 0.50, 0.50, 0.45, Mood::Bright, true, true},
        {"Kalimba Dreams", Genre::AfroHouse, 6, MinorPentatonic, 8, 120, 0.45, 0.50, 0.25, 0.40, 0.55, 0.50, 0.50, 0.35, Mood::Bright, false, true},
        {"Nile Echoes", Genre::AfroHouse, 9, Minor, 16, 124, 0.55, 0.40, 0.20, 0.45, 0.50, 0.45, 0.45, 0.50, Mood::Neutral, true, true},
        {"Click and Cut", Genre::Minimal, 2, Minor, 8, 126, 0.60, 0.20, 0.05, 0.20, 0.30, 0.30, 0.40, 0.15, Mood::Neutral, false, true},
        {"Micro Groove", Genre::Minimal, 9, Phrygian, 8, 128, 0.55, 0.30, 0.10, 0.20, 0.35, 0.40, 0.45, 0.20, Mood::Neutral, false, true},
        {"Tech Minimal Loop", Genre::Minimal, 0, Minor, 16, 125, 0.50, 0.25, 0.05, 0.25, 0.30, 0.35, 0.40, 0.30, Mood::Dark, true, true},
        {"Euphoria", Genre::Trance, 4, HarmonicMinor, 32, 140, 0.65, 0.30, 0.00, 0.60, 0.50, 0.20, 0.15, 0.75, Mood::Bright, true, true},
        {"Neon Skyline", Genre::Trance, 1, Minor, 32, 138, 0.60, 0.30, 0.00, 0.55, 0.50, 0.20, 0.15, 0.70, Mood::Neutral, true, true},
        {"Psy Odyssey", Genre::Trance, 6, Phrygian, 16, 142, 0.70, 0.35, 0.00, 0.50, 0.55, 0.25, 0.20, 0.60, Mood::Dark, true, true},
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
