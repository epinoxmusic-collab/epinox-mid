// EPINOX MIDI - CHORD GENERATOR e PAD GENERATOR (Fase 4).
// Ambos leem a mesma progressao (Harmony.h) e usam conducao de vozes: a cada compasso escolhem a inversao e a
// oitava que menos movem as notas em relacao ao acorde anterior.
// Tensao e resolucao: o inicio de cada frase de 4 compassos e consonante (triade), a tensao cresce
// (setima, nona) e e maxima no ultimo compasso, que leva ao acorde de repouso da frase seguinte.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <vector>

#include "epinox/GenParams.h"
#include "epinox/Harmony.h"
#include "epinox/Midi.h"
#include "epinox/Rhythm.h"
#include "epinox/Rng.h"
#include "epinox/Scale.h"

namespace epinox::gen {

inline constexpr int kChordLow = 48, kChordHigh = 79;  // registro dos acordes
inline constexpr int kPadLow = 43, kPadHigh = 75;      // registro base dos pads (a voz do meio sobe uma oitava)

namespace detail {

// Numero de vozes do acorde no compasso: triade, +setima, +nona conforme a tensao efetiva.
inline int chordVoices(double tension, int bar) {
    const int pos = bar % 4;
    const double eff = tension * (pos == 0 ? 0.0 : (pos == 3 ? 1.0 : 0.6));
    return 3 + (eff > 0.33 ? 1 : 0) + (eff > 0.66 ? 1 : 0);
}

// Escolhe inversao + oitava (dentro de [lo, hi]) que minimiza o movimento em relacao a `prev`.
inline std::vector<int> voiceChord(const GenParams& p, int chordRoot, int voices, int lo, int hi,
                                   const std::vector<int>& prev) {
    const int ref = p.scale.rootMidi(4);
    std::vector<int> base;
    for (int i = 0; i < voices; ++i) base.push_back(p.scale.degreeToPitch(chordRoot + 2 * i, ref));

    std::vector<int> best;
    double bestCost = 1e18;
    for (int inv = 0; inv < voices; ++inv) {
        std::vector<int> v = base;
        for (int j = 0; j < inv; ++j) v[static_cast<std::size_t>(j)] += 12;
        std::sort(v.begin(), v.end());
        for (int shift = -48; shift <= 48; shift += 12) {
            std::vector<int> w = v;
            for (auto& x : w) x += shift;
            if (w.front() < lo || w.back() > hi) continue;
            double cost;
            if (prev.empty()) {
                cost = inv * 100.0 + std::abs((w.front() + w.back()) / 2.0 - (lo + hi) / 2.0);
            } else {
                const std::size_t m = std::min(w.size(), prev.size());
                cost = 0.0;
                for (std::size_t i = 0; i < m; ++i)  // alinha pelo topo
                    cost += std::abs(w[w.size() - 1 - i] - prev[prev.size() - 1 - i]);
                cost += 3.0 * std::abs(static_cast<int>(w.size()) - static_cast<int>(prev.size()));
                cost += inv * 0.5;  // leve preferencia pelo estado fundamental
            }
            if (cost < bestCost) { bestCost = cost; best = w; }
        }
    }
    if (best.empty()) {  // registro estreito demais: dobra cada nota para dentro dele
        best = base;
        for (auto& x : best) {
            while (x > hi) x -= 12;
            while (x < lo) x += 12;
        }
        std::sort(best.begin(), best.end());
    }
    return best;
}

}  // namespace detail

inline midi::Track generateChords(const GenParams& p, const std::vector<int>& prog) {
    p.validate();
    if (prog.empty()) throw std::invalid_argument("progressao vazia");
    const double density = std::clamp(p.density, 0.0, 1.0);
    const double tension = std::clamp(p.tension, 0.0, 1.0);
    Rng rng(p.seed ^ 0xC40D5C40D5ULL);

    const int spb = p.beatsPerBar * 4;
    const double barBeats = p.beatsPerBar;
    const double total = barBeats * p.bars;
    const ChordRhythm style = genreProfile(p.genre).chordRhythm;

    std::vector<int> steps;  // passos com acorde em cada compasso (igual em todos, sem sorteio de pausas)
    if (style == ChordRhythm::Offbeat) {
        for (int s = 0; s < spb; ++s) if (s % 4 == 2) steps.push_back(s);
    } else if (style == ChordRhythm::Sustained) {
        for (int s = 0; s < spb; s += 8) steps.push_back(s);
    } else {
        const int pulses = std::clamp(static_cast<int>(std::lround(3 + density * 4)), 3, std::min(8, spb));
        const auto eu = rhythm::euclidean(pulses, spb, rng.range(0, 3));
        for (int s = 0; s < spb; ++s) if (eu[static_cast<std::size_t>(s)]) steps.push_back(s);
        if (steps.empty()) steps.push_back(0);
    }

    midi::Track t;
    t.name = "Chords";
    std::vector<int> prev;
    for (int bar = 0; bar < p.bars; ++bar) {
        const int chordRoot = prog[static_cast<std::size_t>(bar) % prog.size()];
        const auto voicing = detail::voiceChord(p, chordRoot, detail::chordVoices(tension, bar), kChordLow, kChordHigh, prev);
        prev = voicing;

        std::vector<double> starts;
        for (int s : steps)
            starts.push_back(bar * barBeats + s * kStepBeats + rhythm::swingOffsetBeats(s, kStepBeats, p.swing));
        for (std::size_t i = 0; i < steps.size(); ++i) {
            const double nextStart = (i + 1 < steps.size()) ? starts[i + 1] : (bar + 1) * barBeats;
            const double gap = nextStart - starts[i];
            double len = (style == ChordRhythm::Sustained) ? gap * 0.95 : std::min(0.5, gap * 0.9);
            len = std::max(0.05, std::min(len, total - starts[i]));
            const int vel = std::clamp(90 + (steps[i] % 4 == 2 ? 8 : 0) + rng.range(-4, 4), 1, 127);
            for (int pitch : voicing) {
                midi::Note n;
                n.pitch = pitch;
                n.start = starts[i];
                n.length = len;
                n.velocity = vel;
                n.channel = 4;
                t.notes.push_back(n);
            }
        }
    }
    t.sortByStart();
    return t;
}

inline midi::Track generatePads(const GenParams& p, const std::vector<int>& prog) {
    p.validate();
    if (prog.empty()) throw std::invalid_argument("progressao vazia");
    const double tension = std::clamp(p.tension, 0.0, 1.0);
    Rng rng(p.seed ^ 0x9AD59AD5ULL);

    const double barBeats = p.beatsPerBar;
    midi::Track t;
    t.name = "Pads";
    std::vector<int> prev;
    for (int bar = 0; bar < p.bars; ++bar) {
        const int chordRoot = prog[static_cast<std::size_t>(bar) % prog.size()];
        const auto closed = detail::voiceChord(p, chordRoot, detail::chordVoices(tension, bar), kPadLow, kPadHigh, prev);
        prev = closed;  // a conducao de vozes usa o acorde fechado
        auto open = closed;  // voicing aberto: a segunda voz sobe uma oitava
        if (open.size() >= 3) open[1] += 12;
        std::sort(open.begin(), open.end());
        for (int pitch : open) {
            midi::Note n;
            n.pitch = pitch;
            n.start = bar * barBeats;
            n.length = barBeats;  // sustenta o compasso inteiro, sem pausas entre acordes
            n.velocity = std::clamp(72 + rng.range(-3, 3), 1, 127);
            n.channel = 5;
            t.notes.push_back(n);
        }
    }
    return t;
}

}  // namespace epinox::gen
