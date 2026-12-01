// Testes do core EPINOX (sem JUCE, sem framework externo).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "epinox/Composition.h"
#include "epinox/Generators.h"
#include "epinox/Harmony.h"
#include "epinox/Midi.h"
#include "epinox/MidiFile.h"
#include "epinox/Motif.h"
#include "epinox/PitchClassSet.h"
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
    CHECK(full.tracks.size() == 4);
    CHECK(full.tracks[0].name == "Bass" && full.tracks[1].name == "Sub Bass" && full.tracks[2].name == "Lead" && full.tracks[3].name == "Arp");
    CHECK(gen::generateComposition(p, 130.0, false, false).tracks.size() == 2);
    CHECK(gen::generateComposition(p, 130.0, true, false).tracks.size() == 3);
    std::size_t notes = 0;
    for (const auto& t : full.tracks) notes += t.notes.size();
    const auto info = parseSmf(midi::toSmf(full));
    CHECK(info.ok && info.tracks == 5 && info.noteOns == static_cast<int>(notes));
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
    std::printf("%d verificacoes, %d falhas\n", g_checks, g_fail);
    return g_fail == 0 ? 0 : 1;
}
