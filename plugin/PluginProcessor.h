#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <vector>

#include "epinox/Composition.h"
#include "epinox/Randomize.h"
#include "epinox/Midi.h"
#include "epinox/MidiFile.h"
#include "epinox/Playback.h"
#include "epinox/Presets.h"

// Camadas (pistas) mostradas no painel CAMADAS, na ordem da interface. channel e 0-based (canal MIDI - 1).
struct LayerDef {
    const char* on;     // parametro liga/desliga
    const char* level;  // parametro de nivel -> MIDI CC7 no canal da camada
    const char* pan;    // parametro de pan   -> MIDI CC10
    int channel;
};
inline constexpr std::array<LayerDef, 7> kLayerDefs{{{"leadOn", "lvLead", "pnLead", 2},
                                                      {"chordsOn", "lvChords", "pnChords", 4},
                                                      {"bassOn", "lvBass", "pnBass", 0},
                                                      {"subOn", "lvSub", "pnSub", 1},
                                                      {"arpOn", "lvArp", "pnArp", 3},
                                                      {"padsOn", "lvPads", "pnPads", 5},
                                                      {"drumsOn", "lvDrums", "pnDrums", 9}}};
// Efeitos globais: enviados como MIDI CC para todas as camadas (o instrumento/efeito que recebe decide o que fazer).
struct FxDef { const char* id; int cc; float def; };
inline constexpr std::array<FxDef, 4> kFxDefs{{{"fxReverb", 91, 0.0f}, {"fxDelay", 94, 0.0f}, {"fxChorus", 93, 0.0f}, {"fxFilter", 74, 0.5f}}};
inline constexpr float kLevelDefault = 0.8f;  // ~CC7 = 102

class EpinoxProcessor final : public juce::AudioProcessor, private juce::Timer {
public:
    EpinoxProcessor();
    ~EpinoxProcessor() override;

    // --- AudioProcessor
    const juce::String getName() const override { return "EPINOX MIDI"; }
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // --- Geracao (thread de mensagens)
    void regenerate();
    void smartVariation();                 // VARIATION: mesmos acordes, padroes novos
    void randomizeSeed();                  // so a seed (NEW SEED)
    void randomizeAll();                   // tonalidade, escala, densidade etc. dentro da vertente (RANDOMIZE)
    void applyFactoryPreset(int index);    // PRESET de fabrica (nome, vertente, escala, clima, tudo)
    void selectGenre(int genreIndex);      // escolhe a vertente e aplica os valores centrais dela aos controles
    epinox::gen::GenParams currentParams() const;
    epinox::midi::Composition snapshot() const;  // copia da composicao atual
    int generation() const { return generation_.load(); }
    double lastBpm() const { return lastBpm_.load(); }
    // Posicao do playhead do host em beats, ou -1 se o host nao esta tocando (nao toca ha ~0,3 s).
    double playheadBeats() const {
        const double p = playPpq_.load();
        return (p >= 0.0 && juce::Time::getMillisecondCounter() - lastBlockMs_.load() < 300u) ? p : -1.0;
    }

    // Grava a composicao atual em `file` como .mid (BPM do host, ou 128 se desconhecido).
    bool writeMidiFile(const juce::File& file) const;
    juce::String describePattern() const;

    // zoom da interface em % (0 = ainda nao definido). Fica fora do ValueTree para nao mexer no estado de outra thread.
    int uiZoom() const { return uiZoom_.load(); }
    void setUiZoom(int pct) { uiZoom_ = pct; }

    juce::AudioProcessorValueTreeState apvts;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void timerCallback() override;  // regenera quando um parametro mudou (fora da thread de audio)

    class ParamWatcher;

    mutable juce::SpinLock lock_;
    epinox::midi::Composition comp_;
    double loopBeats_ = 16.0;
    std::atomic<bool> dirty_{true};
    std::atomic<int> generation_{0};
    std::atomic<double> lastBpm_{128.0};
    std::atomic<double> playPpq_{-1.0};
    std::atomic<juce::uint32> lastBlockMs_{0};
    std::array<int, 18> lastCc_{};                         // ultimo valor de CC enviado (nivel x7, pan x7, fx x4)
    std::array<std::atomic<float>*, 18> ccParams_{};
    void sendControllerChanges(juce::MidiBuffer& midi);
    void processBlockImpl(juce::AudioBuffer<float>&, juce::MidiBuffer&);
    std::atomic<int> uiZoom_{0};
    std::atomic<bool> firstBlock_{true};
    std::atomic<bool> blockLogged_{false};
    std::atomic<bool> errorPending_{false};
    std::atomic<bool> flushPending_{false};  // a composicao mudou: soltar as notas que estavam soando

    std::vector<epinox::playback::Event> events_;  // reservado em prepareToPlay; reutilizado a cada bloco

    // estado da thread de audio
    epinox::playback::Sounding sounding_{};
    double lastEndPpq_ = -1.0;
    bool wasPlaying_ = false;

    std::unique_ptr<ParamWatcher> watcher_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EpinoxProcessor)
};
