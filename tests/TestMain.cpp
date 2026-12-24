// Testes do core EPINOX (sem JUCE, sem framework externo).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "epinox/Batch.h"
#include "epinox/Composition.h"
#include "epinox/Generators.h"
#include "epinox/Harmony.h"
#include "epinox/Midi.h"
#include "epinox/Playback.h"
#include "epinox/Presets.h"
#include "epinox/MidiFile.h"
#include "epinox/Motif.h"
#include "epinox/PitchClassSet.h"
#include "epinox/Randomize.h"
#include "epinox/Rhythm.h"
#include "epinox/Rng.h"
#include "epinox/Scale.h"

using namespace epinox;

static int g_fail = 0, g_checks = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_fail;                                                            \
            std::printf("FALHOU %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                        \
    } while (0)

template <class F>
static bool throws(F f) {
    try { f(); } catch (const std::exception&) { return true; }
    return false;
}

static void testRng() {
    Rng a(42), b(42), c(43);
    bool same = true, diff = false;
    for (int i = 0; i < 100; ++i) {
        const auto x = a.next();
        same = same && (x == b.next());
        diff = diff || (x != c.next());
    }
    CHECK(same);
    CHECK(diff);
    Rng r(7);
    for (int i = 0; i < 1000; ++i) {
        const double u = r.uniform();
        CHECK(u >= 0.0 && u < 1.0);
        const int v = r.range(-3, 5);
        CHECK(v >= -3 && v <= 5);
    }
}

static void testPitchClassSet() {
    theory::PitchClassSet s{0, 4, 7};
    CHECK(s.count() == 3);
    CHECK(s.contains(4) && s.contains(16) && s.contains(-8));
    CHECK(!s.contains(1));
    CHECK((s.transposed(2) == theory::PitchClassSet{2, 6, 9}));
    CHECK((s.transposed(12) == s));
    CHECK((s.inverted(0) == theory::PitchClassSet{0, 8, 5}));
    CHECK((s.toVector() == std::vector<int>{0, 4, 7}));
}

static void testScales() {
    using namespace theory;
    auto& lib = ScaleLibrary::instance();
    CHECK(lib.count() >= 11);
    CHECK(lib.find("Dorian") == ScaleId::Dorian);
    CHECK(lib.find("nao existe") == -1);

    Scale cMajor(0, ScaleId::Major);
    CHECK(cMajor.size() == 7);
    CHECK(cMajor.rootMidi(4) == 60);
    CHECK(cMajor.degreeToPitch(0, 60) == 60);
    CHECK(cMajor.degreeToPitch(2, 60) == 64);
    CHECK(cMajor.degreeToPitch(7, 60) == 72);
    CHECK(cMajor.degreeToPitch(-1, 60) == 59);
    CHECK(cMajor.degreeToPitch(-7, 60) == 48);
    CHECK(cMajor.contains(67) && !cMajor.contains(66));
    CHECK(cMajor.snap(66) == 65);  // empate F/G -> de baixo
    CHECK(cMajor.snap(64) == 64);
    CHECK((cMajor.chord(0, 60) == std::vector<int>{60, 64, 67}));

    Scale aMinor(9, ScaleId::Minor);
    CHECK(aMinor.pitchClasses() == cMajor.pitchClasses());
    CHECK((aMinor.chord(0, 57) == std::vector<int>{57, 60, 64}));

    // todas as escalas embutidas: crescentes, comecam em 0, cabem em 12
    for (int id = 0; id < ScaleId::MinorPentatonic + 1; ++id) {
        const auto& d = lib.get(id);
        CHECK(d.intervals.front() == 0 && d.intervals.back() < 12);
        CHECK(std::is_sorted(d.intervals.begin(), d.intervals.end()));
    }
    CHECK(Scale(9, ScaleId::Pentatonic).size() == 5);

    // extensibilidade
    const int whole = lib.add("Whole Tone", {0, 2, 4, 6, 8, 10});
    CHECK(Scale(0, whole).size() == 6);
    CHECK(lib.find("Whole Tone") == whole);
    CHECK(throws([&] { lib.add("ruim", {0, 5, 3}); }));
    CHECK(throws([&] { lib.add("ruim2", {1, 2}); }));
    CHECK(throws([&] { Scale(0, 9999); }));
    CHECK(Scale(-3, ScaleId::Major).root() == 9);
}

static void testRhythm() {
    for (int steps = 1; steps <= 16; ++steps) {
        for (int pulses = 0; pulses <= steps; ++pulses) {
            for (int rot = 0; rot < steps; ++rot) {
                const auto p = rhythm::euclidean(pulses, steps, rot);
                CHECK(static_cast<int>(std::count(p.begin(), p.end(), true)) == pulses);
            }
        }
    }
    // distribuicao maximamente uniforme: intervalos entre golpes diferem em no maximo 1
    const auto p = rhythm::euclidean(5, 16);
    std::vector<int> idx;
    for (int i = 0; i < 16; ++i) if (p[static_cast<std::size_t>(i)]) idx.push_back(i);
    int mn = 99, mx = 0;
    for (std::size_t i = 0; i < idx.size(); ++i) {
        const int gap = (idx[(i + 1) % idx.size()] - idx[i] + 16) % 16;
        mn = std::min(mn, gap);
        mx = std::max(mx, gap);
    }
    CHECK(mx - mn <= 1);
    const auto t = rhythm::euclidean(3, 8);  // tresillo
    CHECK((t == std::vector<bool>{true, false, false, true, false, false, true, false}));
    CHECK(throws([] { rhythm::euclidean(9, 8); }));
    CHECK(throws([] { rhythm::euclidean(1, 0); }));
    CHECK(rhythm::rotated(t, 1)[1] == true);
    CHECK(rhythm::swingOffsetBeats(0, 0.25, 1.0) == 0.0);
    CHECK(std::abs(rhythm::swingOffsetBeats(1, 0.25, 1.0) - 0.125) < 1e-12);
    CHECK(rhythm::swingOffsetBeats(1, 0.25, 0.0) == 0.0);

    midi::Track tr;
    for (int i = 0; i < 50; ++i) tr.notes.push_back({60, i * 0.25, 0.2, 100, 0});
    Rng rng(5);
    rhythm::humanize(tr, rng, 0.02, 10);
    for (const auto& n : tr.notes) CHECK(n.start >= 0.0 && n.velocity >= 90 && n.velocity <= 110);
    CHECK(std::is_sorted(tr.notes.begin(), tr.notes.end(), [](const midi::Note& a, const midi::Note& b) { return a.start < b.start; }));
}

static void testMotif() {
    using namespace theory;
    Motif m({{0, 0.0, 0.5, 100}, {2, 0.5, 0.5, 90}, {4, 1.0, 1.0, 80}}, 2.0);
    CHECK(m.notes().size() == 3);
    auto t = m.transposed(1);
    CHECK(t.notes()[0].degree == 1 && t.notes()[2].degree == 5);
    auto inv = m.inverted(0);
    CHECK(inv.notes()[1].degree == -2);
    auto r = m.retrograde();
    CHECK(r.notes()[0].degree == 4 && r.notes()[0].start == 0.0);
    CHECK(r.notes()[2].degree == 0 && std::abs(r.notes()[2].start - 1.5) < 1e-12);
    CHECK(m.retrograde().retrograde().notes()[1].degree == m.notes()[1].degree);
    Scale cMaj(0, ScaleId::Major);
    auto notes = m.toNotes(cMaj, 60, 4.0);
    CHECK(notes[0].pitch == 60 && notes[1].pitch == 64 && notes[2].pitch == 67);
    CHECK(notes[0].start == 4.0);
    CHECK(throws([] { Motif({}, 0.0); }));
    CHECK(throws([] { Motif({{0, 1.5, 1.0, 100}}, 2.0); }));  // passa do fim
}

// leitor minimo de SMF para verificar o escritor
struct SmfInfo { int format = -1, tracks = 0, ppq = 0; int noteOns = 0, noteOffs = 0; bool ok = false; };
static SmfInfo parseSmf(const std::vector<std::uint8_t>& b) {
    SmfInfo info;
    auto rd16 = [&](std::size_t i) { return (b[i] << 8) | b[i + 1]; };
    auto rd32 = [&](std::size_t i) { return (std::uint32_t(b[i]) << 24) | (b[i + 1] << 16) | (b[i + 2] << 8) | b[i + 3]; };
    if (b.size() < 14 || std::string(b.begin(), b.begin() + 4) != "MThd" || rd32(4) != 6) return info;
    info.format = rd16(8); info.tracks = rd16(10); info.ppq = rd16(12);
    std::size_t pos = 14;
    for (int t = 0; t < info.tracks; ++t) {
        if (pos + 8 > b.size() || std::string(b.begin() + pos, b.begin() + pos + 4) != "MTrk") return info;
        const std::size_t len = rd32(pos + 4);
        std::size_t i = pos + 8;
        const std::size_t end = i + len;
        if (end > b.size()) return info;
        std::uint8_t running = 0;
        bool sawEnd = false;
        while (i < end) {
            while (b[i] & 0x80) ++i;  // delta VLQ
            ++i;
            std::uint8_t st = b[i];
            if (st == 0xFF) {
                const std::uint8_t type = b[i + 1];
                i += 2;
                std::size_t l = 0;
                while (b[i] & 0x80) l = (l << 7) | (b[i++] & 0x7F);
                l = (l << 7) | b[i++];
                i += l;
                if (type == 0x2F) sawEnd = true;
            } else {
                if (st & 0x80) { running = st; ++i; } else st = running;
                const int kind = running & 0xF0;
                if (kind == 0x90) { ++info.noteOns; i += 2; }
                else if (kind == 0x80) { ++info.noteOffs; i += 2; }
                else return info;
            }
        }
        if (!sawEnd) return info;
        pos = end;
    }
    info.ok = (pos == b.size());
    return info;
}

static void testMidiFile() {
    midi::Composition c;
    c.bpm = 128;
    midi::Track t;
    t.name = "T";
    t.notes.push_back({36, 0.0, 1.0, 100, 0});
    t.notes.push_back({40, 1.0, 0.5, 90, 1});
    t.notes.push_back({43, 1.0, 0.5, 90, 1});  // acorde: dois note-on no mesmo tick
    c.tracks.push_back(t);
    const auto bytes = midi::toSmf(c);
    const auto info = parseSmf(bytes);
    CHECK(info.ok);
    CHECK(info.format == 1 && info.tracks == 2 && info.ppq == midi::kPpq);
    CHECK(info.noteOns == 3 && info.noteOffs == 3);
    // tempo: 60e6/128 = 468750 us = 0x07 0x27 0x0E
    bool tempoFound = false;
    for (std::size_t i = 0; i + 5 < bytes.size(); ++i)
        if (bytes[i] == 0xFF && bytes[i + 1] == 0x51 && bytes[i + 2] == 3 && bytes[i + 3] == 0x07 && bytes[i + 4] == 0x27 && bytes[i + 5] == 0x0E)
            tempoFound = true;
    CHECK(tempoFound);
    c.bpm = 5;
    CHECK(throws([&] { midi::toSmf(c); }));
}

static bool monophonic(const midi::Track& t) {
    auto n = t.notes;
    std::sort(n.begin(), n.end(), [](const midi::Note& a, const midi::Note& b) { return a.start < b.start; });
    for (std::size_t i = 1; i < n.size(); ++i)
        if (n[i - 1].end() > n[i].start + 1e-9) return false;
    return true;
}

static void testGenerators() {
    using namespace theory;
    for (int scaleId = 0; scaleId <= ScaleId::MinorPentatonic; ++scaleId) {
        for (int root = 0; root < 12; root += 3) {
            for (double dens : {0.0, 0.3, 0.6, 1.0}) {
                gen::GenParams p;
                p.scale = Scale(root, scaleId);
                p.bars = 8;
                p.density = dens;
                p.variation = 0.5;
                p.swing = 0.5;
                p.seed = 1000 + static_cast<std::uint64_t>(scaleId * 31 + root);
                const auto bass = gen::generateBass(p);
                const auto sub = gen::generateSubBass(p, bass);
                CHECK(!bass.notes.empty() && !sub.notes.empty());
                CHECK(monophonic(bass) && monophonic(sub));
                const double total = p.bars * p.beatsPerBar;
                for (const auto& n : bass.notes) {
                    CHECK(p.scale.contains(n.pitch));
                    CHECK(n.pitch >= 24 && n.pitch <= 60);
                    CHECK(n.start >= 0.0 && n.end() <= total + 1e-9);
                    CHECK(n.velocity >= 1 && n.velocity <= 127);
                }
                for (const auto& n : sub.notes) {
                    CHECK(n.pitch >= 28 && n.pitch <= 39);
                    CHECK(n.end() <= total + 1e-9);
                }
                // o sub so usa classes de altura do baixo (ou a tonica)
                std::set<int> allowed{p.scale.root()};
                for (const auto& n : bass.notes) allowed.insert(n.pitch % 12);
                for (const auto& n : sub.notes) CHECK(allowed.count(n.pitch % 12) == 1);
            }
        }
    }
    // determinismo e sensibilidade a seed
    gen::GenParams p;
    p.bars = 8; p.density = 0.6; p.variation = 0.6;
    p.seed = 99;
    const auto a = gen::generateBass(p), b = gen::generateBass(p);
    bool same = a.notes.size() == b.notes.size();
    for (std::size_t i = 0; same && i < a.notes.size(); ++i)
        same = a.notes[i].pitch == b.notes[i].pitch && a.notes[i].start == b.notes[i].start;
    CHECK(same);
    p.seed = 100;
    const auto c = gen::generateBass(p);
    bool differs = a.notes.size() != c.notes.size();
    for (std::size_t i = 0; !differs && i < a.notes.size(); ++i)
        differs = a.notes[i].pitch != c.notes[i].pitch || a.notes[i].start != c.notes[i].start;
    CHECK(differs);
    // densidade maior => mais notas
    gen::GenParams lo = p, hi = p;
    lo.density = 0.1; hi.density = 0.9;
    CHECK(gen::generateBass(hi).notes.size() > gen::generateBass(lo).notes.size());
    // a evolucao do padrao preserva a densidade: mesma quantidade de notas em todos os compassos
    {
        gen::GenParams e = p;
        e.bars = 16; e.variation = 1.0; e.density = 0.5;
        const auto tr = gen::generateBass(e);
        std::vector<int> perBar(16, 0);
        for (const auto& n : tr.notes) ++perBar[static_cast<std::size_t>(n.start / e.beatsPerBar)];
        for (int c2 : perBar) CHECK(c2 == perBar[0]);
    }
    // primeira nota e a tonica
    CHECK(a.notes.front().pitch % 12 == p.scale.root());
    // variation 0 => so tonica
    gen::GenParams z = p;
    z.variation = 0.0;
    for (const auto& n : gen::generateBass(z).notes) CHECK(n.pitch % 12 == z.scale.root());
    // parametros invalidos
    gen::GenParams bad = p;
    bad.bars = 0;
    CHECK(throws([&] { gen::generateBass(bad); }));
    // compasso 3/4
    gen::GenParams w = p;
    w.beatsPerBar = 3;
    const auto w34 = gen::generateBass(w);
    for (const auto& n : w34.notes) CHECK(n.end() <= w.bars * 3.0 + 1e-9);
    // composicao completa vira um SMF valido
    const auto comp = gen::generateBassAndSub(p, 130.0);
    const auto info = parseSmf(midi::toSmf(comp));
    CHECK(info.ok && info.tracks == 3);
    CHECK(info.noteOns == static_cast<int>(comp.tracks[0].notes.size() + comp.tracks[1].notes.size()));
}

static std::set<int> chordPcs(const gen::GenParams& p, int rootDegree, int voices) {
    auto v = harmony::chordPitchClasses(p, rootDegree, voices);
    return std::set<int>(v.begin(), v.end());
}

static void testHarmony() {
    gen::GenParams p;
    p.bars = 16;
    const auto prog = harmony::progression(p);
    CHECK(prog.size() == 16);
    for (int d : prog) CHECK(d >= 0 && d < p.scale.size());
    CHECK(prog == harmony::progression(p));                       // determinismo
    CHECK(prog[0] == 0 && prog[4] == 0 && prog[8] == 0);          // cada frase comeca na tonica
    CHECK((harmony::chordDegrees(0) == std::vector<int>{0, 2, 4}));
    CHECK((chordPcs(gen::GenParams{}, 0, 3) == std::set<int>{0, 3, 7}));  // C menor: C Eb G
    gen::GenParams pent;
    pent.scale = theory::Scale(0, theory::ScaleId::Pentatonic);
    for (int d : harmony::progression(pent)) CHECK(d >= 0 && d < 5);
}

static void testLead() {
    using namespace theory;
    for (int scaleId = 0; scaleId <= ScaleId::MinorPentatonic; ++scaleId) {
        for (int root : {0, 4, 9}) {
            for (double dens : {0.0, 0.5, 1.0}) {
                for (double sw : {0.0, 0.7}) {
                    gen::GenParams p;
                    p.scale = Scale(root, scaleId);
                    p.bars = 8; p.density = dens; p.variation = 0.6; p.swing = sw;
                    p.seed = 300 + static_cast<std::uint64_t>(scaleId * 17 + root);
                    const auto prog = harmony::progression(p);
                    const auto lead = gen::generateLead(p, prog);
                    CHECK(!lead.notes.empty());
                    CHECK(monophonic(lead));
                    const double total = p.bars * p.beatsPerBar;
                    for (const auto& n : lead.notes) {
                        CHECK(p.scale.contains(n.pitch));
                        CHECK(n.pitch >= 48 && n.pitch <= 91);
                        CHECK(n.start >= 0.0 && n.end() <= total + 1e-9);
                        CHECK(n.velocity >= 1 && n.velocity <= 127 && n.channel == 2);
                        // nos tempos fortes (sem swing) so tons do acorde do compasso
                        const double inBar = std::fmod(n.start, static_cast<double>(p.beatsPerBar));
                        if (std::abs(inBar - std::round(inBar)) < 1e-9) {
                            const auto bar = static_cast<std::size_t>(n.start / p.beatsPerBar);
                            CHECK(chordPcs(p, prog[bar], 3).count(n.pitch % 12) == 1);
                        }
                    }
                }
            }
        }
    }
    gen::GenParams p;
    p.bars = 8; p.density = 0.6; p.variation = 0.5; p.seed = 11;
    const auto prog = harmony::progression(p);
    const auto a = gen::generateLead(p, prog), b = gen::generateLead(p, prog);
    bool same = a.notes.size() == b.notes.size();
    for (std::size_t i = 0; same && i < a.notes.size(); ++i)
        same = a.notes[i].pitch == b.notes[i].pitch && a.notes[i].start == b.notes[i].start;
    CHECK(same);
    p.seed = 12;
    const auto c = gen::generateLead(p, harmony::progression(p));
    bool differs = a.notes.size() != c.notes.size();
    for (std::size_t i = 0; !differs && i < a.notes.size(); ++i)
        differs = a.notes[i].pitch != c.notes[i].pitch || a.notes[i].start != c.notes[i].start;
    CHECK(differs);
    // densidade maior => mais notas
    gen::GenParams lo = p, hi = p;
    lo.density = 0.0; hi.density = 1.0;
    CHECK(gen::generateLead(hi, harmony::progression(hi)).notes.size() > gen::generateLead(lo, harmony::progression(lo)).notes.size());
    // o motivo se repete: com variation 0 o compasso 0 e o 4 tem o mesmo ritmo
    gen::GenParams r = p;
    r.variation = 0.0; r.bars = 8;
    const auto lr = gen::generateLead(r, harmony::progression(r));
    std::vector<double> rhythm0, rhythm4;
    for (const auto& n : lr.notes) {
        if (n.start < 4.0) rhythm0.push_back(n.start);
        else if (n.start >= 16.0 && n.start < 20.0) rhythm4.push_back(n.start - 16.0);
    }
    CHECK(rhythm0 == rhythm4);
    CHECK(throws([&] { gen::generateLead(p, {}); }));
}

static void testArp() {
    using namespace theory;
    for (int scaleId = 0; scaleId <= ScaleId::MinorPentatonic; ++scaleId) {
        for (int root : {0, 5, 11}) {
            for (int dir = 0; dir < 4; ++dir) {
                for (double sw : {0.0, 0.8}) {
                    gen::GenParams p;
                    p.scale = Scale(root, scaleId);
                    p.bars = 8; p.density = 0.8; p.variation = 0.5; p.swing = sw;
                    p.arpDirection = static_cast<gen::ArpDirection>(dir);
                    p.arpOctaves = 1 + dir % 3;
                    p.seed = 500 + static_cast<std::uint64_t>(scaleId * 13 + root);
                    const auto prog = harmony::progression(p);
                    const auto arp = gen::generateArp(p, prog);
                    CHECK(!arp.notes.empty() && monophonic(arp));
                    const double total = p.bars * p.beatsPerBar;
                    for (const auto& n : arp.notes) {
                        const auto bar = static_cast<std::size_t>(n.start / p.beatsPerBar);
                        CHECK(chordPcs(p, prog[bar], 4).count(n.pitch % 12) == 1);  // so tons do acorde
                        CHECK(n.pitch >= 24 && n.pitch <= 108 && n.channel == 3);
                        CHECK(n.end() <= total + 1e-9 && n.velocity >= 1 && n.velocity <= 127);
                    }
                }
            }
        }
    }
    // direcoes e taxa (variation 0 => sem pausas nem inversoes)
    gen::GenParams p;
    p.bars = 4; p.variation = 0.0; p.arpOctaves = 2; p.density = 0.9;
    const auto prog = harmony::progression(p);
    p.arpDirection = gen::ArpDirection::Up;
    const auto up = gen::generateArp(p, prog);
    CHECK(up.notes.size() == 4 * 16);                       // semicolcheias
    for (std::size_t i = 1; i < up.notes.size(); ++i) {
        const bool sameBar = std::floor(up.notes[i].start / 4) == std::floor(up.notes[i - 1].start / 4);
        if (sameBar && i % 8 != 0) CHECK(up.notes[i].pitch > up.notes[i - 1].pitch);  // 8 vozes por ciclo
    }
    p.arpDirection = gen::ArpDirection::Down;
    const auto down = gen::generateArp(p, prog);
    for (std::size_t i = 1; i < down.notes.size(); ++i) {
        const bool sameBar = std::floor(down.notes[i].start / 4) == std::floor(down.notes[i - 1].start / 4);
        if (sameBar && i % 8 != 0) CHECK(down.notes[i].pitch < down.notes[i - 1].pitch);
    }
    p.density = 0.3;
    CHECK(gen::generateArp(p, prog).notes.size() == 4 * 8);  // colcheias
    // determinismo
    p.arpDirection = gen::ArpDirection::Random; p.variation = 0.4;
    const auto a = gen::generateArp(p, prog), b = gen::generateArp(p, prog);
    bool same = a.notes.size() == b.notes.size();
    for (std::size_t i = 0; same && i < a.notes.size(); ++i)
        same = a.notes[i].pitch == b.notes[i].pitch && a.notes[i].start == b.notes[i].start;
    CHECK(same);
    gen::GenParams bad = p;
    bad.arpOctaves = 4;
    CHECK(throws([&] { gen::generateArp(bad, prog); }));
}

static void testComposition() {
    gen::GenParams p;
    p.bars = 8; p.seed = 21;
    const auto full = gen::generateComposition(p, 130.0);
    CHECK(full.tracks.size() == 6);
    CHECK(full.tracks[0].name == "Bass" && full.tracks[1].name == "Sub Bass" && full.tracks[2].name == "Lead" && full.tracks[3].name == "Arp");
    CHECK(full.tracks[4].name == "Chords" && full.tracks[5].name == "Pads");
    CHECK(gen::generateComposition(p, 130.0, false, false, false, false).tracks.size() == 2);
    CHECK(gen::generateComposition(p, 130.0, true, false, false, false).tracks.size() == 3);
    CHECK(gen::generateComposition(p, 130.0, true, true, false, false).tracks.size() == 4);
    CHECK(gen::generateComposition(p, 130.0, false, false, true, false).tracks.size() == 3);
    CHECK(gen::generateComposition(p, 130.0, false, false, false, true).tracks.size() == 3);
    for (std::size_t i = 0; i < full.tracks.size(); ++i)  // um canal MIDI por pista: 1 a 6
        for (const auto& n : full.tracks[i].notes) CHECK(n.channel == static_cast<int>(i));
    std::size_t notes = 0;
    for (const auto& t : full.tracks) notes += t.notes.size();
    const auto info = parseSmf(midi::toSmf(full));
    CHECK(info.ok && info.tracks == 7 && info.noteOns == static_cast<int>(notes));
}

static gen::GenParams withGenre(gen::Genre g, double density = 0.6, double variation = 0.0) {
    gen::GenParams p;
    p.genre = g;
    p.bars = 8;
    p.density = density;
    p.variation = variation;
    p.seed = 77;
    return p;
}

// "Respiros": sem breath nao pode haver pausas; o lead sequenciado toca todos os passos.
// Notas de cada acorde (agrupadas por inicio)
static std::vector<std::vector<int>> groupByStart(const midi::Track& t) {
    std::vector<std::vector<int>> out;
    double last = -1.0;
    for (const auto& n : t.notes) {
        if (out.empty() || std::abs(n.start - last) > 1e-9) { out.emplace_back(); last = n.start; }
        out.back().push_back(n.pitch);
    }
    for (auto& g : out) std::sort(g.begin(), g.end());
    return out;
}

static void testChordsAndPads() {
    using gen::Genre;
    // propriedades por vertente, escala e tonalidade
    for (int gi = 0; gi < gen::kGenreCount; ++gi) {
        for (int scaleId : {theory::ScaleId::Minor, theory::ScaleId::Major, theory::ScaleId::Dorian, theory::ScaleId::Pentatonic}) {
            for (int root : {0, 6, 11}) {
                for (double tension : {0.0, 0.5, 1.0}) {
                    auto p = withGenre(static_cast<Genre>(gi), 0.6, 0.3);
                    p.scale = theory::Scale(root, scaleId);
                    p.bars = 8; p.tension = tension; p.swing = 0.3;
                    const auto prog = harmony::progression(p);
                    const auto chords = gen::generateChords(p, prog);
                    const auto pads = gen::generatePads(p, prog);
                    CHECK(!chords.notes.empty() && !pads.notes.empty());
                    const double total = p.bars * p.beatsPerBar;
                    for (const auto* t : {&chords, &pads}) {
                        for (const auto& n : t->notes) {
                            const auto bar = static_cast<std::size_t>(n.start / p.beatsPerBar);
                            CHECK(chordPcs(p, prog[bar], 5).count(n.pitch % 12) == 1);  // so tons do acorde
                            CHECK(n.start >= 0.0 && n.end() <= total + 1e-9);
                            CHECK(n.velocity >= 1 && n.velocity <= 127);
                        }
                    }
                    for (const auto& n : chords.notes) CHECK(n.pitch >= gen::kChordLow && n.pitch <= gen::kChordHigh && n.channel == 4);
                    for (const auto& n : pads.notes) CHECK(n.pitch >= gen::kPadLow && n.pitch <= gen::kPadHigh + 12 && n.channel == 5);
                    // numero de vozes segue a tensao: no 1o compasso de cada frase (resolucao) sempre triade
                    for (int bar = 0; bar < p.bars; ++bar) {
                        std::set<int> pitchesInBar;
                        for (const auto& n : pads.notes)
                            if (static_cast<int>(n.start / p.beatsPerBar) == bar) pitchesInBar.insert(n.pitch);
                        const int expected = (tension == 0.0) ? 3 : (bar % 4 == 0 ? 3 : (bar % 4 == 3 ? (tension > 0.66 ? 5 : (tension > 0.33 ? 4 : 3)) : 3 + (0.6 * tension > 0.33 ? 1 : 0)));
                        CHECK(static_cast<int>(pitchesInBar.size()) == expected);
                    }
                }
            }
        }
    }
    // pads: um acorde por compasso, sustentado o compasso inteiro (continuo, sem pausas)
    {
        auto p = withGenre(Genre::Trance, 0.7, 0.5);
        p.bars = 8;
        const auto pads = gen::generatePads(p, harmony::progression(p));
        for (const auto& n : pads.notes) {
            CHECK(std::abs(std::fmod(n.start, 4.0)) < 1e-9);
            CHECK(std::abs(n.length - 4.0) < 1e-9);
        }
        CHECK(groupByStart(pads).size() == 8);
    }
    // conducao de vozes: o centro do acorde nunca salta mais que meia oitava entre compassos
    {
        for (int gi = 0; gi < gen::kGenreCount; ++gi) {
            auto p = withGenre(static_cast<Genre>(gi), 0.6, 0.3);
            p.bars = 16; p.tension = 0.0;  // mesmo numero de vozes
            const auto groups = groupByStart(gen::generatePads(p, harmony::progression(p)));
            auto center = [](const std::vector<int>& g) { return (g.front() + g.back()) / 2.0; };
            for (std::size_t i = 1; i < groups.size(); ++i) CHECK(std::abs(center(groups[i]) - center(groups[i - 1])) <= 6.0);
        }
    }
    // ritmos dos acordes
    {
        auto offbeat = withGenre(Genre::House, 0.6);       // Offbeat
        for (const auto& n : gen::generateChords(offbeat, harmony::progression(offbeat)).notes)
            CHECK(std::abs(std::fmod(n.start, 1.0) - 0.5) < 1e-9);
        auto sustained = withGenre(Genre::Trance, 0.6);    // Sustained: 2 acordes por compasso
        sustained.bars = 4;
        CHECK(groupByStart(gen::generateChords(sustained, harmony::progression(sustained))).size() == 8);
        auto stabs = withGenre(Genre::Tribal, 0.6);        // Stabs: euclidiano
        stabs.bars = 4;
        const int pulses = std::clamp(static_cast<int>(std::lround(3 + 0.6 * 4)), 3, 8);
        CHECK(groupByStart(gen::generateChords(stabs, harmony::progression(stabs))).size() == static_cast<std::size_t>(4 * pulses));
        // o padrao nao muda entre compassos (sem pausas sorteadas)
        const auto g = groupByStart(gen::generateChords(stabs, harmony::progression(stabs)));
        CHECK(g.size() % 4 == 0);
    }
    // determinismo, seed e validacao
    {
        auto p = withGenre(Genre::Techno, 0.6, 0.4);
        p.bars = 8;
        const auto prog = harmony::progression(p);
        const auto a = gen::generateChords(p, prog), b = gen::generateChords(p, prog);
        bool same = a.notes.size() == b.notes.size();
        for (std::size_t i = 0; same && i < a.notes.size(); ++i)
            same = a.notes[i].pitch == b.notes[i].pitch && a.notes[i].start == b.notes[i].start && a.notes[i].velocity == b.notes[i].velocity;
        CHECK(same);
        auto bad = p;
        bad.tension = 1.2;
        CHECK(throws([&] { gen::generateChords(bad, prog); }));
        CHECK(throws([&] { gen::generatePads(p, {}); }));
        // mais tensao => mais notas (mais vozes)
        auto lo = p, hi = p;
        lo.tension = 0.0; hi.tension = 1.0;
        CHECK(gen::generatePads(hi, prog).notes.size() > gen::generatePads(lo, prog).notes.size());
    }
}

static void testNoRests() {
    using gen::Genre;
    for (int gi = 0; gi < gen::kGenreCount; ++gi) {
        for (double var : {0.0, 0.5, 1.0}) {
            for (double dens : {0.2, 0.9}) {
                auto p = withGenre(static_cast<Genre>(gi), dens, var);
                p.bars = 8;
                p.breath = 0.0;
                p.leadSequenced = true;
                const auto prog = harmony::progression(p);
                const double lead = gen::genreProfile(p.genre).arpSixteenthAbove;
                const double scaled = std::clamp(dens * gen::genreProfile(p.genre).leadDensityScale, 0.0, 1.0);
                const int rate = scaled > lead ? 1 : 2;
                const int perBar = 16 / rate;
                const auto l = gen::generateLead(p, prog);
                CHECK(static_cast<int>(l.notes.size()) == perBar * p.bars);
                for (std::size_t i = 0; i < l.notes.size(); ++i)  // grade continua, sem buracos
                    CHECK(std::abs(l.notes[i].start - static_cast<double>(i) * rate * gen::kStepBeats) < 1e-9);
                // arp: arpDirection qualquer, variation qualquer => sem pausas
                const double arpRate = dens > gen::genreProfile(p.genre).arpSixteenthAbove ? 1 : 2;
                for (int dir = 0; dir < 4; ++dir) {
                    p.arpDirection = static_cast<gen::ArpDirection>(dir);
                    const auto a = gen::generateArp(p, prog);
                    CHECK(static_cast<int>(a.notes.size()) == static_cast<int>(16 / arpRate) * p.bars);
                    for (std::size_t i = 0; i < a.notes.size(); ++i)
                        CHECK(std::abs(a.notes[i].start - static_cast<double>(i) * arpRate * gen::kStepBeats) < 1e-9);
                }
            }
        }
    }
    // breath > 0 cria pausas, mas nunca no primeiro passo do compasso
    auto p = withGenre(Genre::Trance, 0.9, 0.0);
    p.bars = 16; p.breath = 1.0;
    const auto prog = harmony::progression(p);
    const auto a = gen::generateArp(p, prog), l = gen::generateLead(p, prog);
    CHECK(a.notes.size() < 16u * 16u && l.notes.size() < 16u * 16u);
    for (int bar = 0; bar < p.bars; ++bar) {
        bool aHas = false, lHas = false;
        for (const auto& n : a.notes) aHas = aHas || std::abs(n.start - bar * 4.0) < 1e-9;
        for (const auto& n : l.notes) lHas = lHas || std::abs(n.start - bar * 4.0) < 1e-9;
        CHECK(aHas && lHas);
    }
    p.breath = 0.5;
    CHECK(gen::generateArp(p, prog).notes.size() > a.notes.size());  // mais breath => menos notas
    p.breath = 1.5;
    CHECK(throws([&] { gen::generateArp(p, prog); }));
    // preset da vertente liga/desliga o lead sequenciado conforme o perfil
    for (int gi = 0; gi < gen::kGenreCount; ++gi) {
        const auto g = static_cast<Genre>(gi);
        CHECK(gen::genreDefaults(gen::GenParams{}, g).leadSequenced == gen::genreProfile(g).leadSequenced);
    }
}

static void testGenres() {
    using gen::Genre;
    CHECK(gen::kGenreCount == 9);
    // perfis coerentes
    for (int gi = 0; gi < gen::kGenreCount; ++gi) {
        const auto& pr = gen::genreProfile(static_cast<Genre>(gi));
        CHECK(pr.name != nullptr && std::string(pr.name).size() > 2);
        CHECK(pr.bpmMin >= 100 && pr.bpmMin < pr.bpmMax && pr.bpmMax <= 160);
        CHECK(pr.densityMin >= 0.0 && pr.densityMin <= pr.densityMax && pr.densityMax <= 1.0);
        CHECK(pr.variationMin >= 0.0 && pr.variationMin <= pr.variationMax && pr.variationMax <= 1.0);
        CHECK(pr.swingMin >= 0.0 && pr.swingMin <= pr.swingMax && pr.swingMax <= 1.0);
        CHECK(!pr.scales.empty() && !pr.progressions.empty());
        for (int s : pr.scales) CHECK(s >= 0 && s <= theory::ScaleId::MinorPentatonic);
        for (int pi : pr.progressions) CHECK(pi >= 0 && pi < 5);
        CHECK(pr.arpOctaves >= 1 && pr.arpOctaves <= 3 && pr.leadDensityScale > 0.0);
    }
    // nomes unicos
    std::set<std::string> names;
    for (int gi = 0; gi < gen::kGenreCount; ++gi) names.insert(gen::genreProfile(static_cast<Genre>(gi)).name);
    CHECK(static_cast<int>(names.size()) == gen::kGenreCount);

    // todas as vertentes geram composicoes validas
    for (int gi = 0; gi < gen::kGenreCount; ++gi) {
        for (double dens : {0.0, 0.5, 1.0}) {
            for (double var : {0.0, 0.8}) {
                auto p = withGenre(static_cast<Genre>(gi), dens, var);
                p.swing = 0.4;
                const auto comp = gen::generateComposition(p, 126.0);
                CHECK(comp.tracks.size() == 6);
                for (std::size_t ti = 0; ti < comp.tracks.size(); ++ti) {
                    CHECK(!comp.tracks[ti].notes.empty());
                    if (ti < 4) CHECK(monophonic(comp.tracks[ti]));  // acordes e pads sao polifonicos
                }
                for (const auto& n : comp.tracks[0].notes) CHECK(p.scale.contains(n.pitch));
                for (const auto& n : comp.tracks[2].notes) CHECK(p.scale.contains(n.pitch));
                CHECK(parseSmf(midi::toSmf(comp)).ok);
            }
        }
    }

    // estilos de baixo (variation 0 => o padrao do compasso 0 se mantem)
    auto startsInBar0 = [](const midi::Track& t) {
        std::vector<int> v;
        for (const auto& n : t.notes) if (n.start < 4.0) v.push_back(static_cast<int>(std::lround(n.start * 4)));
        return v;
    };
    {   // Rolling: nada cai no tempo (passos 0,4,8,12)
        for (auto g : {Genre::Minimal, Genre::Trance})
            for (const auto& n : gen::generateBass(withGenre(g, 0.8)).notes)
                CHECK(std::fmod(n.start, 1.0) > 1e-9);
        // e e bem mais denso que o offbeat com a mesma densidade
        CHECK(gen::generateBass(withGenre(Genre::Minimal, 0.8)).notes.size() >
              gen::generateBass(withGenre(Genre::Techno, 0.8)).notes.size());
    }
    {   // Sparse (deep house) com densidade 0: so metade dos contratempos (a cada 2 tempos)
        for (const auto& n : gen::generateBass(withGenre(Genre::DeepHouse, 0.0)).notes)
            CHECK(std::abs(std::fmod(n.start, 2.0) - 0.5) < 1e-9);
    }
    {   // Syncopated: mesmo numero de golpes que o euclidiano pedido, e ritmo diferente do techno
        const auto tribal = gen::generateBass(withGenre(Genre::Tribal, 0.6));
        const int pulses = std::clamp(static_cast<int>(std::lround(3 + 0.6 * (16 / 2.0 - 2))), 3, 16);
        CHECK(static_cast<int>(startsInBar0(tribal).size()) == pulses);
        CHECK(startsInBar0(tribal) != startsInBar0(gen::generateBass(withGenre(Genre::Techno, 0.6))));
    }
    {   // padrao do Offbeat do Techno continua com o nucleo nos contratempos
        const auto s0 = startsInBar0(gen::generateBass(withGenre(Genre::Techno, 0.6)));
        for (int s : {2, 6, 10, 14}) CHECK(std::count(s0.begin(), s0.end(), s) == 1);
    }
    // arp: Trance (limiar 0.5) usa semicolcheias com densidade 0.6; Techno (0.66) usa colcheias
    {
        auto pt = withGenre(Genre::Trance, 0.6); pt.bars = 4;
        auto pn = withGenre(Genre::Techno, 0.6); pn.bars = 4;
        CHECK(gen::generateArp(pt, harmony::progression(pt)).notes.size() == 4 * 16);
        CHECK(gen::generateArp(pn, harmony::progression(pn)).notes.size() == 4 * 8);
    }
    // lead: Minimal (escala 0.6) toca menos que Melodic Techno (1.1) com a mesma densidade
    {
        auto a = withGenre(Genre::Minimal, 0.6), b = withGenre(Genre::MelodicTechno, 0.6);
        a.leadSequenced = false; b.leadSequenced = false;  // comparacao no modo por frases
        CHECK(gen::generateLead(a, harmony::progression(a)).notes.size() <
              gen::generateLead(b, harmony::progression(b)).notes.size());
    }
    // progressoes respeitam o subconjunto da vertente
    {
        static const int presets[][4] = {{0, 5, 2, 6}, {0, 3, 5, 4}, {0, 6, 5, 6}, {0, 0, 5, 3}, {0, 4, 5, 3}};
        for (int gi = 0; gi < gen::kGenreCount; ++gi) {
            for (std::uint64_t seed = 0; seed < 40; ++seed) {
                auto p = withGenre(static_cast<Genre>(gi));
                p.seed = seed; p.bars = 4; p.variation = 0.0;
                const auto prog = harmony::progression(p);
                bool matches = false;
                for (int pi : gen::genreProfile(p.genre).progressions) {
                    bool all = true;
                    for (int b = 0; b < 4; ++b) all = all && prog[static_cast<std::size_t>(b)] == presets[pi][b] % p.scale.size();
                    matches = matches || all;
                }
                CHECK(matches);
            }
        }
    }

    // randomize: sempre dentro do perfil, valido, deterministico e variado
    for (int gi = 0; gi < gen::kGenreCount; ++gi) {
        const auto g = static_cast<Genre>(gi);
        const auto& pr = gen::genreProfile(g);
        Rng rng(1000 + static_cast<std::uint64_t>(gi));
        std::set<int> keys, seeds;
        std::set<int> scalesSeen;
        for (int i = 0; i < 300; ++i) {
            const auto p = gen::randomizeParams(gen::GenParams{}, g, rng);
            CHECK(p.genre == g);
            CHECK(p.density >= pr.densityMin - 1e-9 && p.density <= pr.densityMax + 1e-9);
            CHECK(p.variation >= pr.variationMin - 1e-9 && p.variation <= pr.variationMax + 1e-9);
            CHECK(p.swing >= pr.swingMin - 1e-9 && p.swing <= pr.swingMax + 1e-9);
            CHECK(std::find(pr.scales.begin(), pr.scales.end(), p.scale.id()) != pr.scales.end());
            CHECK(p.scale.root() >= 0 && p.scale.root() < 12);
            CHECK(p.arpOctaves >= 1 && p.arpOctaves <= 3 && p.seed <= 9999);
            p.validate();
            keys.insert(p.scale.root());
            seeds.insert(static_cast<int>(p.seed));
            scalesSeen.insert(p.scale.id());
        }
        CHECK(keys.size() >= 10);
        CHECK(seeds.size() >= 250);
        CHECK(scalesSeen.size() == pr.scales.size());
        Rng r1(5), r2(5);
        const auto a = gen::randomizeParams(gen::GenParams{}, g, r1), b = gen::randomizeParams(gen::GenParams{}, g, r2);
        CHECK(a.seed == b.seed && a.density == b.density && a.scale.root() == b.scale.root() && a.scale.id() == b.scale.id());
    }
    // preset: valores centrais do perfil, preservando tonalidade e seed
    for (int gi = 0; gi < gen::kGenreCount; ++gi) {
        const auto g = static_cast<Genre>(gi);
        const auto& pr = gen::genreProfile(g);
        gen::GenParams base;
        base.scale = theory::Scale(7, theory::ScaleId::Major);
        base.seed = 1234;
        const auto p = gen::genreDefaults(base, g);
        CHECK(p.scale.root() == 7 && p.seed == 1234 && p.scale.id() == pr.scales.front());
        CHECK(p.density >= pr.densityMin && p.density <= pr.densityMax);
        CHECK(p.arpDirection == pr.arpDirection && p.arpOctaves == pr.arpOctaves);
    }
}

// ---------- Fase 5: baixo segue a harmonia + arranjo por secoes ----------
static void testFullComposition() {
    using namespace epinox;
    // makeArrangement: secoes contiguas, soma = total, cada uma com >= 1 compasso
    for (int total = 1; total <= 64; ++total) {
        const auto secs = gen::makeArrangement(total);
        CHECK(!secs.empty());
        int bar = 0;
        for (const auto& sc : secs) {
            CHECK(sc.startBar == bar);
            CHECK(sc.bars >= 1);
            CHECK(sc.mask != 0);
            bar += sc.bars;
        }
        CHECK(bar == total);
        if (total < 4) CHECK(secs.size() == 1 && secs[0].mask == gen::kAllTracks);
    }
    {
        const auto s32 = gen::makeArrangement(32);
        std::vector<int> lens;
        for (const auto& sc : s32) lens.push_back(sc.bars);
        CHECK((lens == std::vector<int>{4, 4, 8, 4, 4, 8}));
    }
    CHECK(throws([] { gen::makeArrangement(0); }));

    // baixo e sub seguem a fundamental do acorde (variation 0 => so a fundamental)
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        gen::GenParams p;
        p.bars = 8; p.variation = 0.0; p.seed = seed; p.bassFollowsHarmony = true;
        p.genre = gen::Genre::MelodicTechno;
        p.scale = theory::Scale(seed % 12, theory::ScaleId::Minor);
        const auto prog = harmony::progression(p);
        const auto comp = gen::generateComposition(p, 124);
        for (int ti = 0; ti < 2; ++ti) {
            for (const auto& n : comp.tracks[ti].notes) {
                const int bar = static_cast<int>(n.start / p.beatsPerBar + 1e-9);
                const int rootPc = ((p.scale.degreeToPitch(prog[bar % prog.size()], p.scale.rootMidi(4)) % 12) + 12) % 12;
                CHECK(n.pitch % 12 == rootPc);
            }
        }
    }
    // desligado: baixo so na tonica (comportamento anterior)
    {
        gen::GenParams p; p.bars = 8; p.variation = 0.0; p.bassFollowsHarmony = false;
        const auto comp = gen::generateComposition(p, 124);
        for (const auto& n : comp.tracks[0].notes) CHECK(n.pitch % 12 == p.scale.root());
    }
    // seguir a harmonia nao muda a quantidade de golpes do baixo
    {
        gen::GenParams a; a.bars = 8; a.seed = 5;
        auto b = a; b.bassFollowsHarmony = true;
        CHECK(gen::generateBass(a).notes.size() == gen::generateBass(b, harmony::progression(b)).notes.size());
    }

    // arranjo
    for (std::uint64_t seed = 1; seed <= 10; ++seed) {
        for (int bars : {4, 8, 16, 32, 64}) {
            gen::GenParams p; p.bars = bars; p.seed = seed; p.arrange = true; p.density = 0.7;
            const auto secs = gen::makeArrangement(bars);
            const auto comp = gen::generateComposition(p, 126);
            CHECK(comp.tracks.size() == 6);
            for (const auto& t : comp.tracks) {
                const unsigned bit = gen::trackBit(t.name);
                for (const auto& n : t.notes) {
                    const int bar = static_cast<int>(n.start / p.beatsPerBar + 1e-9);
                    const gen::Section* sec = nullptr;
                    for (const auto& sc : secs) if (bar >= sc.startBar && bar < sc.startBar + sc.bars) sec = &sc;
                    CHECK(sec != nullptr);
                    if (!sec) continue;
                    CHECK((sec->mask & bit) != 0);  // pista silenciada nao toca
                    CHECK(n.start + n.length <= (sec->startBar + sec->bars) * p.beatsPerBar + 1e-6);
                }
            }
            // Pads tocam em todo compasso das secoes onde estao ativos
            for (const auto& sc : secs)
                if (sc.mask & gen::kPads)
                    for (int bar = sc.startBar; bar < sc.startBar + sc.bars; ++bar) {
                        bool any = false;
                        for (const auto& n : comp.tracks[5].notes)
                            if (static_cast<int>(n.start / p.beatsPerBar + 1e-9) == bar) any = true;
                        CHECK(any);
                    }
            // Drop: as 6 pistas
            for (const auto& sc : secs)
                if (std::string(sc.name).rfind("Drop", 0) == 0) CHECK(sc.mask == gen::kAllTracks);
        }
    }
    // arrange=false nao altera nada; determinismo
    {
        gen::GenParams p; p.bars = 16; p.seed = 9;
        auto q = p; q.arrange = false;
        CHECK(midi::toSmf(gen::generateComposition(p, 124)) == midi::toSmf(gen::generateComposition(q, 124)));
        p.arrange = true;
        CHECK(midi::toSmf(gen::generateComposition(p, 124)) == midi::toSmf(gen::generateComposition(p, 124)));
        CHECK(midi::toSmf(gen::generateComposition(p, 124)) != midi::toSmf(gen::generateComposition(q, 124)));
        { const auto info = parseSmf(midi::toSmf(gen::generateComposition(p, 124))); CHECK(info.ok && info.tracks == 7); }
    }
    // perfis: quem segue a harmonia
    CHECK(gen::genreProfile(gen::Genre::MelodicTechno).bassFollowsHarmony);
    CHECK(!gen::genreProfile(gen::Genre::Techno).bassFollowsHarmony);
    CHECK(gen::genreDefaults(gen::GenParams{}, gen::Genre::DeepHouse).bassFollowsHarmony);
}

// ---------- Fase 6: groove e humanize ----------
static void testGrooveHumanize() {
    using namespace epinox;
    auto key = [](const midi::Composition& c) {  // (pista, pitch) ordenados: notas e alturas
        std::multiset<std::pair<std::string, int>> m;
        for (const auto& t : c.tracks) for (const auto& n : t.notes) m.insert({t.name, n.pitch});
        return m;
    };
    for (std::uint64_t seed = 1; seed <= 12; ++seed) {
        gen::GenParams base;
        base.bars = 8; base.seed = seed; base.density = 0.7; base.arrange = (seed % 2 == 0);
        base.genre = static_cast<gen::Genre>(seed % gen::kGenreCount);
        const auto ref = gen::generateComposition(base, 126);

        // amount 0: identico
        auto z = base; z.groove = 0.0; z.humanize = 0.0;
        CHECK(midi::toSmf(gen::generateComposition(z, 126)) == midi::toSmf(ref));

        for (double amt : {0.3, 1.0}) {
            auto p = base; p.groove = amt; p.humanize = amt;
            const auto c = gen::generateComposition(p, 126);
            CHECK(c.tracks.size() == ref.tracks.size());
            CHECK(key(c) == key(ref));  // mesmas notas e alturas: nada criado nem removido
            CHECK(midi::toSmf(c) == midi::toSmf(gen::generateComposition(p, 126)));  // determinismo
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
                const auto& t = c.tracks[ti];
                const auto& r = ref.tracks[ti];
                CHECK(t.notes.size() == r.notes.size());
                for (const auto& n : t.notes) {
                    CHECK(n.velocity >= 1 && n.velocity <= 127);
                    CHECK(n.start >= 0.0 && n.length > 0.0);
                    CHECK(n.start + n.length <= p.bars * p.beatsPerBar + 1e-6);
                    CHECK(n.channel == static_cast<int>(ti));
                }
                if (ti < 4)
                    for (std::size_t i = 0; i + 1 < t.notes.size(); ++i)
                        CHECK(t.notes[i].start + t.notes[i].length <= t.notes[i + 1].start + 1e-9);  // monofonia
            }
            // deslocamento maximo de timing: humanize 0.03 + groove 0.03 (beats)
            double maxShift = 0.0;
            for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
                std::vector<double> a, b;
                for (const auto& n : c.tracks[ti].notes) a.push_back(n.start);
                for (const auto& n : ref.tracks[ti].notes) b.push_back(n.start);
                std::sort(a.begin(), a.end()); std::sort(b.begin(), b.end());
                for (std::size_t i = 0; i < a.size() && i < b.size(); ++i) maxShift = std::max(maxShift, std::fabs(a[i] - b[i]));
            }
            CHECK(maxShift <= 0.06 * amt + 1e-6);
        }
    }
    // groove sozinho: a batida forte soa mais forte que a semicolcheia fraca e o timing da grade forte nao muda
    {
        gen::GenParams p; p.bars = 4; p.density = 1.0; p.groove = 1.0; p.seed = 3;
        const auto c = gen::generateComposition(p, 126);
        const auto& lead = c.tracks[2];
        double s0 = 0, s1 = 0; int n0 = 0, n1 = 0;
        for (const auto& n : lead.notes) {
            const int step = static_cast<int>(std::lround(n.start / 0.25));
            if (step % 4 == 0 && std::fabs(n.start - step * 0.25) < 1e-6) { s0 += n.velocity; ++n0; }
            if (step % 4 == 1) { s1 += n.velocity; ++n1; }
        }
        CHECK(n0 > 0 && n1 > 0);
        if (n0 && n1) CHECK(s0 / n0 > s1 / n1 + 5);
    }
    // humanize muda de fato o timing
    {
        gen::GenParams p; p.bars = 4; p.seed = 2; p.humanize = 1.0;
        gen::GenParams q = p; q.humanize = 0.0;
        CHECK(midi::toSmf(gen::generateComposition(p, 120)) != midi::toSmf(gen::generateComposition(q, 120)));
    }
    // acordes continuam juntos (mesmo timing para notas que comecam juntas)
    {
        gen::GenParams p; p.bars = 4; p.seed = 4; p.humanize = 1.0;
        const auto c = gen::generateComposition(p, 120);
        for (const auto& grp : groupByStart(c.tracks[4])) CHECK(!grp.empty());
        std::map<long, int> starts;
        for (const auto& n : c.tracks[5].notes) starts[std::lround(n.start * 10000)]++;
        for (const auto& kv : starts) CHECK(kv.second >= 2);  // pads: 2 vozes sempre juntas
    }
    CHECK(throws([] { gen::GenParams p; p.humanize = 1.5; p.validate(); }));
    CHECK(throws([] { gen::GenParams p; p.groove = -0.1; p.validate(); }));
}

// ---------- Fase 6: Mood e Complexity ----------
static void testMoodComplexity() {
    using namespace epinox;
    // neutro = nada muda (efetivos iguais) e a saida e identica
    {
        gen::GenParams p; p.variation = 0.37; p.tension = 0.41;
        const auto e = gen::effectiveParams(p);
        CHECK(e.variation == p.variation && e.tension == p.tension);
        auto q = p; q.mood = gen::Mood::Neutral; q.complexity = 0.5;
        CHECK(midi::toSmf(gen::generateComposition(p, 124)) == midi::toSmf(gen::generateComposition(q, 124)));
    }
    // efetivos sempre em 0..1 e monotonicos
    for (int m = 0; m < 3; ++m)
        for (double c = 0.0; c <= 1.0001; c += 0.1) {
            gen::GenParams p; p.mood = static_cast<gen::Mood>(m); p.complexity = std::min(c, 1.0);
            p.variation = 0.9; p.tension = 0.9;
            const auto e = gen::effectiveParams(p);
            CHECK(e.variation >= 0.0 && e.variation <= 1.0 && e.tension >= 0.0 && e.tension <= 1.0);
            auto lo = p; lo.complexity = 0.0;
            auto hi = p; hi.complexity = 1.0;
            CHECK(gen::effectiveParams(lo).variation <= gen::effectiveParams(hi).variation);
            CHECK(gen::effectiveParams(lo).tension <= gen::effectiveParams(hi).tension);
        }
    {
        gen::GenParams d, n, b; d.mood = gen::Mood::Dark; b.mood = gen::Mood::Bright;
        CHECK(gen::effectiveParams(d).tension > gen::effectiveParams(n).tension);
        CHECK(gen::effectiveParams(n).tension > gen::effectiveParams(b).tension);
    }
    // efeito audivel: acordes mais ricos no Dark que no Bright; mais notas fora da tonica com complexidade alta
    int richDark = 0, richBright = 0, offRootLow = 0, offRootHigh = 0;
    for (std::uint64_t seed = 1; seed <= 40; ++seed) {
        gen::GenParams p; p.bars = 8; p.seed = seed; p.bassFollowsHarmony = false;
        auto d = p; d.mood = gen::Mood::Dark;
        auto b = p; b.mood = gen::Mood::Bright;
        richDark += static_cast<int>(gen::generateComposition(d, 124).tracks[4].notes.size());
        richBright += static_cast<int>(gen::generateComposition(b, 124).tracks[4].notes.size());
        auto lo = p; lo.complexity = 0.0; lo.variation = 0.3;
        auto hi = p; hi.complexity = 1.0; hi.variation = 0.3;
        const auto cLo = gen::generateComposition(lo, 124);  // guarda a composicao: percorrer o temporario deixa a referencia solta
        const auto cHi = gen::generateComposition(hi, 124);
        for (const auto& n : cLo.tracks[0].notes) offRootLow += (n.pitch % 12 != p.scale.root());
        for (const auto& n : cHi.tracks[0].notes) offRootHigh += (n.pitch % 12 != p.scale.root());
    }
    CHECK(richDark > richBright);
    CHECK(offRootHigh > offRootLow);
    // determinismo e validacao
    {
        gen::GenParams p; p.mood = gen::Mood::Dark; p.complexity = 0.8; p.seed = 6; p.bars = 8;
        CHECK(midi::toSmf(gen::generateComposition(p, 124)) == midi::toSmf(gen::generateComposition(p, 124)));
    }
    CHECK(throws([] { gen::GenParams p; p.complexity = 1.2; p.validate(); }));
    // ligar/desligar Bass e Sub (painel de camadas): as demais pistas nao mudam
    {
        gen::GenParams p; p.bars = 4; p.seed = 8;
        const auto all = gen::generateComposition(p, 124);
        const auto noBass = gen::generateComposition(p, 124, true, true, true, true, false, true);
        const auto noSub = gen::generateComposition(p, 124, true, true, true, true, true, false);
        CHECK(all.tracks.size() == 6 && noBass.tracks.size() == 5 && noSub.tracks.size() == 5);
        CHECK(noBass.tracks[0].name == "Sub Bass" && noSub.tracks[1].name == "Lead");
        CHECK(noBass.tracks[0].notes.size() == all.tracks[1].notes.size());
        CHECK(noSub.tracks[0].notes.size() == all.tracks[0].notes.size());
        CHECK(noSub.tracks[1].notes.size() == all.tracks[2].notes.size());
    }
    // Randomize: mood escolhe escala do clima quando a vertente tem; sem pausas nem nada de novo
    for (int seed = 1; seed <= 200; ++seed) {
        Rng rng(seed);
        gen::GenParams base; base.mood = gen::Mood::Dark;
        const auto r = gen::randomizeParams(base, gen::Genre::Techno, rng);  // Techno: Phrygian e HarmonicMinor sao escuras
        CHECK(r.scale.id() == theory::ScaleId::Phrygian || r.scale.id() == theory::ScaleId::HarmonicMinor);
        Rng rng2(seed);
        gen::GenParams bb; bb.mood = gen::Mood::Bright;
        const auto r2 = gen::randomizeParams(bb, gen::Genre::Minimal, rng2);  // Minimal nao tem escala clara: usa todas
        CHECK(r2.scale.id() == theory::ScaleId::Minor || r2.scale.id() == theory::ScaleId::Phrygian);
        CHECK(r.mood == gen::Mood::Dark && r.complexity == base.complexity);
    }
}

// ---------- Fase 6: Smart Variation e Pattern Evolution ----------
static void testVariationEvolution() {
    using namespace epinox;
    // Smart Variation: mesmos acordes, padroes novos
    int differentLead = 0, differentProg = 0;
    for (std::uint64_t seed = 1; seed <= 30; ++seed) {
        gen::GenParams p; p.bars = 8; p.seed = seed; p.genre = gen::Genre::MelodicTechno; p.bassFollowsHarmony = true;
        const auto prog0 = harmony::progression(p);
        const auto v1 = gen::smartVariation(p, 1);
        const auto v2 = gen::smartVariation(p, 2);
        CHECK(v1.lockHarmony && v1.harmonySeed == p.seed);
        CHECK(harmony::progression(v1) == prog0);  // acordes preservados
        CHECK(harmony::progression(v2) == prog0);
        CHECK(v1.scale.root() == p.scale.root() && v1.scale.id() == p.scale.id() && v1.genre == p.genre);
        CHECK(v1.density == p.density && v1.bars == p.bars);
        CHECK(midi::toSmf(gen::generateComposition(gen::smartVariation(p, 1), 124)) ==
              midi::toSmf(gen::generateComposition(v1, 124)));  // determinismo
        // variacao de uma variacao continua com a mesma harmonia
        CHECK(harmony::progression(gen::smartVariation(v1, 3)) == prog0);
        const auto c0 = gen::generateComposition(p, 124);
        const auto c1 = gen::generateComposition(v1, 124);
        if (midi::toSmf(c0) != midi::toSmf(c1)) ++differentLead;
        // fundamentais do baixo por compasso iguais (variation 0 => so a fundamental)
        auto q = p; q.variation = 0.0;
        const auto progQ = harmony::progression(q);  // a progressao tambem depende de variation
        const auto q1 = gen::smartVariation(q, 1);
        CHECK(harmony::progression(q1) == progQ);
        const auto b0 = gen::generateComposition(q, 124), b1 = gen::generateComposition(q1, 124);
        for (const auto* c : {&b0, &b1})
            for (const auto& n : c->tracks[0].notes) {
                const int bar = static_cast<int>(n.start / q.beatsPerBar + 1e-9);
                const int rootPc = ((q.scale.degreeToPitch(progQ[bar % progQ.size()], q.scale.rootMidi(4)) % 12) + 12) % 12;
                CHECK(n.pitch % 12 == rootPc);
            }
        auto r = p; r.seed = seed + 1000;
        if (harmony::progression(r) != prog0) ++differentProg;
    }
    CHECK(differentLead >= 25);  // a variacao realmente muda a composicao
    CHECK(differentProg > 0);    // sem travar, outra seed troca a progressao

    // Pattern Evolution
    for (std::uint64_t seed = 1; seed <= 12; ++seed) {
        gen::GenParams base; base.bars = 8; base.seed = seed; base.density = 0.7;
        base.genre = static_cast<gen::Genre>(seed % gen::kGenreCount); base.arrange = (seed % 3 == 0);
        const auto ref = gen::generateComposition(base, 126);
        auto z = base; z.evolve = 0.0;
        CHECK(midi::toSmf(gen::generateComposition(z, 126)) == midi::toSmf(ref));
        auto p = base; p.evolve = 1.0;
        const auto c = gen::generateComposition(p, 126);
        CHECK(midi::toSmf(c) == midi::toSmf(gen::generateComposition(p, 126)));
        CHECK(c.tracks.size() == ref.tracks.size());
        for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
            const auto& t = c.tracks[ti]; const auto& r = ref.tracks[ti];
            CHECK(t.notes.size() == r.notes.size());
            double vFirst = 0, vLast = 0; int nFirst = 0, nLast = 0;
            for (std::size_t i = 0; i < t.notes.size(); ++i) {
                CHECK(t.notes[i].start == r.notes[i].start && t.notes[i].length == r.notes[i].length);  // ritmo intacto
                const int d = t.notes[i].pitch - r.notes[i].pitch;
                CHECK(d == 0 || d == 12);                      // so sobe oitava
                CHECK(t.notes[i].velocity >= 1 && t.notes[i].velocity <= 127);
                if (d == 12) CHECK(t.name == "Lead" || t.name == "Arp");
                const int bar = static_cast<int>(t.notes[i].start / p.beatsPerBar + 1e-9);
                if (bar % 4 == 0) { vFirst += t.notes[i].velocity - r.notes[i].velocity; ++nFirst; }
                if (bar % 4 == 3) { vLast += t.notes[i].velocity - r.notes[i].velocity; ++nLast; }
            }
            if (nFirst) CHECK(vFirst == 0.0);                  // inicio da frase: sem acrescimo
            if (nLast) CHECK(vLast / nLast >= 10.0);           // fim da frase: crescendo (ate +18, limitado a 127)
        }
    }
    // evolucao com viradas de fato acontece (Lead/Arp) e esta limitada ao ultimo compasso/ultima batida da frase
    {
        int lifts = 0;
        for (std::uint64_t seed = 1; seed <= 20; ++seed) {
            gen::GenParams p; p.bars = 8; p.seed = seed; p.density = 0.9;
            auto q = p; q.evolve = 1.0;
            const auto a = gen::generateComposition(p, 124), b = gen::generateComposition(q, 124);
            for (std::size_t ti = 2; ti <= 3; ++ti)
                for (std::size_t i = 0; i < a.tracks[ti].notes.size(); ++i)
                    if (a.tracks[ti].notes[i].pitch != b.tracks[ti].notes[i].pitch) {
                        ++lifts;
                        const double inBar = std::fmod(a.tracks[ti].notes[i].start, p.beatsPerBar);
                        const int bar = static_cast<int>(a.tracks[ti].notes[i].start / p.beatsPerBar + 1e-9);
                        CHECK(bar % 4 == 3 && inBar >= p.beatsPerBar - 1.0 - 1e-9);
                    }
        }
        CHECK(lifts > 0);
    }
    CHECK(throws([] { gen::GenParams p; p.evolve = 2.0; p.validate(); }));
}

// ---------- Fase 7: teste de estresse (combinacoes aleatorias de todos os parametros) ----------
static void testFuzz() {
    using namespace epinox;
    Rng rng(20261207);
    auto u = [&] { return rng.uniform(); };
    for (int it = 0; it < 2500; ++it) {
        gen::GenParams p;
        p.genre = static_cast<gen::Genre>(rng.range(0, gen::kGenreCount - 1));
        p.scale = theory::Scale(rng.range(0, 11), rng.range(0, theory::ScaleId::MinorPentatonic));
        p.bars = rng.range(1, 64);
        p.beatsPerBar = rng.chance(0.7) ? 4 : rng.range(1, 16);
        p.density = u(); p.variation = u(); p.swing = u(); p.tension = u(); p.breath = u();
        p.complexity = u(); p.groove = u(); p.humanize = u(); p.evolve = u();
        p.mood = static_cast<gen::Mood>(rng.range(0, 2));
        p.bassFollowsHarmony = rng.chance(0.5); p.arrange = rng.chance(0.5); p.leadSequenced = rng.chance(0.5);
        p.lockHarmony = rng.chance(0.3); p.harmonySeed = static_cast<std::uint64_t>(rng.range(0, 9999));
        p.octave = rng.range(0, 6); p.leadOctave = rng.range(1, 6); p.arpOctave = rng.range(1, 6);
        p.arpOctaves = rng.range(1, 3);
        p.arpDirection = static_cast<gen::ArpDirection>(rng.range(0, 3));
        p.seed = static_cast<std::uint64_t>(rng.range(0, 9999));
        const bool wl = rng.chance(0.8), wa = rng.chance(0.8), wc = rng.chance(0.8), wp = rng.chance(0.8),
                   wb = rng.chance(0.9), ws = rng.chance(0.9), wd = rng.chance(0.5);

        midi::Composition c;
        bool threw = false;
        try { c = gen::generateComposition(p, 60.0 + 120.0 * u(), wl, wa, wc, wp, wb, ws, wd); } catch (...) { threw = true; }
        CHECK(!threw);
        if (threw) continue;
        const double loop = static_cast<double>(p.bars) * p.beatsPerBar;
        std::size_t total = 0;
        for (const auto& t : c.tracks) {
            total += t.notes.size();
            for (std::size_t i = 0; i < t.notes.size(); ++i) {
                const auto& n = t.notes[i];
                CHECK(n.pitch >= 0 && n.pitch <= 127);
                CHECK(n.velocity >= 1 && n.velocity <= 127);
                CHECK(n.length > 0.0 && n.start >= 0.0);
                CHECK(n.start + n.length <= loop + 1e-6);
                CHECK(n.channel >= 0 && n.channel <= 9);
                if (i + 1 < t.notes.size()) CHECK(t.notes[i].start <= t.notes[i + 1].start + 1e-9);  // ordenadas
                if (i + 1 < t.notes.size() && (t.name == "Bass" || t.name == "Sub Bass" || t.name == "Lead" || t.name == "Arp"))
                    CHECK(n.start + n.length <= t.notes[i + 1].start + 1e-9);  // monofonia
            }
        }
        // pistas ativas nao vazias quando nao ha arranjo (Pads e Chords sempre tocam, Bass sempre tem notas)
        if (!p.arrange) {
            for (const auto& t : c.tracks) CHECK(!t.notes.empty());
        }
        if (it % 25 == 0) {  // exporta SMF e confere contagem de eventos
            const auto info = parseSmf(midi::toSmf(c));
            CHECK(info.ok);
            CHECK(static_cast<std::size_t>(info.noteOns) == total && static_cast<std::size_t>(info.noteOffs) == total);
            CHECK(info.tracks == static_cast<int>(c.tracks.size()) + 1);
        }
        // determinismo
        if (it % 50 == 0) {
            const auto c2 = gen::generateComposition(p, c.bpm, wl, wa, wc, wp, wb, ws, wd);
            CHECK(midi::toSmf(c) == midi::toSmf(c2));
        }
    }
}

// ---------- Fase 7: agendamento da reproducao (loop, blocos, notas presas) ----------
struct EmittedEvent {
    double beat; bool on; int ch, pitch;
    bool operator==(const EmittedEvent& o) const { return std::fabs(beat - o.beat) < 1e-9 && on == o.on && ch == o.ch && pitch == o.pitch; }
};

static std::vector<EmittedEvent> playThrough(const midi::Composition& c, double loop, double endBeat, Rng& rng, double maxBlock,
                                             playback::Sounding* finalState = nullptr) {
    std::vector<EmittedEvent> out;
    playback::Sounding sounding{};
    std::vector<playback::Event> ev;
    double p0 = 0.0;
    while (p0 < endBeat) {
        const double len = std::min(endBeat - p0, std::max(0.001, rng.uniform() * maxBlock));
        playback::collect(c, loop, p0, p0 + len, ev);
        playback::resolve(ev, sounding, [&](const playback::Event& e) { out.push_back({e.beat, e.isOn, e.channel, e.pitch}); });
        p0 += len;
    }
    if (finalState) *finalState = sounding;
    return out;
}

static void testPlayback() {
    using namespace epinox;
    Rng rng(777);
    for (int it = 0; it < 60; ++it) {
        gen::GenParams p;
        p.genre = static_cast<gen::Genre>(rng.range(0, gen::kGenreCount - 1));
        p.bars = rng.chance(0.5) ? 4 : rng.range(1, 8);
        p.seed = static_cast<std::uint64_t>(rng.range(0, 9999));
        p.density = rng.uniform(); p.humanize = rng.chance(0.5) ? 1.0 : 0.0; p.groove = rng.chance(0.5) ? 1.0 : 0.0;
        p.arrange = rng.chance(0.3);
        const auto c = gen::generateComposition(p, 124);
        const double loop = static_cast<double>(p.bars) * p.beatsPerBar;
        const double end = loop * 3 + 1e-6;  // tres voltas, parando logo apos a emenda do loop
        Rng r1(1), r2(2), r3(3);
        playback::Sounding fin{};
        const auto whole = playThrough(c, loop, end, r1, 1e9, &fin);  // um bloco gigante (render)
        const auto small = playThrough(c, loop, end, r2, 0.02);     // blocos minusculos
        const auto mid = playThrough(c, loop, end, r3, 1.7);        // blocos tipicos
        CHECK(whole == small);                                      // independe do tamanho do bloco
        CHECK(whole == mid);
        // por (canal, altura): on e off se alternam, sempre comecando por on
        std::map<std::pair<int, int>, bool> state;
        for (const auto& e : whole) {
            auto& st = state[{e.ch, e.pitch}];
            CHECK(st != e.on);
            st = e.on;
        }
        // no fim so soam as notas que acabaram de comecar na emenda (start ~ 0); nada preso das voltas anteriores
        playback::Sounding expected{};
        for (const auto& t : c.tracks) for (const auto& n : t.notes) if (n.start <= 1e-6) expected[n.channel][n.pitch] = true;
        for (int ch = 0; ch < 16; ++ch) for (int pc = 0; pc < 128; ++pc) CHECK(fin[ch][pc] == expected[ch][pc]);
        std::size_t ons = 0, offs = 0;
        for (const auto& e : whole) (e.on ? ons : offs)++;
        CHECK(ons >= offs && ons > 0);
        // cada nota toca uma vez por volta
        std::size_t perLoop = 0;
        for (const auto& t : c.tracks) perLoop += t.notes.size();
        CHECK(ons >= perLoop * 3);  // pelo menos 3 voltas completas (a quarta so comeca)
    }
    // a emenda do loop: ultima nota termina no fim e tem a mesma altura da primeira => off e on no mesmo instante, on vence
    {
        midi::Composition c; c.bpm = 120; c.beatsPerBar = 4;
        midi::Track t; t.name = "Bass";
        t.notes.push_back({36, 0.0, 1.0, 100, 0});
        t.notes.push_back({40, 1.0, 1.0, 100, 0});
        t.notes.push_back({36, 3.0, 1.0, 100, 0});  // termina em 4.0 = fim do loop
        c.tracks.push_back(t);
        Rng r(5);
        const auto ev = playThrough(c, 4.0, 8.0 + 1e-6, r, 0.3);
        // no beat 4.0: off do 36 e depois on do 36
        int idxOff = -1, idxOn = -1;
        for (std::size_t i = 0; i < ev.size(); ++i)
            if (std::fabs(ev[i].beat - 4.0) < 1e-9 && ev[i].pitch == 36) (ev[i].on ? idxOn : idxOff) = static_cast<int>(i);
        CHECK(idxOff >= 0 && idxOn >= 0 && idxOff < idxOn);
    }
    // nota curtissima cujo on e off caem no mesmo bloco: nao fica presa
    {
        midi::Composition c; c.bpm = 120; c.beatsPerBar = 4;
        midi::Track t; t.name = "Lead";
        t.notes.push_back({60, 1.0, 0.001, 100, 2});
        c.tracks.push_back(t);
        Rng r(6);
        playback::Sounding fin{};
        const auto ev = playThrough(c, 4.0, 4.0, r, 1e9, &fin);
        CHECK(ev.size() == 2 && ev[0].on && !ev[1].on);
        CHECK(!fin[2][60]);
    }
    // pre-roll (ppq negativo) e bloco vazio nao geram nada
    {
        midi::Composition c; midi::Track t; t.notes.push_back({60, 0.0, 1.0, 100, 0}); c.tracks.push_back(t);
        std::vector<playback::Event> ev;
        playback::collect(c, 4.0, -2.0, -0.5, ev); CHECK(ev.empty());
        playback::collect(c, 4.0, 1.0, 1.0, ev); CHECK(ev.empty());
        playback::collect(c, 0.0, 0.0, 1.0, ev); CHECK(ev.empty());
    }
}

// ---------- Percussao ----------
static void testDrums() {
    using namespace epinox;
    // desligada por padrao: composicao continua com 6 pistas
    { gen::GenParams p; CHECK(gen::generateComposition(p, 124).tracks.size() == 6); }
    for (int gi = 0; gi < gen::kGenreCount; ++gi)
        for (std::uint64_t seed = 1; seed <= 8; ++seed) {
            gen::GenParams p; p.genre = static_cast<gen::Genre>(gi); p.bars = 8; p.seed = seed; p.density = (seed % 2) ? 0.9 : 0.3;
            const auto c = gen::generateComposition(p, 124, true, true, true, true, true, true, true);
            CHECK(c.tracks.size() == 7 && c.tracks.back().name == "Drums");
            const auto& d = c.tracks.back();
            CHECK(midi::toSmf(c) == midi::toSmf(gen::generateComposition(p, 124, true, true, true, true, true, true, true)));
            CHECK(parseSmf(midi::toSmf(c)).tracks == 8);
            int kicks = 0, claps = 0, snares = 0, congas = 0, rims = 0, open = 0;
            std::map<int, std::vector<std::pair<double, double>>> byPitch;
            for (const auto& n : d.notes) {
                CHECK(n.channel == 9);  // canal MIDI 10 (GM drums), valor literal de proposito
                const int pt = n.pitch;
                CHECK(pt == 36 || pt == 37 || pt == 38 || pt == 39 || pt == 42 || pt == 46 || pt == 70 || pt == 63 || pt == 64);
                if (pt == 36) { ++kicks; CHECK(std::fabs(n.start - std::floor(n.start)) < 1e-9); }  // bumbo sempre na batida
                if (pt == 39) ++claps;
                if (pt == 38) ++snares;
                if (pt == 63 || pt == 64) ++congas;
                if (pt == 37) ++rims;
                if (pt == 46) { ++open; CHECK(std::fabs(std::fmod(n.start, 1.0) - 0.5) < 1e-9); }   // hat aberto no contratempo (sem swing 8ths)
                byPitch[pt].push_back({n.start, n.length});
            }
            CHECK(kicks == p.bars * p.beatsPerBar);       // quatro no chao: um por batida
            CHECK(open == p.bars * p.beatsPerBar);
            const bool tribalLike = p.genre == gen::Genre::Tribal || p.genre == gen::Genre::AfroHouse;
            if (tribalLike) {  // sem backbeat: clap/snare so aparecem nas viradas (ultima batida do compasso 4 da frase)
                CHECK(congas > 0);
                for (const auto& n : d.notes)
                    if (n.pitch == 39 || n.pitch == 38) {
                        const int bar = static_cast<int>(n.start / p.beatsPerBar + 1e-9);
                        CHECK(bar % 4 == 3 && n.start - bar * p.beatsPerBar >= p.beatsPerBar - 1.0 - 1e-9);
                    }
            }
            else if (p.genre == gen::Genre::Trance) { CHECK(claps == 0); CHECK(snares >= p.bars * 2); }
            else { CHECK(snares == 0); CHECK(claps >= p.bars * 2); }
            if (!tribalLike) CHECK(congas == 0);
            if (!tribalLike && p.density <= 0.55) CHECK(rims == 0);
            if (!tribalLike && p.density > 0.55) CHECK(rims > 0);
            // mesma altura nunca se sobrepoe
            for (auto& kv : byPitch) {
                auto v = kv.second; std::sort(v.begin(), v.end());
                for (std::size_t i = 0; i + 1 < v.size(); ++i) CHECK(v[i].first + v[i].second <= v[i + 1].first + 1e-9);
            }
        }
    // a seed muda os hats fantasma; sem hats extras com density 0
    {
        gen::GenParams a, b; a.seed = 1; b.seed = 2; a.density = b.density = 0.8; a.bars = b.bars = 8;
        CHECK(midi::toSmf(gen::generateComposition(a, 124, false, false, false, false, false, false, true)) !=
              midi::toSmf(gen::generateComposition(b, 124, false, false, false, false, false, false, true)));
        a.density = 0.0; a.variation = 0.0;
        const auto d0 = gen::generateDrums(a);
        for (const auto& n : d0.notes) CHECK(n.pitch != 42 && n.pitch != 70);
    }
    // arranjo: a percussao sai no Breakdown e fica nos Drops
    {
        gen::GenParams p; p.bars = 32; p.arrange = true; p.seed = 4;
        const auto c = gen::generateComposition(p, 124, true, true, true, true, true, true, true);
        const auto secs = gen::makeArrangement(32);
        const auto& d = c.tracks.back();
        for (const auto& sc : secs) {
            int cnt = 0;
            for (const auto& n : d.notes) { const int bar = static_cast<int>(n.start / 4 + 1e-9); if (bar >= sc.startBar && bar < sc.startBar + sc.bars) ++cnt; }
            if (std::string(sc.name) == "Breakdown") CHECK(cnt == 0);
            if (std::string(sc.name).rfind("Drop", 0) == 0) CHECK(cnt > 0);
        }
    }
    // groove/humanize/evolution nao criam nem removem notas da percussao
    {
        gen::GenParams p; p.bars = 8; p.seed = 3;
        auto q = p; q.groove = 1.0; q.humanize = 1.0; q.evolve = 1.0;
        const auto a = gen::generateComposition(p, 124, false, false, false, false, false, false, true);
        const auto b = gen::generateComposition(q, 124, false, false, false, false, false, false, true);
        CHECK(a.tracks[0].notes.size() == b.tracks[0].notes.size());
    }
}

// ---------- Presets de fabrica ----------
static void testPresets() {
    using namespace epinox;
    const auto& table = gen::factoryPresets();
    CHECK(table.size() == 131);
    {  // todas as vertentes tem presets (pelo menos 3 cada)
        int perGenre[gen::kGenreCount] = {};
        for (const auto& f : table) ++perGenre[static_cast<int>(f.genre)];
        for (int c : perGenre) CHECK(c >= 10);  // v1.0.1: pelo menos 10 por vertente
    }
    for (std::size_t i = 0; i < table.size(); ++i)  // v1.0.1: nenhum preset e copia de outro
        for (std::size_t j = 0; j < i; ++j) {
            const auto &a = table[i], &b = table[j];
            CHECK(!(a.genre == b.genre && a.key == b.key && a.scaleId == b.scaleId && a.bars == b.bars &&
                    a.bpm == b.bpm && a.density == b.density && a.variation == b.variation && a.mood == b.mood));
        }
    std::set<std::string> names;
    bool anyNoDrums = false, anyDrums = false;
    for (std::size_t i = 0; i < table.size(); ++i) {
        const auto& f = table[i];
        CHECK(names.insert(f.name).second);  // nomes unicos
        CHECK(f.key >= 0 && f.key <= 11);
        CHECK(f.scaleId >= 0 && f.scaleId <= theory::ScaleId::MinorPentatonic);
        CHECK(f.bars == 1 || f.bars == 2 || f.bars == 4 || f.bars == 8 || f.bars == 16 || f.bars == 32 || f.bars == 64);
        const auto& pr = gen::genreProfile(f.genre);
        CHECK(f.bpm >= pr.bpmMin - 2 && f.bpm <= pr.bpmMax + 4);  // BPM coerente com a vertente
        (f.drums ? anyDrums : anyNoDrums) = true;
        for (double v : {f.density, f.variation, f.swing, f.tension, f.complexity, f.groove, f.humanize, f.evolve})
            CHECK(v >= 0.0 && v <= 1.0);
        gen::GenParams base; base.seed = 321; base.octave = 3; base.breath = 0.0;
        const auto p = gen::applyFactoryPreset(base, static_cast<int>(i));
        p.validate();
        CHECK(p.seed == 321 && p.octave == 3);  // seed e oitavas do usuario preservadas
        CHECK(p.genre == f.genre && p.bars == f.bars && p.scale.root() == f.key && p.scale.id() == f.scaleId);
        CHECK(p.arrange == f.arrange && p.mood == f.mood && p.complexity == f.complexity && p.evolve == f.evolve);
        CHECK(p.density == f.density && p.variation == f.variation && p.swing == f.swing && p.tension == f.tension);
        CHECK(p.groove == f.groove && p.humanize == f.humanize && !p.lockHarmony);
        const auto c = gen::generateComposition(p, f.bpm, true, true, true, true, true, true, f.drums);
        CHECK(c.tracks.size() == (f.drums ? 7u : 6u));
        for (const auto& t : c.tracks) CHECK(!t.notes.empty() || p.arrange);
        CHECK(midi::toSmf(c) == midi::toSmf(gen::generateComposition(p, f.bpm, true, true, true, true, true, true, f.drums)));
    }
    CHECK(anyDrums && anyNoDrums);
    {  // nenhum preset gera a mesma composicao que outro (mesma seed de base)
        std::set<std::vector<std::uint8_t>> seen;
        for (std::size_t i = 0; i < table.size(); ++i) {
            gen::GenParams base; base.seed = 7;
            const auto p = gen::applyFactoryPreset(base, static_cast<int>(i));
            CHECK(seen.insert(midi::toSmf(gen::generateComposition(p, table[i].bpm, true, true, true, true, true, true, table[i].drums))).second);
        }
    }
    // indices fora da faixa sao limitados
    CHECK(std::string(gen::factoryPreset(-5).name) == table.front().name);
    CHECK(std::string(gen::factoryPreset(999).name) == table.back().name);
}

// v0.18.0: geracao em lote (N leads de uma vez, cada um com seed e variacao diferentes)
static std::vector<std::pair<int, double>> noteKey(const midi::Track& t) {
    std::vector<std::pair<int, double>> k;
    for (const auto& n : t.notes) k.emplace_back(n.pitch, n.start);
    return k;
}

static void testBatch() {
    const std::map<std::string, std::string> kTracks = {{"Lead", "Lead"}, {"Arp", "Arp"}, {"Chords", "Chords"},
                                                         {"Pads", "Pads"}, {"Bass", "Bass"}, {"Sub Bass", "Sub Bass"}, {"Drums", "Drums"}};
    for (int gi = 0; gi < gen::kGenreCount; ++gi) {
        auto base = withGenre(static_cast<gen::Genre>(gi), 0.6, 0.3);
        base.bars = 8;
        base.breath = 0.0;
        base.leadSequenced = true;
        const int N = 20;
        for (bool keep : {true, false}) {
            std::set<std::uint64_t> seeds;
            std::set<double> vars;
            std::set<std::vector<std::pair<int, double>>> leads;
            std::set<std::vector<std::pair<int, double>>> chordsBar0, chordsFull;
            for (int i = 0; i < N; ++i) {
                const auto bp = gen::batchParams(base, i, keep);
                seeds.insert(bp.seed);
                vars.insert(bp.variation);
                CHECK(bp.variation >= 0.1 - 1e-12 && bp.variation <= 0.9 + 1e-12);
                CHECK(bp.seed < 10000u);
                CHECK(bp.lockHarmony == (keep || base.lockHarmony));
                // so seed, variacao e travamento mudam: o resto da configuracao fica como o usuario deixou
                CHECK(bp.density == base.density && bp.swing == base.swing && bp.breath == base.breath && bp.bars == base.bars &&
                      bp.genre == base.genre && bp.scale.root() == base.scale.root() && bp.tension == base.tension);
                const auto c = gen::batchComposition(base, i, keep, 128.0, {}, "Lead");
                CHECK(c.tracks.size() == 1u && c.tracks[0].name == "Lead" && !c.tracks[0].notes.empty());
                leads.insert(noteKey(c.tracks[0]));
                // o lote nao insere pausas: breath = 0 => grade continua
                const auto& ns = c.tracks[0].notes;
                for (std::size_t k = 2; k < ns.size(); ++k)
                    CHECK(std::abs((ns[k].start - ns[k - 1].start) - (ns[1].start - ns[0].start)) < 1e-9);
                const auto ch = gen::batchComposition(base, i, keep, 128.0, {}, "Chords");
                std::vector<std::pair<int, double>> first;
                for (const auto& n : ch.tracks[0].notes) if (n.start < 3.9) first.emplace_back(n.pitch, 0.0);
                std::sort(first.begin(), first.end());
                chordsBar0.insert(first);
                chordsFull.insert(noteKey(ch.tracks[0]));
            }
            CHECK(seeds.size() == static_cast<std::size_t>(N));   // nenhuma seed repetida
            CHECK(vars.size() == static_cast<std::size_t>(N));    // nenhuma variacao repetida
            CHECK(leads.size() == static_cast<std::size_t>(N));   // 20 leads, nenhum igual a outro
            if (keep) CHECK(chordsBar0.size() == 1u);             // mesmos acordes no primeiro compasso
            else CHECK(chordsFull.size() > 1u);                   // sem travar, a progressao (faixa inteira) tambem varia
        }
        // determinismo: mesmo indice, mesma saida (byte a byte no SMF)
        const auto a = gen::batchComposition(base, 7, true, 128.0), b = gen::batchComposition(base, 7, true, 128.0);
        CHECK(midi::toSmf(a) == midi::toSmf(b));
        CHECK(midi::toSmf(a) != midi::toSmf(gen::batchComposition(base, 8, true, 128.0)));
        // cada pista sozinha: devolve so ela, mesmo com a camada desligada na mascara
        gen::LayerMask off{false, false, false, false, false, false, false};
        for (const auto& kv : kTracks) {
            const auto c = gen::batchComposition(base, 3, true, 128.0, off, kv.first);
            CHECK(c.tracks.size() == 1u && c.tracks[0].name == kv.second && !c.tracks[0].notes.empty());
        }
        // composicao completa respeita a mascara
        gen::LayerMask m;  // padrao: sem percussao
        const auto full = gen::batchComposition(base, 0, true, 128.0, m);
        CHECK(full.tracks.size() == 6u);
        m.lead = false;
        for (const auto& t : gen::batchComposition(base, 0, true, 128.0, m).tracks) CHECK(t.name != "Lead");
        // indice negativo = indice 0
        CHECK(gen::batchParams(base, -5, true).seed == gen::batchParams(base, 0, true).seed);
    }
}

int main() {
    testRng();
    testPitchClassSet();
    testScales();
    testRhythm();
    testMotif();
    testMidiFile();
    testGenerators();
    testHarmony();
    testLead();
    testArp();
    testComposition();
    testGenres();
    testNoRests();
    testChordsAndPads();
    testFullComposition();
    testGrooveHumanize();
    testMoodComplexity();
    testVariationEvolution();
    testFuzz();
    testPlayback();
    testDrums();
    testPresets();
    testBatch();
    std::printf("%d verificacoes, %d falhas\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
