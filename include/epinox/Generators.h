// EPINOX MIDI - Instrument Generators (Fase 2): BASS e SUB BASS.
// Deterministicos: mesmos parametros + mesma seed => mesma saida.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>

#include "epinox/GenParams.h"
#include "epinox/Midi.h"
#include "epinox/Rhythm.h"
#include "epinox/Rng.h"
#include "epinox/Scale.h"

namespace epinox::gen {

namespace detail {
struct Hit { double start; int degree; int velocity; };
}

// `prog` = grau da fundamental do acorde por compasso (Harmony.h). So e usado se p.bassFollowsHarmony.
inline midi::Track generateBass(const GenParams& p, const std::vector<int>& prog) {
    p.validate();
    const double density = std::clamp(p.density, 0.0, 1.0);
    const double variation = std::clamp(p.variation, 0.0, 1.0);
    Rng rng(p.seed);

    const int spb = p.beatsPerBar * 4;  // passos por compasso
    std::vector<bool> pat(static_cast<std::size_t>(spb), false);

    switch (genreProfile(p.genre).bassStyle) {
        case BassStyle::Offbeat: {
            // Nucleo: contratempos (o "e" de cada tempo). Em densidade baixa, parte deles cai.
            for (int s = 0; s < spb; ++s)
                if (s % 4 == 2 && (density >= 0.35 || rng.chance(0.5 + density))) pat[static_cast<std::size_t>(s)] = true;
            // Notas extras distribuidas euclidianamente.
            const int extras = static_cast<int>(std::lround(density * (spb / 2.0)));
            const auto eu = rhythm::euclidean(std::min(extras, spb), spb, rng.range(0, spb - 1));
            for (int s = 0; s < spb; ++s)
                if (eu[static_cast<std::size_t>(s)]) pat[static_cast<std::size_t>(s)] = true;
            break;
        }
        case BassStyle::Rolling: {
            // Semicolcheias correndo entre os bumbos: nunca no tempo, sempre no contratempo.
            for (int s = 0; s < spb; ++s) {
                if (s % 4 == 2) pat[static_cast<std::size_t>(s)] = true;
                else if (s % 4 != 0 && rng.chance(0.35 + 0.65 * density)) pat[static_cast<std::size_t>(s)] = true;
            }
            break;
        }
        case BassStyle::Syncopated: {
            // Padrao euclidiano deslocado, sem nucleo nos contratempos (swing tribal/afro).
            const int pulses = std::clamp(static_cast<int>(std::lround(3 + density * (spb / 2.0 - 2))), 3, spb);
            const auto eu = rhythm::euclidean(pulses, spb, rng.range(0, 3));
            for (int s = 0; s < spb; ++s)
                if (eu[static_cast<std::size_t>(s)]) pat[static_cast<std::size_t>(s)] = true;
            break;
        }
        case BassStyle::Sparse: {
            // Metade dos contratempos (a cada 2 tempos) + poucas notas extras.
            for (int s = 0; s < spb; ++s)
                if (s % 8 == 2) pat[static_cast<std::size_t>(s)] = true;
            const int extras = static_cast<int>(std::lround(density * spb / 4.0));
            const auto eu = rhythm::euclidean(std::min(extras, spb), spb, rng.range(0, spb - 1));
            for (int s = 0; s < spb; ++s)
                if (eu[static_cast<std::size_t>(s)]) pat[static_cast<std::size_t>(s)] = true;
            break;
        }
    }
    if (std::none_of(pat.begin(), pat.end(), [](bool b) { return b; })) pat[0] = true;

    const int n = p.scale.size();
    const std::vector<int> pool{1, 2, 4, -1, n};  // graus alternativos a tonica
    const double leaveRoot = std::clamp(variation * 0.8, 0.0, 0.8);

    const double barBeats = p.beatsPerBar;
    const double total = barBeats * p.bars;
    std::vector<detail::Hit> hits;

    const bool followHarmony = p.bassFollowsHarmony && !prog.empty();
    for (int bar = 0; bar < p.bars; ++bar) {
        const int chordRoot = followHarmony ? prog[static_cast<std::size_t>(bar) % prog.size()] : 0;
        if (bar > 0) {  // evolui o padrao do compasso anterior, movendo golpes (preserva a densidade)
            const bool fillBar = (bar % 4 == 3);
            const int moves = static_cast<int>(std::lround(variation * (fillBar ? 0.5 : 0.2) * spb));
            for (int m = 0; m < moves; ++m) {
                std::vector<int> on, off;
                for (int s = 0; s < spb; ++s) (pat[static_cast<std::size_t>(s)] ? on : off).push_back(s);
                if (on.empty() || off.empty()) break;
                const int from = on[static_cast<std::size_t>(rng.range(0, static_cast<int>(on.size()) - 1))];
                const int to = off[static_cast<std::size_t>(rng.range(0, static_cast<int>(off.size()) - 1))];
                pat[static_cast<std::size_t>(from)] = false;
                pat[static_cast<std::size_t>(to)] = true;
            }
        }
        for (int s = 0; s < spb; ++s) {
            if (!pat[static_cast<std::size_t>(s)]) continue;
            int degree = chordRoot;
            if (!hits.empty() && rng.chance(leaveRoot))  // a primeira nota e sempre a fundamental
                degree = chordRoot + pool[static_cast<std::size_t>(rng.range(0, static_cast<int>(pool.size()) - 1))];
            int vel = (s % 4 == 2) ? 105 : (s % 4 == 0 ? 95 : 75);
            vel = std::clamp(vel + rng.range(-5, 5), 1, 127);
            const double start = bar * barBeats + s * kStepBeats + rhythm::swingOffsetBeats(s, kStepBeats, p.swing);
            hits.push_back({start, degree, vel});
        }
    }

    midi::Track t;
    t.name = "Bass";
    const int rootMidi = p.scale.rootMidi(p.octave);
    for (std::size_t i = 0; i < hits.size(); ++i) {
        const double nextStart = (i + 1 < hits.size()) ? hits[i + 1].start : total;
        double len = std::min((nextStart - hits[i].start) * 0.9, 1.0);
        len = std::min(len, nextStart - hits[i].start - 0.01);
        len = std::max(len, 0.05);
        int pitch = p.scale.degreeToPitch(hits[i].degree, rootMidi);
        while (pitch > 60) pitch -= 12;
        while (pitch < 24) pitch += 12;
        midi::Note note;
        note.pitch = pitch;
        note.start = hits[i].start;
        note.length = len;
        note.velocity = hits[i].velocity;
        note.channel = 0;
        t.notes.push_back(note);
    }
    return t;
}

inline midi::Track generateBass(const GenParams& p) { return generateBass(p, {}); }

// Sub segue o baixo: usa as notas em colcheias do Bass, uma oitava grave (E1..D#2), monofonico e legato.
// `variation` controla quanto o sub acompanha as notas do baixo em vez de ficar na tonica.
inline midi::Track generateSubBass(const GenParams& p, const midi::Track& bass, const std::vector<int>& prog) {
    p.validate();
    const double follow = std::clamp(p.variation, 0.0, 1.0);
    Rng rng(p.seed ^ 0x5B5B5B5B5B5B5B5BULL);
    const double barBeats = p.beatsPerBar;
    const double total = barBeats * p.bars;
    auto fold = [](int pc) { return 28 + (((pc - 28) % 12) + 12) % 12; };
    // classe de altura da fundamental do compasso (a tonica, se o baixo nao segue a harmonia)
    auto rootPc = [&](int bar) {
        if (!(p.bassFollowsHarmony && !prog.empty())) return p.scale.root();
        const int deg = prog[static_cast<std::size_t>(bar) % prog.size()];
        return ((p.scale.degreeToPitch(deg, p.scale.rootMidi(4)) % 12) + 12) % 12;
    };

    struct Pending { double start; int pitch; int vel; };
    std::vector<Pending> pend;
    for (int bar = 0; bar < p.bars; ++bar) {
        const double lo = bar * barBeats, hi = lo + barBeats;
        bool any = false;
        for (const auto& n : bass.notes) {
            if (n.start < lo - 1e-9 || n.start >= hi - 1e-9) continue;
            const double eighths = n.start * 2.0;
            if (std::abs(eighths - std::round(eighths)) > 1e-6) continue;  // so colcheias
            const int pc = rng.chance(follow) ? (n.pitch % 12) : rootPc(bar);
            pend.push_back({n.start, fold(pc), std::max(1, std::min(127, n.velocity + 10))});
            any = true;
        }
        if (!any) pend.push_back({lo, fold(rootPc(bar)), 100});
    }

    midi::Track t;
    t.name = "Sub Bass";
    for (std::size_t i = 0; i < pend.size(); ++i) {
        const double nextStart = (i + 1 < pend.size()) ? pend[i + 1].start : total;
        const double len = std::max(0.05, (nextStart - pend[i].start) * 0.95);
        midi::Note note;
        note.pitch = pend[i].pitch;
        note.start = pend[i].start;
        note.length = len;
        note.velocity = pend[i].vel;
        note.channel = 1;
        t.notes.push_back(note);
    }
    return t;
}

inline midi::Track generateSubBass(const GenParams& p, const midi::Track& bass) { return generateSubBass(p, bass, {}); }

inline midi::Composition generateBassAndSub(const GenParams& p, double bpm) {
    midi::Composition c;
    c.bpm = bpm;
    c.beatsPerBar = p.beatsPerBar;
    auto bass = generateBass(p);
    auto sub = generateSubBass(p, bass);
    c.tracks.push_back(std::move(bass));
    c.tracks.push_back(std::move(sub));
    return c;
}

}  // namespace epinox::gen
