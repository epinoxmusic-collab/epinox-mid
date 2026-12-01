// EPINOX MIDI - MIDI Export Engine: escreve Standard MIDI File (formato 1).
// Pista 0 = mapa de tempo (tempo + compasso); demais = uma pista por Track.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "epinox/Midi.h"

namespace epinox::midi {

namespace detail {

inline void put16(std::vector<std::uint8_t>& o, unsigned v) {
    o.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    o.push_back(static_cast<std::uint8_t>(v & 0xFF));
}

inline void put32(std::vector<std::uint8_t>& o, std::uint32_t v) {
    for (int s = 24; s >= 0; s -= 8) o.push_back(static_cast<std::uint8_t>((v >> s) & 0xFF));
}

inline void putVlq(std::vector<std::uint8_t>& o, std::uint32_t v) {
    std::uint8_t buf[5];
    int n = 0;
    buf[n++] = static_cast<std::uint8_t>(v & 0x7F);
    while ((v >>= 7) != 0) buf[n++] = static_cast<std::uint8_t>((v & 0x7F) | 0x80);
    while (n > 0) o.push_back(buf[--n]);
}

struct Event {
    std::uint32_t tick;
    int order;  // desempate no mesmo tick: note-off (0) antes de note-on (1)
    std::vector<std::uint8_t> bytes;
};

inline void appendChunk(std::vector<std::uint8_t>& out, const char (&id)[5],
                        const std::vector<std::uint8_t>& body) {
    for (int i = 0; i < 4; ++i) out.push_back(static_cast<std::uint8_t>(id[i]));
    put32(out, static_cast<std::uint32_t>(body.size()));
    out.insert(out.end(), body.begin(), body.end());
}

inline void putMetaText(std::vector<std::uint8_t>& body, std::uint8_t type, const std::string& s) {
    putVlq(body, 0);
    body.push_back(0xFF);
    body.push_back(type);
    putVlq(body, static_cast<std::uint32_t>(s.size()));
    body.insert(body.end(), s.begin(), s.end());
}

inline std::uint32_t toTick(double beats) {
    return static_cast<std::uint32_t>(std::llround(std::max(0.0, beats) * kPpq));
}

}  // namespace detail

inline std::vector<std::uint8_t> toSmf(const Composition& c) {
    using namespace detail;
    if (c.bpm < 20.0 || c.bpm > 400.0) throw std::invalid_argument("bpm fora de 20..400");
    if (c.beatsPerBar < 1 || c.beatsPerBar > 32) throw std::invalid_argument("beatsPerBar invalido");

    std::vector<std::uint8_t> file;
    {
        std::vector<std::uint8_t> head;
        put16(head, 1);                                             // formato 1
        put16(head, static_cast<unsigned>(c.tracks.size() + 1));    // numero de pistas
        put16(head, static_cast<unsigned>(kPpq));
        appendChunk(file, "MThd", head);
    }

    {  // pista de tempo
        std::vector<std::uint8_t> body;
        putMetaText(body, 0x03, "Epinox Tempo");
        putVlq(body, 0);
        body.insert(body.end(), {0xFF, 0x51, 0x03});
        const auto usPerBeat = static_cast<std::uint32_t>(std::llround(60000000.0 / c.bpm));
        body.push_back(static_cast<std::uint8_t>((usPerBeat >> 16) & 0xFF));
        body.push_back(static_cast<std::uint8_t>((usPerBeat >> 8) & 0xFF));
        body.push_back(static_cast<std::uint8_t>(usPerBeat & 0xFF));
        putVlq(body, 0);
        body.insert(body.end(), {0xFF, 0x58, 0x04, static_cast<std::uint8_t>(c.beatsPerBar), 2, 24, 8});
        putVlq(body, 0);
        body.insert(body.end(), {0xFF, 0x2F, 0x00});
        appendChunk(file, "MTrk", body);
    }

    for (const auto& t : c.tracks) {
        std::vector<Event> ev;
        ev.reserve(t.notes.size() * 2);
        for (const auto& n : t.notes) {
            const auto ch = static_cast<std::uint8_t>(std::clamp(n.channel, 0, 15));
            const auto pitch = static_cast<std::uint8_t>(std::clamp(n.pitch, 0, 127));
            const auto vel = static_cast<std::uint8_t>(std::clamp(n.velocity, 1, 127));
            const std::uint32_t on = toTick(n.start);
            const std::uint32_t off = std::max(on + 1, toTick(n.end()));
            ev.push_back({on, 1, {static_cast<std::uint8_t>(0x90 | ch), pitch, vel}});
            ev.push_back({off, 0, {static_cast<std::uint8_t>(0x80 | ch), pitch, 0}});
        }
        std::stable_sort(ev.begin(), ev.end(), [](const Event& a, const Event& b) {
            return a.tick != b.tick ? a.tick < b.tick : a.order < b.order;
        });

        std::vector<std::uint8_t> body;
        putMetaText(body, 0x03, t.name.empty() ? "Track" : t.name);
        std::uint32_t last = 0;
        for (const auto& e : ev) {
            putVlq(body, e.tick - last);
            last = e.tick;
            body.insert(body.end(), e.bytes.begin(), e.bytes.end());
        }
        putVlq(body, 0);
        body.insert(body.end(), {0xFF, 0x2F, 0x00});
        appendChunk(file, "MTrk", body);
    }
    return file;
}

inline void writeSmfFile(const Composition& c, const std::string& path) {
    const auto bytes = toSmf(c);
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) throw std::runtime_error("nao foi possivel abrir " + path);
    f.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (!f) throw std::runtime_error("falha ao escrever " + path);
}

}  // namespace epinox::midi
