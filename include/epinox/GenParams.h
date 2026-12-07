// EPINOX MIDI - parametros compartilhados por todos os geradores.
#pragma once

#include <algorithm>
#include <cstdint>
#include <stdexcept>

#include "epinox/Genre.h"
#include "epinox/Scale.h"

namespace epinox::gen {

// Clima da faixa: Dark deixa os acordes mais ricos/tensos, Bright mais simples. Neutral nao altera nada.
enum class Mood : int { Dark = 0, Neutral = 1, Bright = 2 };

struct GenParams {
    Genre genre = Genre::Techno;  // define estilo do baixo, taxa do arpejo, densidade do lead e progressoes
    theory::Scale scale{0, theory::ScaleId::Minor};
    int bars = 4;               // 1..64
    int beatsPerBar = 4;        // 1..16
    double density = 0.5;       // 0..1  quantidade de notas
    double variation = 0.3;     // 0..1  quanto o padrao muda entre compassos / sai da tonica
    double swing = 0.0;         // 0..1
    double tension = 0.4;       // 0..1  riqueza dos acordes (7as, 9as); cresce ao longo da frase e resolve no inicio dela
    Mood mood = Mood::Neutral;  // clima: ajusta a tensao dos acordes (e a escolha de escala no Randomize)
    double complexity = 0.5;    // 0..1  0.5 = neutro; acima/abaixo aumenta/reduz variacao e tensao
    double evolve = 0.0;        // 0..1  Pattern Evolution: dinamica crescente por frase e viradas de oitava (so velocity/oitava)
    bool lockHarmony = false;   // Smart Variation: a progressao usa harmonySeed em vez de seed (mesmos acordes, outros padroes)
    std::uint64_t harmonySeed = 1;
    double groove = 0.0;        // 0..1  acentos na grade e atraso das semicolcheias fracas (so velocity/microtiming)
    double humanize = 0.0;      // 0..1  variacao de timing e velocity (so velocity/microtiming)
    double breath = 0.0;        // 0..1  chance de pausas ("respiros") no Lead e no Arp; 0 = nenhuma pausa
    bool bassFollowsHarmony = false;  // baixo e sub acompanham a fundamental do acorde (falso = so a tonica)
    bool arrange = false;       // arranjo por secoes (Intro, Build, Drop...): pistas entram e saem por secao
    bool leadSequenced = true;  // lead sequenciado: toca todos os passos da grade, sem pausas
    int octave = 2;             // oitava da tonica do baixo (C4 = 60)
    int leadOctave = 4;         // oitava da tonica do lead
    int arpOctave = 4;          // oitava da tonica do arpejo
    int arpOctaves = 2;         // extensao do arpejo em oitavas (1..3)
    ArpDirection arpDirection = ArpDirection::Up;
    std::uint64_t seed = 1;

    void validate() const {
        if (bars < 1 || bars > 64) throw std::invalid_argument("bars fora de 1..64");
        if (beatsPerBar < 1 || beatsPerBar > 16) throw std::invalid_argument("beatsPerBar fora de 1..16");
        if (octave < 0 || octave > 6) throw std::invalid_argument("octave fora de 0..6");
        if (leadOctave < 1 || leadOctave > 6) throw std::invalid_argument("leadOctave fora de 1..6");
        if (arpOctave < 1 || arpOctave > 6) throw std::invalid_argument("arpOctave fora de 1..6");
        if (tension < 0.0 || tension > 1.0) throw std::invalid_argument("tension fora de 0..1");
        if (complexity < 0.0 || complexity > 1.0) throw std::invalid_argument("complexity fora de 0..1");
        if (evolve < 0.0 || evolve > 1.0) throw std::invalid_argument("evolve fora de 0..1");
        if (groove < 0.0 || groove > 1.0) throw std::invalid_argument("groove fora de 0..1");
        if (humanize < 0.0 || humanize > 1.0) throw std::invalid_argument("humanize fora de 0..1");
        if (breath < 0.0 || breath > 1.0) throw std::invalid_argument("breath fora de 0..1");
        if (arpOctaves < 1 || arpOctaves > 3) throw std::invalid_argument("arpOctaves fora de 1..3");
    }
};

// Parametros efetivos depois de Mood e Complexity. Com Mood::Neutral e complexity 0.5 devolve p sem mudar nada.
inline GenParams effectiveParams(GenParams p) {
    const double delta = p.complexity - 0.5;
    const double moodTension = p.mood == Mood::Dark ? 0.25 : (p.mood == Mood::Bright ? -0.15 : 0.0);
    p.variation = std::clamp(p.variation + 0.5 * delta, 0.0, 1.0);
    p.tension = std::clamp(p.tension + 0.5 * delta + moodTension, 0.0, 1.0);
    return p;
}

inline constexpr double kStepBeats = 0.25;  // grade de semicolcheias

}  // namespace epinox::gen
