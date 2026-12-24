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
        // ---- lote 3 (v0.14.0): +30 presets
        {"Concrete Jungle", Genre::Techno, 10, Minor, 8, 130, 0.62, 0.28, 0.00, 0.28, 0.38, 0.22, 0.18, 0.28, Mood::Dark, false, true},
        {"Strobe Tunnel", Genre::Techno, 3, Phrygian, 16, 137, 0.78, 0.32, 0.00, 0.42, 0.45, 0.28, 0.22, 0.50, Mood::Dark, true, true},
        {"Hard Groove", Genre::Techno, 7, Dorian, 8, 139, 0.70, 0.40, 0.08, 0.38, 0.50, 0.45, 0.30, 0.35, Mood::Neutral, false, true},
        {"Dystopia", Genre::Techno, 1, HarmonicMinor, 16, 134, 0.66, 0.30, 0.00, 0.50, 0.55, 0.20, 0.25, 0.55, Mood::Dark, true, true},
        {"Aurora Veil", Genre::MelodicTechno, 5, Dorian, 16, 122, 0.42, 0.45, 0.05, 0.68, 0.62, 0.18, 0.35, 0.68, Mood::Bright, true, true},
        {"Silent Cathedral", Genre::MelodicTechno, 10, Minor, 32, 123, 0.48, 0.42, 0.00, 0.65, 0.58, 0.22, 0.30, 0.75, Mood::Dark, true, true},
        {"Moonlit Run", Genre::MelodicTechno, 7, Phrygian, 8, 125, 0.52, 0.38, 0.05, 0.58, 0.52, 0.30, 0.28, 0.45, Mood::Dark, false, true},
        {"Stardust", Genre::MelodicTechno, 11, HarmonicMinor, 16, 127, 0.56, 0.36, 0.05, 0.55, 0.50, 0.28, 0.25, 0.55, Mood::Neutral, true, true},
        {"Golden Hour", Genre::ProgressiveHouse, 0, Lydian, 16, 123, 0.38, 0.48, 0.08, 0.52, 0.52, 0.18, 0.38, 0.62, Mood::Bright, true, true},
        {"Night Bus", Genre::ProgressiveHouse, 2, Minor, 16, 125, 0.42, 0.42, 0.05, 0.50, 0.50, 0.24, 0.32, 0.58, Mood::Neutral, true, true},
        {"Skyline Drift", Genre::ProgressiveHouse, 5, Mixolydian, 32, 127, 0.46, 0.40, 0.06, 0.48, 0.48, 0.26, 0.30, 0.68, Mood::Bright, true, true},
        {"Garage Heat", Genre::House, 2, Minor, 8, 123, 0.52, 0.28, 0.32, 0.42, 0.42, 0.55, 0.42, 0.28, Mood::Neutral, false, true},
        {"Sunday Brunch", Genre::House, 7, Major, 8, 121, 0.42, 0.32, 0.28, 0.48, 0.44, 0.42, 0.42, 0.25, Mood::Bright, false, true},
        {"Warehouse Soul", Genre::House, 9, Mixolydian, 16, 125, 0.50, 0.30, 0.30, 0.46, 0.46, 0.50, 0.40, 0.35, Mood::Neutral, true, true},
        {"Jackin Groove", Genre::House, 4, Dorian, 8, 126, 0.58, 0.34, 0.35, 0.40, 0.48, 0.62, 0.45, 0.30, Mood::Neutral, false, true},
        {"Blue Hour", Genre::DeepHouse, 5, MelodicMinor, 8, 119, 0.28, 0.32, 0.32, 0.58, 0.52, 0.46, 0.48, 0.32, Mood::Dark, false, true},
        {"Rooftop Lounge", Genre::DeepHouse, 9, Mixolydian, 16, 123, 0.30, 0.30, 0.28, 0.48, 0.44, 0.38, 0.44, 0.45, Mood::Bright, true, true},
        {"Smoky Basement", Genre::DeepHouse, 0, Minor, 8, 118, 0.26, 0.34, 0.36, 0.56, 0.50, 0.52, 0.52, 0.28, Mood::Dark, false, true},
        {"Ancestral Fire", Genre::Tribal, 7, Phrygian, 8, 127, 0.66, 0.42, 0.14, 0.28, 0.52, 0.42, 0.42, 0.32, Mood::Dark, false, true},
        {"Dust Storm", Genre::Tribal, 11, MinorPentatonic, 16, 129, 0.60, 0.44, 0.12, 0.30, 0.50, 0.38, 0.38, 0.48, Mood::Neutral, true, true},
        {"Temple Run", Genre::Tribal, 5, HarmonicMinor, 8, 131, 0.64, 0.38, 0.15, 0.32, 0.48, 0.44, 0.40, 0.30, Mood::Dark, false, true},
        {"Baobab Groove", Genre::AfroHouse, 2, MinorPentatonic, 16, 121, 0.48, 0.46, 0.22, 0.42, 0.52, 0.48, 0.48, 0.42, Mood::Neutral, true, true},
        {"Lagos Nights", Genre::AfroHouse, 7, Dorian, 8, 123, 0.52, 0.42, 0.24, 0.44, 0.50, 0.52, 0.50, 0.34, Mood::Bright, false, true},
        {"Marimba Sun", Genre::AfroHouse, 0, Pentatonic, 16, 125, 0.46, 0.48, 0.20, 0.40, 0.54, 0.46, 0.46, 0.46, Mood::Bright, true, true},
        {"Glitch Garden", Genre::Minimal, 7, Phrygian, 8, 127, 0.58, 0.26, 0.08, 0.22, 0.34, 0.36, 0.42, 0.18, Mood::Neutral, false, true},
        {"Pinstripe", Genre::Minimal, 4, Minor, 16, 126, 0.52, 0.22, 0.04, 0.24, 0.28, 0.32, 0.38, 0.28, Mood::Dark, true, true},
        {"Tiny Machines", Genre::Minimal, 11, Minor, 8, 129, 0.62, 0.28, 0.10, 0.18, 0.32, 0.38, 0.44, 0.16, Mood::Neutral, false, true},
        {"Sunrise Gate", Genre::Trance, 9, Minor, 32, 139, 0.62, 0.28, 0.00, 0.58, 0.48, 0.18, 0.14, 0.72, Mood::Bright, true, true},
        {"Acid Dreams", Genre::Trance, 7, Phrygian, 16, 141, 0.72, 0.34, 0.00, 0.48, 0.55, 0.24, 0.18, 0.58, Mood::Dark, true, true},
        {"Stellar Rush", Genre::Trance, 11, HarmonicMinor, 32, 137, 0.66, 0.30, 0.00, 0.56, 0.52, 0.20, 0.15, 0.74, Mood::Neutral, true, true},
        // ---- lote 4 (v0.15.0): +30 presets
        {"Iron Cathedral", Genre::Techno, 8, Phrygian, 8, 131, 0.68, 0.26, 0.00, 0.32, 0.36, 0.18, 0.16, 0.26, Mood::Dark, false, true},
        {"Pressure Drop", Genre::Techno, 0, Minor, 16, 136, 0.74, 0.34, 0.00, 0.44, 0.48, 0.30, 0.22, 0.52, Mood::Dark, true, true},
        {"Warehouse 303", Genre::Techno, 4, Dorian, 8, 133, 0.64, 0.46, 0.06, 0.36, 0.62, 0.42, 0.28, 0.32, Mood::Neutral, false, true},
        {"Black Lotus", Genre::Techno, 11, HarmonicMinor, 16, 135, 0.62, 0.28, 0.00, 0.52, 0.52, 0.22, 0.30, 0.54, Mood::Dark, true, true},
        {"Glass Horizon", Genre::MelodicTechno, 0, Dorian, 16, 124, 0.46, 0.44, 0.04, 0.66, 0.60, 0.20, 0.34, 0.66, Mood::Bright, true, true},
        {"Ghost Signal", Genre::MelodicTechno, 2, Phrygian, 8, 126, 0.50, 0.40, 0.05, 0.60, 0.54, 0.28, 0.26, 0.42, Mood::Dark, false, true},
        {"Velvet Dawn", Genre::MelodicTechno, 9, Minor, 32, 123, 0.44, 0.42, 0.00, 0.62, 0.56, 0.24, 0.32, 0.72, Mood::Neutral, true, true},
        {"Echo Chamber", Genre::MelodicTechno, 4, HarmonicMinor, 16, 128, 0.54, 0.38, 0.06, 0.58, 0.52, 0.26, 0.24, 0.52, Mood::Dark, true, true},
        {"Coastal Drive", Genre::ProgressiveHouse, 9, Dorian, 16, 124, 0.40, 0.46, 0.06, 0.50, 0.50, 0.20, 0.36, 0.60, Mood::Bright, true, true},
        {"Amber Sky", Genre::ProgressiveHouse, 7, Lydian, 32, 126, 0.36, 0.50, 0.08, 0.54, 0.54, 0.18, 0.40, 0.66, Mood::Bright, true, true},
        {"Twilight Express", Genre::ProgressiveHouse, 11, Minor, 16, 127, 0.44, 0.40, 0.04, 0.52, 0.48, 0.26, 0.30, 0.56, Mood::Neutral, true, true},
        {"Disco Elevator", Genre::House, 5, Dorian, 8, 124, 0.56, 0.34, 0.38, 0.42, 0.52, 0.58, 0.46, 0.28, Mood::Bright, false, true},
        {"Basement Soul", Genre::House, 2, Mixolydian, 16, 122, 0.48, 0.28, 0.28, 0.46, 0.42, 0.46, 0.40, 0.32, Mood::Neutral, true, true},
        {"Piano Fever", Genre::House, 0, Major, 8, 125, 0.50, 0.30, 0.26, 0.52, 0.46, 0.40, 0.42, 0.30, Mood::Bright, false, true},
        {"Midnight Velvet", Genre::DeepHouse, 11, Dorian, 8, 120, 0.27, 0.32, 0.34, 0.57, 0.50, 0.48, 0.50, 0.30, Mood::Dark, false, true},
        {"Harbor Lights", Genre::DeepHouse, 2, MelodicMinor, 16, 122, 0.31, 0.30, 0.30, 0.50, 0.46, 0.42, 0.46, 0.44, Mood::Neutral, true, true},
        {"Slow Burn", Genre::DeepHouse, 7, Minor, 8, 118, 0.25, 0.36, 0.38, 0.54, 0.52, 0.50, 0.54, 0.26, Mood::Dark, false, true},
        {"Obsidian Ritual", Genre::Tribal, 0, Phrygian, 8, 126, 0.68, 0.40, 0.13, 0.26, 0.50, 0.42, 0.40, 0.30, Mood::Dark, false, true},
        {"Sahara Pulse", Genre::Tribal, 9, HarmonicMinor, 16, 128, 0.62, 0.42, 0.12, 0.34, 0.52, 0.36, 0.36, 0.46, Mood::Neutral, true, true},
        {"War Dance", Genre::Tribal, 4, MinorPentatonic, 8, 130, 0.66, 0.46, 0.16, 0.28, 0.54, 0.46, 0.42, 0.34, Mood::Dark, false, true},
        {"Accra Nights", Genre::AfroHouse, 9, MinorPentatonic, 8, 122, 0.50, 0.44, 0.22, 0.42, 0.52, 0.50, 0.48, 0.36, Mood::Neutral, false, true},
        {"Zulu Sunrise", Genre::AfroHouse, 4, Dorian, 16, 124, 0.48, 0.46, 0.20, 0.44, 0.50, 0.46, 0.46, 0.46, Mood::Bright, true, true},
        {"Kora Dreams", Genre::AfroHouse, 2, Pentatonic, 16, 126, 0.44, 0.50, 0.24, 0.38, 0.56, 0.48, 0.50, 0.44, Mood::Bright, true, true},
        {"Clockwork", Genre::Minimal, 2, Phrygian, 8, 128, 0.60, 0.24, 0.06, 0.20, 0.32, 0.34, 0.42, 0.16, Mood::Neutral, false, true},
        {"Static Bloom", Genre::Minimal, 9, Minor, 16, 125, 0.54, 0.26, 0.04, 0.26, 0.30, 0.30, 0.38, 0.26, Mood::Dark, true, true},
        {"Cold Circuit", Genre::Minimal, 6, Minor, 8, 130, 0.64, 0.30, 0.08, 0.18, 0.34, 0.40, 0.44, 0.14, Mood::Dark, false, true},
        {"Aurora Gate", Genre::Trance, 2, Minor, 32, 140, 0.64, 0.30, 0.00, 0.56, 0.50, 0.18, 0.14, 0.74, Mood::Bright, true, true},
        {"Crystal Pulse", Genre::Trance, 11, HarmonicMinor, 16, 138, 0.68, 0.32, 0.00, 0.52, 0.52, 0.22, 0.16, 0.60, Mood::Neutral, true, true},
        {"Hyperdrive", Genre::Trance, 4, Phrygian, 32, 142, 0.74, 0.36, 0.00, 0.46, 0.56, 0.26, 0.20, 0.62, Mood::Dark, true, true},
        {"Silver Rain", Genre::Trance, 7, Minor, 16, 136, 0.58, 0.28, 0.00, 0.60, 0.48, 0.16, 0.12, 0.66, Mood::Bright, true, true},
        // ---- lote techno (v1.1.0): +30 presets de techno (peak time, hard, acid, industrial, dub, hypnotic, melodic, minimal, progressive)
        {"Peak Time Furnace", Genre::Techno, 9, Minor, 16, 138, 0.78, 0.32, 0.00, 0.42, 0.50, 0.30, 0.18, 0.55, Mood::Dark, true, true},
        {"Main Room Hammer", Genre::Techno, 2, Phrygian, 8, 140, 0.80, 0.28, 0.00, 0.36, 0.42, 0.24, 0.14, 0.38, Mood::Dark, false, true},
        {"Strobe Cathedral", Genre::Techno, 5, HarmonicMinor, 16, 137, 0.72, 0.34, 0.00, 0.50, 0.52, 0.26, 0.20, 0.58, Mood::Dark, true, true},
        {"Rave Siren Lines", Genre::Techno, 7, Minor, 8, 139, 0.74, 0.38, 0.00, 0.44, 0.56, 0.32, 0.20, 0.40, Mood::Neutral, false, true},
        {"Hard Steel Pulse", Genre::Techno, 1, Phrygian, 8, 144, 0.82, 0.26, 0.00, 0.30, 0.38, 0.20, 0.12, 0.30, Mood::Dark, false, true},
        {"Schranz Engine", Genre::Techno, 11, Minor, 16, 144, 0.84, 0.30, 0.00, 0.34, 0.44, 0.22, 0.12, 0.46, Mood::Dark, true, true},
        {"Hardgroove Rumble", Genre::Techno, 3, Dorian, 8, 142, 0.76, 0.36, 0.08, 0.32, 0.48, 0.46, 0.30, 0.32, Mood::Neutral, false, true},
        {"Acid Line 303", Genre::Techno, 9, Dorian, 8, 134, 0.68, 0.52, 0.08, 0.38, 0.66, 0.42, 0.30, 0.34, Mood::Neutral, false, true},
        {"Acid Squelch Factory", Genre::Techno, 4, Phrygian, 16, 136, 0.70, 0.48, 0.06, 0.42, 0.64, 0.38, 0.26, 0.50, Mood::Dark, true, true},
        {"Industrial Smog", Genre::Techno, 6, Locrian, 8, 132, 0.66, 0.24, 0.00, 0.30, 0.34, 0.18, 0.16, 0.26, Mood::Dark, false, true},
        {"Factory Floor", Genre::Techno, 8, Minor, 16, 133, 0.70, 0.30, 0.00, 0.34, 0.40, 0.24, 0.18, 0.48, Mood::Dark, true, true},
        {"Dub Chord Fog", Genre::Techno, 0, Dorian, 16, 128, 0.48, 0.30, 0.10, 0.58, 0.46, 0.30, 0.42, 0.52, Mood::Neutral, true, true},
        {"Dub Echo Chamber", Genre::Techno, 5, Minor, 8, 127, 0.44, 0.28, 0.12, 0.56, 0.42, 0.34, 0.46, 0.30, Mood::Dark, false, true},
        {"Hypnotic Loop Seven", Genre::Techno, 2, Minor, 8, 131, 0.64, 0.18, 0.04, 0.26, 0.36, 0.28, 0.34, 0.18, Mood::Neutral, false, true},
        {"Endless Spiral", Genre::Techno, 10, Phrygian, 32, 130, 0.62, 0.22, 0.02, 0.30, 0.40, 0.26, 0.30, 0.62, Mood::Dark, true, true},
        {"Trance State Techno", Genre::Techno, 7, HarmonicMinor, 16, 132, 0.66, 0.26, 0.00, 0.48, 0.46, 0.24, 0.26, 0.56, Mood::Neutral, true, true},
        {"Afterglow Rise", Genre::MelodicTechno, 9, Minor, 16, 124, 0.52, 0.42, 0.04, 0.62, 0.62, 0.28, 0.32, 0.66, Mood::Neutral, true, true},
        {"Neon Horizon", Genre::MelodicTechno, 4, Dorian, 32, 125, 0.48, 0.44, 0.04, 0.64, 0.62, 0.22, 0.34, 0.74, Mood::Bright, true, true},
        {"Starfall Breakdown", Genre::MelodicTechno, 1, HarmonicMinor, 8, 123, 0.36, 0.48, 0.00, 0.70, 0.66, 0.16, 0.42, 0.46, Mood::Dark, false, false},
        {"Emotional Arp Run", Genre::MelodicTechno, 6, Minor, 16, 126, 0.56, 0.40, 0.04, 0.58, 0.58, 0.30, 0.28, 0.58, Mood::Neutral, true, true},
        {"Dark Melodic Tunnel", Genre::MelodicTechno, 11, Phrygian, 16, 127, 0.58, 0.36, 0.04, 0.56, 0.54, 0.32, 0.26, 0.52, Mood::Dark, true, true},
        {"Silver Anthem", Genre::MelodicTechno, 2, Minor, 32, 124, 0.50, 0.38, 0.00, 0.66, 0.60, 0.24, 0.30, 0.76, Mood::Bright, true, true},
        {"Deep Space Melodic", Genre::MelodicTechno, 8, Dorian, 8, 122, 0.42, 0.46, 0.06, 0.62, 0.64, 0.20, 0.40, 0.40, Mood::Neutral, false, true},
        {"Micro Click House", Genre::Minimal, 4, Minor, 8, 126, 0.58, 0.22, 0.10, 0.22, 0.30, 0.38, 0.46, 0.18, Mood::Neutral, false, true},
        {"Skippy Groove", Genre::Minimal, 0, Phrygian, 8, 128, 0.62, 0.30, 0.12, 0.20, 0.34, 0.44, 0.48, 0.20, Mood::Dark, false, true},
        {"Dry Minimal Box", Genre::Minimal, 7, Minor, 16, 125, 0.52, 0.20, 0.06, 0.24, 0.28, 0.32, 0.40, 0.30, Mood::Neutral, true, true},
        {"Hypno Minimal Thread", Genre::Minimal, 11, Phrygian, 16, 129, 0.60, 0.18, 0.04, 0.18, 0.30, 0.30, 0.36, 0.34, Mood::Dark, true, true},
        {"Progressive Night Run", Genre::ProgressiveHouse, 5, Minor, 16, 125, 0.46, 0.42, 0.04, 0.54, 0.52, 0.24, 0.32, 0.62, Mood::Neutral, true, true},
        {"Rolling Prog Techno", Genre::ProgressiveHouse, 10, Dorian, 32, 127, 0.50, 0.40, 0.04, 0.52, 0.50, 0.28, 0.30, 0.70, Mood::Dark, true, true},
        {"Prog Dawn Patrol", Genre::ProgressiveHouse, 3, Minor, 16, 124, 0.42, 0.46, 0.06, 0.56, 0.54, 0.22, 0.36, 0.64, Mood::Bright, true, true},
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
