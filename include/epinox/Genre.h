// EPINOX MIDI - vertentes (generos). Cada vertente e um perfil que:
//  - define faixas de BPM, densidade, variacao e swing e as escalas tipicas (usado por Randomize e pelos presets);
//  - muda de fato a geracao: estilo ritmico do baixo, taxa do arpejo, densidade do lead e progressoes harmonicas.
// Os perfis sao aproximacoes estilizadas, ajustaveis aqui em um unico lugar.
#pragma once

#include <vector>

#include "epinox/Scale.h"

namespace epinox::gen {

enum class ArpDirection : int { Up = 0, Down = 1, UpDown = 2, Random = 3 };

// Offbeat: contratempos (techno/house). Rolling: semicolcheias correndo entre os bumbos.
// Syncopated: padrao euclidiano deslocado (tribal/afro). Sparse: metade dos contratempos (deep).
enum class BassStyle { Offbeat, Rolling, Syncopated, Sparse };

// Offbeat: stabs nos contratempos. Stabs: padrao euclidiano sincopado. Sustained: dois acordes longos por compasso.
enum class ChordRhythm { Offbeat, Stabs, Sustained };

enum class Genre : int {
    Techno = 0, MelodicTechno, ProgressiveHouse, House, DeepHouse, Tribal, AfroHouse, Minimal, Trance, Count
};
inline constexpr int kGenreCount = static_cast<int>(Genre::Count);

struct GenreProfile {
    const char* name;
    int bpmMin, bpmMax;
    std::vector<int> scales;  // ScaleId tipicos (todos embutidos)
    double densityMin, densityMax;
    double variationMin, variationMax;
    double swingMin, swingMax;
    BassStyle bassStyle;
    double arpSixteenthAbove;  // arpejo em semicolcheias se density > este valor; senao colcheias
    double leadDensityScale;   // multiplica a densidade do lead
    bool leadSequenced;        // lead "sequenciado": toca todos os passos, sem pausas
    ArpDirection arpDirection;
    int arpOctaves;
    std::vector<int> progressions;  // indices das progressoes-base de Harmony.h (0..4)
    ChordRhythm chordRhythm;
    bool bassFollowsHarmony;  // baixo/sub tocam a fundamental do acorde de cada compasso (senao ficam na tonica)
};

inline const GenreProfile& genreProfile(Genre g) {
    using namespace theory::ScaleId;
    static const std::vector<GenreProfile> table = {
        {"Techno", 128, 140, {Minor, Phrygian, Dorian, HarmonicMinor}, 0.45, 0.75, 0.20, 0.50, 0.00, 0.15,
         BassStyle::Offbeat, 0.66, 0.9, true, ArpDirection::Up, 2, {0, 1, 2, 3, 4}, ChordRhythm::Offbeat, false},
        {"Melodic Techno", 122, 128, {Minor, Dorian, Phrygian, HarmonicMinor}, 0.40, 0.70, 0.25, 0.50, 0.00, 0.10,
         BassStyle::Offbeat, 0.66, 1.1, false, ArpDirection::UpDown, 2, {0, 1, 2, 4}, ChordRhythm::Stabs, true},
        {"Progressive House", 122, 128, {Minor, Dorian, Mixolydian, Major}, 0.35, 0.60, 0.30, 0.55, 0.00, 0.10,
         BassStyle::Offbeat, 0.70, 1.0, false, ArpDirection::Up, 2, {0, 1, 3, 4}, ChordRhythm::Sustained, true},
        {"House", 120, 126, {Minor, Dorian, Mixolydian, Major}, 0.40, 0.65, 0.20, 0.40, 0.10, 0.35,
         BassStyle::Offbeat, 0.80, 0.9, false, ArpDirection::Up, 1, {1, 2, 3}, ChordRhythm::Offbeat, true},
        {"Deep House", 118, 124, {Dorian, Minor, MelodicMinor, Mixolydian}, 0.25, 0.50, 0.20, 0.40, 0.15, 0.40,
         BassStyle::Sparse, 0.85, 0.7, false, ArpDirection::Up, 1, {1, 2, 3}, ChordRhythm::Stabs, true},
        {"Tribal", 124, 132, {Phrygian, Minor, Dorian, MinorPentatonic}, 0.45, 0.75, 0.25, 0.50, 0.05, 0.25,
         BassStyle::Syncopated, 0.55, 1.0, false, ArpDirection::Random, 2, {0, 3, 4}, ChordRhythm::Stabs, false},
        {"Afro House", 120, 126, {MinorPentatonic, Dorian, Minor, Pentatonic}, 0.40, 0.65, 0.30, 0.55, 0.10, 0.30,
         BassStyle::Syncopated, 0.60, 0.9, false, ArpDirection::Up, 2, {1, 2, 3}, ChordRhythm::Stabs, true},
        {"Minimal", 124, 130, {Minor, Phrygian}, 0.50, 0.80, 0.15, 0.40, 0.00, 0.20,
         BassStyle::Rolling, 0.70, 0.6, true, ArpDirection::Up, 1, {0, 3}, ChordRhythm::Offbeat, false},
        {"Trance", 136, 142, {Minor, HarmonicMinor, Phrygian}, 0.50, 0.80, 0.20, 0.40, 0.00, 0.05,
         BassStyle::Rolling, 0.50, 1.2, true, ArpDirection::UpDown, 2, {0, 1, 4}, ChordRhythm::Sustained, true},
    };
    const int i = static_cast<int>(g);
    return table.at(static_cast<std::size_t>(i >= 0 && i < kGenreCount ? i : 0));
}

}  // namespace epinox::gen
