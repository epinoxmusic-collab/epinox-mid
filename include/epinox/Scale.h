// EPINOX MIDI - Music Theory Engine: escalas.
// As escalas ficam num registro extensivel: ScaleLibrary::add() inclui novas em tempo de execucao.
// Nao e thread-safe para escrita; registre escalas extras na inicializacao.
#pragma once

#include <algorithm>
#include <deque>
#include <stdexcept>
#include <string>
#include <vector>

#include "epinox/PitchClassSet.h"

namespace epinox::theory {

struct ScaleDef {
    std::string name;
    std::vector<int> intervals;  // semitons a partir da tonica, crescente, comecando em 0
};

namespace ScaleId {
enum : int {
    Major = 0, Minor, HarmonicMinor, MelodicMinor, Phrygian, Dorian, Lydian,
    Mixolydian, Locrian, Pentatonic, MinorPentatonic
};
}

class ScaleLibrary {
public:
    static ScaleLibrary& instance() {
        static ScaleLibrary lib;
        return lib;
    }

    int add(std::string name, std::vector<int> intervals) {
        if (intervals.empty() || intervals.front() != 0)
            throw std::invalid_argument("escala deve comecar em 0");
        for (std::size_t i = 1; i < intervals.size(); ++i)
            if (intervals[i] <= intervals[i - 1]) throw std::invalid_argument("intervalos devem ser crescentes");
        if (intervals.back() > 11) throw std::invalid_argument("intervalos devem ser < 12");
        defs_.push_back({std::move(name), std::move(intervals)});
        return static_cast<int>(defs_.size()) - 1;
    }

    int count() const { return static_cast<int>(defs_.size()); }

    const ScaleDef& get(int id) const {
        if (id < 0 || id >= count()) throw std::out_of_range("escala inexistente");
        return defs_[static_cast<std::size_t>(id)];
    }

    int find(const std::string& name) const {  // -1 se nao existir
        for (int i = 0; i < count(); ++i)
            if (defs_[static_cast<std::size_t>(i)].name == name) return i;
        return -1;
    }

private:
    ScaleLibrary() {
        add("Major", {0, 2, 4, 5, 7, 9, 11});
        add("Minor", {0, 2, 3, 5, 7, 8, 10});
        add("Harmonic Minor", {0, 2, 3, 5, 7, 8, 11});
        add("Melodic Minor", {0, 2, 3, 5, 7, 9, 11});
        add("Phrygian", {0, 1, 3, 5, 7, 8, 10});
        add("Dorian", {0, 2, 3, 5, 7, 9, 10});
        add("Lydian", {0, 2, 4, 6, 7, 9, 11});
        add("Mixolydian", {0, 2, 4, 5, 7, 9, 10});
        add("Locrian", {0, 1, 3, 5, 6, 8, 10});
        add("Pentatonic", {0, 2, 4, 7, 9});
        add("Minor Pentatonic", {0, 3, 5, 7, 10});
    }
    std::deque<ScaleDef> defs_;  // deque: referencias continuam validas apos add()
};

class Scale {
public:
    explicit Scale(int rootPitchClass = 0, int scaleId = ScaleId::Minor)
        : root_(PitchClassSet::wrap(rootPitchClass)), id_(scaleId) {
        (void)ScaleLibrary::instance().get(scaleId);  // valida o id
    }

    int root() const { return root_; }
    int id() const { return id_; }
    const ScaleDef& def() const { return ScaleLibrary::instance().get(id_); }
    int size() const { return static_cast<int>(def().intervals.size()); }

    // MIDI da tonica na oitava dada (convencao C4 = 60).
    int rootMidi(int octave) const { return 12 * (octave + 1) + root_; }

    PitchClassSet pitchClasses() const {
        std::uint16_t mask = 0;
        for (int i : def().intervals) mask = static_cast<std::uint16_t>(mask | (1u << PitchClassSet::wrap(i + root_)));
        return PitchClassSet(mask);
    }

    bool contains(int pitch) const { return pitchClasses().contains(pitch); }

    // Grau 0 = tonica em rootMidi; graus fora de 0..size-1 sobem/descem oitavas.
    int degreeToPitch(int degree, int rootMidi) const {
        const int n = size();
        int oct = degree / n;
        int idx = degree % n;
        if (idx < 0) { idx += n; --oct; }
        return rootMidi + def().intervals[static_cast<std::size_t>(idx)] + 12 * oct;
    }

    // Nota da escala mais proxima (empate: a de baixo).
    int snap(int pitch) const {
        for (int d = 0; d <= 12; ++d) {
            if (contains(pitch - d)) return pitch - d;
            if (contains(pitch + d)) return pitch + d;
        }
        return pitch;
    }

    // Acorde por terças empilhadas dentro da escala.
    std::vector<int> chord(int degree, int rootMidi, int voices = 3) const {
        std::vector<int> c;
        for (int i = 0; i < voices; ++i) c.push_back(degreeToPitch(degree + 2 * i, rootMidi));
        return c;
    }

private:
    int root_;
    int id_;
};

}  // namespace epinox::theory
