// EPINOX MIDI - monta a composicao a partir dos geradores, todos lendo a mesma progressao.
// Canais MIDI: Bass = 1, Sub Bass = 2, Lead = 3, Arp = 4 (numeracao de 1 a 16).
#pragma once

#include "epinox/Arp.h"
#include "epinox/Generators.h"
#include "epinox/Harmony.h"
#include "epinox/Lead.h"
#include "epinox/Midi.h"

namespace epinox::gen {

inline midi::Composition generateComposition(const GenParams& p, double bpm, bool withLead = true,
                                             bool withArp = true) {
    midi::Composition c;
    c.bpm = bpm;
    c.beatsPerBar = p.beatsPerBar;
    auto bass = generateBass(p);
    auto sub = generateSubBass(p, bass);
    c.tracks.push_back(std::move(bass));
    c.tracks.push_back(std::move(sub));
    const auto prog = harmony::progression(p);
    if (withLead) c.tracks.push_back(generateLead(p, prog));
    if (withArp) c.tracks.push_back(generateArp(p, prog));
    return c;
}

}  // namespace epinox::gen
