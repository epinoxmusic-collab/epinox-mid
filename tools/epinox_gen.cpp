// epinox_gen: gera Bass + Sub Bass e grava um .mid. Util para testar o core sem DAW.
// Exemplo: epinox_gen --key F --scale "Minor" --bpm 132 --bars 8 --density 0.6 --seed 7 --out bass.mid
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <string>

#include "epinox/Generators.h"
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
            else if (k == "--out") out = v;
            else throw std::invalid_argument("opcao desconhecida: " + k);
        }
        const int id = theory::ScaleLibrary::instance().find(scale);
        if (id < 0) throw std::invalid_argument("escala desconhecida: " + scale);
        p.scale = theory::Scale(keyFromName(key), id);
        const auto comp = gen::generateBassAndSub(p, bpm);
        midi::writeSmfFile(comp, out);
        std::printf("%s: %zu notas de baixo, %zu de sub, %d compassos a %.1f BPM\n", out.c_str(),
                    comp.tracks[0].notes.size(), comp.tracks[1].notes.size(), p.bars, bpm);
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "erro: %s\n", e.what());
        return 1;
    }
}
