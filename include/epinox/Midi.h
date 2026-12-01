// EPINOX MIDI - MIDI Core: tipos basicos (nota, pista, composicao).
// Tempo sempre em "beats" (semínimas); a conversao para ticks fica no MidiFile.h.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

namespace epinox::midi {

inline constexpr int kPpq = 480;  // ticks por semínima nos arquivos .mid

struct Note {
    int pitch = 60;         // 0..127
    double start = 0.0;     // beats
    double length = 0.25;   // beats
    int velocity = 100;     // 1..127
    int channel = 0;        // 0..15

    double end() const { return start + length; }
};

struct Track {
    std::string name;
    std::vector<Note> notes;

    void sortByStart() {
        std::stable_sort(notes.begin(), notes.end(),
                         [](const Note& a, const Note& b) { return a.start < b.start; });
    }

    double endBeat() const {
        double e = 0.0;
        for (const auto& n : notes) e = std::max(e, n.end());
        return e;
    }
};

struct Composition {
    double bpm = 120.0;
    int beatsPerBar = 4;
    std::vector<Track> tracks;
};

}  // namespace epinox::midi
