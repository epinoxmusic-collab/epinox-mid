// EPINOX MIDI - monta a composicao a partir dos geradores, todos lendo a mesma progressao.
// Canais MIDI: Bass = 1, Sub Bass = 2, Lead = 3, Arp = 4, Chords = 5, Pads = 6 (numeracao de 1 a 16).
#pragma once

#include "epinox/Arp.h"
#include "epinox/Arrangement.h"
#include "epinox/Chords.h"
#include "epinox/Drums.h"
#include "epinox/Generators.h"
#include "epinox/Evolution.h"
#include "epinox/Harmony.h"
#include "epinox/Humanize.h"
#include "epinox/Lead.h"
#include "epinox/Midi.h"

namespace epinox::gen {

inline midi::Composition generateComposition(const GenParams& params, double bpm, bool withLead = true,
                                             bool withArp = true, bool withChords = true, bool withPads = true,
                                             bool withBass = true, bool withSub = true, bool withDrums = false) {
    const GenParams p = effectiveParams(params);  // Mood e Complexity
    midi::Composition c;
    c.bpm = bpm;
    c.beatsPerBar = p.beatsPerBar;
    const auto prog = harmony::progression(p);
    auto bass = generateBass(p, prog);
    auto sub = generateSubBass(p, bass, prog);
    if (withBass) c.tracks.push_back(std::move(bass));
    if (withSub) c.tracks.push_back(std::move(sub));
    if (withLead) c.tracks.push_back(generateLead(p, prog));
    if (withArp) c.tracks.push_back(generateArp(p, prog));
    if (withChords) c.tracks.push_back(generateChords(p, prog));
    if (withPads) c.tracks.push_back(generatePads(p, prog));
    if (withDrums) c.tracks.push_back(generateDrums(p));
    if (p.arrange) applyArrangement(c, makeArrangement(p.bars));
    applyEvolution(c, p.evolve, p.seed);
    applyGroove(c, p.groove);
    applyHumanize(c, p.humanize, p.seed);
    return c;
}

}  // namespace epinox::gen
