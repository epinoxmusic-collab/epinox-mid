// EPINOX MIDI - Music Theory Engine: motivos melodicos em graus de escala.
// Um Motif independe de tonalidade; toNotes() o realiza numa Scale.
#pragma once

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "epinox/Midi.h"
#include "epinox/Scale.h"

namespace epinox::theory {

struct MotifNote {
    int degree = 0;         // grau da escala (0 = tonica; negativos/maiores que size = outras oitavas)
    double start = 0.0;     // beats dentro do motivo
    double length = 0.25;   // beats
    int velocity = 100;
};

class Motif {
public:
    Motif(std::vector<MotifNote> notes, double lengthBeats)
        : notes_(std::move(notes)), length_(lengthBeats) {
        if (length_ <= 0.0) throw std::invalid_argument("motivo precisa de duracao > 0");
        for (const auto& n : notes_) {
            if (n.start < 0.0 || n.length <= 0.0 || n.start + n.length > length_ + 1e-9)
                throw std::invalid_argument("nota fora dos limites do motivo");
        }
    }

    const std::vector<MotifNote>& notes() const { return notes_; }
    double lengthBeats() const { return length_; }

    Motif transposed(int degrees) const {
        auto n = notes_;
        for (auto& x : n) x.degree += degrees;
        return Motif(std::move(n), length_);
    }

    Motif inverted(int axisDegree = 0) const {
        auto n = notes_;
        for (auto& x : n) x.degree = 2 * axisDegree - x.degree;
        return Motif(std::move(n), length_);
    }

    Motif retrograde() const {
        auto n = notes_;
        for (auto& x : n) x.start = length_ - (x.start + x.length);
        std::sort(n.begin(), n.end(), [](const MotifNote& a, const MotifNote& b) { return a.start < b.start; });
        return Motif(std::move(n), length_);
    }

    std::vector<midi::Note> toNotes(const Scale& scale, int rootMidi, double offsetBeats = 0.0) const {
        std::vector<midi::Note> out;
        out.reserve(notes_.size());
        for (const auto& n : notes_) {
            midi::Note m;
            m.pitch = std::clamp(scale.degreeToPitch(n.degree, rootMidi), 0, 127);
            m.start = offsetBeats + n.start;
            m.length = n.length;
            m.velocity = n.velocity;
            out.push_back(m);
        }
        return out;
    }

private:
    std::vector<MotifNote> notes_;
    double length_;
};

}  // namespace epinox::theory
