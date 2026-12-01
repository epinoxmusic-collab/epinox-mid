// epinox_gen: gera Bass, Sub Bass, Lead e Arp e grava um .mid. Util para testar o core sem DAW.
// Opcoes extras: --arp-dir up|down|updown|random  --arp-octaves 1..3  --lead 0|1  --arp 0|1
// Exemplo: epinox_gen --key F --scale "Minor" --bpm 132 --bars 8 --density 0.6 --seed 7 --out bass.mid
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>

#include "epinox/Composition.h"
#include "epinox/MidiFile.h"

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
        bool withLead = true, withArp = true;
        for (int i = 1; i + 1 < argc; i += 2) {
            const std::string k = argv[i], v = argv[i + 1];
            if (k == "--key") key = v;
            else if (k == "--scale") scale = v;
            else if (k == "--bpm") bpm = std::atof(v.c_str());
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
            else if (k == "--lead") withLead = v != "0";
            else if (k == "--arp") withArp = v != "0";
            else if (k == "--out") out = v;
            else throw std::invalid_argument("opcao desconhecida: " + k);
        }
        const int id = theory::ScaleLibrary::instance().find(scale);
        if (id < 0) throw std::invalid_argument("escala desconhecida: " + scale);
        p.scale = theory::Scale(keyFromName(key), id);
        const auto comp = gen::generateComposition(p, bpm, withLead, withArp);
        midi::writeSmfFile(comp, out);
        std::printf("%s: %d compassos a %.1f BPM\n", out.c_str(), p.bars, bpm);
        for (const auto& t : comp.tracks) std::printf("  %-9s %zu notas\n", t.name.c_str(), t.notes.size());
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro: %s\n", e.what());
        return 1;
    }
}
