// epinox_gen: gera Bass, Sub Bass, Lead, Arp, Chords e Pads e grava um .mid. Util para testar o core sem DAW.
// Opcoes extras: --arp-dir up|down|updown|random  --arp-octaves 1..3  --lead 0|1  --arp 0|1  --chords 0|1  --pads 0|1  --drums 0|1 (percussao, canal 10)  --tension 0..1
// Vertentes: --genre "Techno|Melodic Techno|Progressive House|House|Deep House|Tribal|Afro House|Minimal|Trance"
//   --breath 0..1 (pausas; 0 = nenhuma)  --lead-seq 0|1 (lead sequenciado)  --preset 0..100 (presets de fabrica)  --evolve 0..1  --variant N (variacao inteligente: mesmos acordes, padroes novos)  --mood dark|neutral|bright  --complexity 0..1  --groove 0..1  --humanize 0..1  --follow 0|1 (baixo segue os acordes)  --arrange 0|1 (secoes)  --random 1 (sorteia tudo dentro da vertente)
// Exemplo: epinox_gen --key F --scale "Minor" --bpm 132 --bars 8 --density 0.6 --seed 7 --out bass.mid
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>

#include "epinox/Composition.h"
#include "epinox/MidiFile.h"
#include "epinox/Presets.h"
#include "epinox/Randomize.h"

using namespace epinox;

static int keyFromName(const std::string& s) {
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    for (int i = 0; i < 12; ++i)
        if (s == names[i]) return i;
    static const char* flats[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
    for (int i = 0; i < 12; ++i)
        if (s == flats[i]) return i;
    throw std::invalid_argument("tonalidade desconhecida: " + s);
}

int main(int argc, char** argv) {
    try {
        gen::GenParams p;
        std::string key = "C", scale = "Minor", out = "epinox.mid";
        double bpm = 128.0;
        int variantIndex = 0, presetIndex = -1; bool bpmGiven = false; bool followGiven = false, withLead = true, withArp = true, withChords = true, withPads = true, withDrums = false, randomize = false, leadSeqGiven = false;
        std::string genreName;
        for (int i = 1; i + 1 < argc; i += 2) {
            const std::string k = argv[i], v = argv[i + 1];
            if (k == "--key") key = v;
            else if (k == "--scale") scale = v;
            else if (k == "--bpm") { bpm = std::atof(v.c_str()); bpmGiven = true; }
            else if (k == "--preset") presetIndex = std::atoi(v.c_str());
            else if (k == "--bars") p.bars = std::atoi(v.c_str());
            else if (k == "--density") p.density = std::atof(v.c_str());
            else if (k == "--variation") p.variation = std::atof(v.c_str());
            else if (k == "--swing") p.swing = std::atof(v.c_str());
            else if (k == "--octave") p.octave = std::atoi(v.c_str());
            else if (k == "--seed") p.seed = std::strtoull(v.c_str(), nullptr, 10);
            else if (k == "--arp-octaves") p.arpOctaves = std::atoi(v.c_str());
            else if (k == "--arp-dir") {
                if (v == "up") p.arpDirection = gen::ArpDirection::Up;
                else if (v == "down") p.arpDirection = gen::ArpDirection::Down;
                else if (v == "updown") p.arpDirection = gen::ArpDirection::UpDown;
                else if (v == "random") p.arpDirection = gen::ArpDirection::Random;
                else throw std::invalid_argument("--arp-dir: up|down|updown|random");
            }
            else if (k == "--genre") genreName = v;
            else if (k == "--mood") {
                if (v == "dark") p.mood = gen::Mood::Dark;
                else if (v == "neutral") p.mood = gen::Mood::Neutral;
                else if (v == "bright") p.mood = gen::Mood::Bright;
                else throw std::invalid_argument("--mood: dark|neutral|bright");
            }
            else if (k == "--complexity") p.complexity = std::atof(v.c_str());
            else if (k == "--evolve") p.evolve = std::atof(v.c_str());
            else if (k == "--variant") variantIndex = std::atoi(v.c_str());
            else if (k == "--groove") p.groove = std::atof(v.c_str());
            else if (k == "--humanize") p.humanize = std::atof(v.c_str());
            else if (k == "--breath") p.breath = std::atof(v.c_str());
            else if (k == "--follow") { p.bassFollowsHarmony = v != "0"; followGiven = true; }
            else if (k == "--arrange") p.arrange = v != "0";
            else if (k == "--lead-seq") { p.leadSequenced = v != "0"; leadSeqGiven = true; }
            else if (k == "--random") randomize = v != "0";
            else if (k == "--tension") p.tension = std::atof(v.c_str());
            else if (k == "--chords") withChords = v != "0";
            else if (k == "--pads") withPads = v != "0";
            else if (k == "--drums") withDrums = v != "0";
            else if (k == "--lead") withLead = v != "0";
            else if (k == "--arp") withArp = v != "0";
            else if (k == "--out") out = v;
            else throw std::invalid_argument("opcao desconhecida: " + k);
        }
        const int id = theory::ScaleLibrary::instance().find(scale);
        if (id < 0) throw std::invalid_argument("escala desconhecida: " + scale);
        p.scale = theory::Scale(keyFromName(key), id);
        if (!genreName.empty()) {
            int gi = -1;
            for (int g = 0; g < gen::kGenreCount; ++g)
                if (genreName == gen::genreProfile(static_cast<gen::Genre>(g)).name) gi = g;
            if (gi < 0) throw std::invalid_argument("vertente desconhecida: " + genreName);
            p.genre = static_cast<gen::Genre>(gi);
            if (!leadSeqGiven) p.leadSequenced = gen::genreProfile(p.genre).leadSequenced;
            if (!followGiven) p.bassFollowsHarmony = gen::genreProfile(p.genre).bassFollowsHarmony;
        }
        if (randomize) {
            const auto seedIn = p.seed;
            Rng rng(seedIn);
            const auto bars = p.bars; const auto breath = p.breath; const auto groove = p.groove; const auto mood = p.mood; const auto complexity = p.complexity; const auto humanize = p.humanize;
            p = gen::randomizeParams(p, p.genre, rng);
            p.bars = bars; p.breath = breath; p.groove = groove; p.humanize = humanize; p.mood = mood; p.complexity = complexity;
            std::printf("random: %s %s, density %.2f, variation %.2f, swing %.2f, seed %llu\n", genreName.empty() ? "Techno" : genreName.c_str(),
                        p.scale.def().name.c_str(), p.density, p.variation, p.swing, static_cast<unsigned long long>(p.seed));
        }
        if (presetIndex >= 0) {  // preset de fabrica: sobrepoe as opcoes musicais; --bpm explicito vence
            const auto& f = gen::factoryPreset(presetIndex);
            p = gen::applyFactoryPreset(p, presetIndex);
            withDrums = f.drums;
            if (!bpmGiven) bpm = f.bpm;
            std::printf("preset %d: %s\n", presetIndex, f.name);
        }
        if (variantIndex > 0) p = gen::smartVariation(p, variantIndex);
        const auto comp = gen::generateComposition(p, bpm, withLead, withArp, withChords, withPads, true, true, withDrums);
        midi::writeSmfFile(comp, out);
        std::printf("%s: %d compassos a %.1f BPM\n", out.c_str(), p.bars, bpm);
        for (const auto& t : comp.tracks) std::printf("  %-9s %zu notas\n", t.name.c_str(), t.notes.size());
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro: %s\n", e.what());
        return 1;
    }
}
