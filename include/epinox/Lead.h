// EPINOX MIDI - LEAD GENERATOR (Fase 3).
// Constroi um motivo de um compasso e o desenvolve em frases de 4 compassos:
//   A  |  A' (acompanha o acorde)  |  inversao (ou nova ideia)  |  contorno invertido (resposta)
// Nos tempos fortes as notas sao puxadas para tons do acorde do compasso.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <vector>

#include "epinox/GenParams.h"
#include "epinox/Midi.h"
#include "epinox/Motif.h"
#include "epinox/Rhythm.h"
#include "epinox/Rng.h"
#include "epinox/Scale.h"

namespace epinox::gen {

namespace detail {

inline int nearestChordDegree(int degree, int chordRoot, int n) {
    int best = degree, bestDist = 1 << 30;
    for (int v = 0; v < 3; ++v)
        for (int k = -2; k <= 3; ++k) {
            const int c = chordRoot + 2 * v + n * k;
            const int dist = std::abs(c - degree);
            if (dist < bestDist) { bestDist = dist; best = c; }
        }
    return best;
}

inline bool onBeat(double startInBar) {
    const double beats = startInBar;
    return std::abs(beats - std::round(beats)) < 1e-9;
}

}  // namespace detail

inline midi::Track generateLead(const GenParams& p, const std::vector<int>& prog) {
    p.validate();
    if (prog.empty()) throw std::invalid_argument("progressao vazia");
    const double density = std::clamp(p.density * genreProfile(p.genre).leadDensityScale, 0.0, 1.0);
    const double variation = std::clamp(p.variation, 0.0, 1.0);
    Rng rng(p.seed ^ 0x1EAD1EAD1EADULL);

    const int n = p.scale.size();
    const int spb = p.beatsPerBar * 4;
    const double barBeats = p.beatsPerBar;
    const double total = barBeats * p.bars;
    const int root0 = prog[0];

    const double breath = std::clamp(p.breath, 0.0, 1.0);
    std::vector<int> steps;
    if (p.leadSequenced) {
        // lead sequenciado: toca TODOS os passos da grade (semicolcheias ou colcheias), sem nenhuma pausa
        const int rate = density > genreProfile(p.genre).arpSixteenthAbove ? 1 : 2;
        for (int s = 0; s < spb; s += rate) steps.push_back(s);
    } else {
        // ritmo do motivo: euclidiano, sempre com golpe no primeiro passo
        const int pulses = std::clamp(static_cast<int>(std::lround(2 + density * (spb / 2.0 - 2))), 2, spb);
        auto pat = rhythm::euclidean(pulses, spb, rng.range(0, spb - 1));
        pat[0] = true;
        for (int s = 0; s < spb; ++s)
            if (pat[static_cast<std::size_t>(s)]) steps.push_back(s);
    }

    auto makeMotif = [&](const std::vector<int>& degrees) {
        std::vector<theory::MotifNote> notes;
        for (std::size_t i = 0; i < steps.size(); ++i) {
            const int s = steps[i];
            const int nextS = (i + 1 < steps.size()) ? steps[i + 1] : spb;
            theory::MotifNote m;
            m.degree = degrees[i];
            m.start = s * kStepBeats;
            m.length = std::min(nextS - s, 4) * kStepBeats * 0.9;
            m.velocity = std::clamp((s % 4 == 0 ? 100 : 85) + rng.range(-5, 5), 1, 127);
            notes.push_back(m);
        }
        return theory::Motif(std::move(notes), barBeats);
    };

    // caminhada melodica por graus: predominio de passos curtos, saltos raros
    auto walk = [&](int startDegree) {
        std::vector<int> d;
        int cur = startDegree;
        for (std::size_t i = 0; i < steps.size(); ++i) {
            if (i > 0) {
                const double u = rng.uniform();
                const int sign = rng.chance(0.5) ? 1 : -1;
                int delta = 0;
                if (u < 0.15) delta = 0;
                else if (u < 0.65) delta = sign;
                else if (u < 0.90) delta = 2 * sign;
                else delta = (rng.chance(0.5) ? 3 : 4) * sign;
                cur = std::clamp(cur + delta, startDegree - 4, startDegree + n + 2);
            }
            d.push_back(cur);
        }
        return d;
    };

    const theory::Motif motifA = makeMotif(walk(root0));

    midi::Track t;
    t.name = "Lead";
    const int rootMidi = p.scale.rootMidi(p.leadOctave);

    for (int bar = 0; bar < p.bars; ++bar) {
        const int chordRoot = prog[static_cast<std::size_t>(bar) % prog.size()];
        const int shift = chordRoot - root0;
        const int pos = bar % 4;

        theory::Motif m = motifA;
        if (pos == 1 && rng.chance(variation)) {
            m = makeMotif(walk(root0));                       // ideia nova
        } else if (pos == 2 && variation >= 0.3) {
            m = motifA.inverted(root0);                       // inversao em torno da tonica original
        } else if (pos == 3) {                                // mesmo ritmo, contorno invertido no tempo
            std::vector<int> rev;
            for (const auto& x : motifA.notes()) rev.push_back(x.degree);
            std::reverse(rev.begin(), rev.end());
            m = makeMotif(rev);
        }
        m = m.transposed(shift);

        // realiza as notas, puxando tempos fortes para tons do acorde
        for (const auto& mn : m.notes()) {
            int degree = mn.degree;
            if (detail::onBeat(mn.start)) degree = detail::nearestChordDegree(degree, chordRoot, n);
            int pitch = p.scale.degreeToPitch(degree, rootMidi);
            while (pitch > 91) pitch -= 12;
            while (pitch < 48) pitch += 12;
            const int step = static_cast<int>(std::lround(mn.start / kStepBeats));
            if (step != 0 && breath > 0.0 && rng.chance(breath * 0.4)) continue;  // pausa so se o usuario pediu
            midi::Note out;
            out.pitch = pitch;
            out.start = bar * barBeats + mn.start + rhythm::swingOffsetBeats(step, kStepBeats, p.swing);
            out.length = mn.length;
            out.velocity = mn.velocity;
            out.channel = 2;
            t.notes.push_back(out);
        }
    }

    // monofonico: nenhuma nota invade a seguinte (o swing pode atrasar o inicio)
    t.sortByStart();
    for (std::size_t i = 0; i < t.notes.size(); ++i) {
        const double limit = (i + 1 < t.notes.size()) ? t.notes[i + 1].start : total;
        t.notes[i].length = std::max(0.05, std::min(t.notes[i].length, limit - t.notes[i].start - 0.01));
    }
    return t;
}

}  // namespace epinox::gen
