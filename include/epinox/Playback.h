// EPINOX MIDI - agendamento da reproducao do loop (sem JUCE, testavel).
// Dado um bloco de tempo [p0, p1) em beats, devolve os note-on/note-off que caem nele, em ordem de tempo
// (note-off antes de note-on no mesmo instante). `resolve` aplica a tabela de notas soando: nunca emite um
// off para nota que nao soa, e faz off + on quando a mesma altura e retocada.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "epinox/Midi.h"

namespace epinox::playback {

struct Event {
    double beat;
    bool isOn;
    int channel;  // 0..15
    int pitch;
    int velocity;
};

using Sounding = std::array<std::array<bool, 128>, 16>;

inline void collect(const midi::Composition& comp, double loopBeats, double p0, double p1, std::vector<Event>& out) {
    out.clear();
    if (loopBeats <= 0.0 || p1 <= 0.0 || p1 <= p0) return;
    const auto kFirst = std::max(0LL, static_cast<long long>(std::floor(p0 / loopBeats)));
    const auto kLast = static_cast<long long>(std::floor((p1 - 1e-9) / loopBeats));
    for (const auto& track : comp.tracks)
        for (const auto& n : track.notes) {
            const int ch = std::clamp(n.channel, 0, 15);
            for (long long k = kFirst; k <= kLast; ++k) {
                const double on = static_cast<double>(k) * loopBeats + n.start;
                const double off = static_cast<double>(k) * loopBeats + std::min(n.end(), loopBeats);
                if (off >= p0 && off < p1) out.push_back({off, false, ch, n.pitch, 0});
                if (on >= p0 && on < p1) out.push_back({on, true, ch, n.pitch, n.velocity});
            }
        }
    std::stable_sort(out.begin(), out.end(), [](const Event& a, const Event& b) {
        if (a.beat != b.beat) return a.beat < b.beat;
        return !a.isOn && b.isOn;  // off antes de on
    });
}

// `emit(const Event&)` recebe os eventos que de fato devem sair (com offs de retrigger incluidos).
template <class Emit>
void resolve(const std::vector<Event>& events, Sounding& sounding, Emit&& emit) {
    for (const auto& e : events) {
        bool& slot = sounding[static_cast<std::size_t>(e.channel)][static_cast<std::size_t>(e.pitch)];
        if (e.isOn) {
            if (slot) emit(Event{e.beat, false, e.channel, e.pitch, 0});  // retrigger
            emit(e);
            slot = true;
        } else if (slot) {
            emit(e);
            slot = false;
        }
    }
}

}  // namespace epinox::playback
