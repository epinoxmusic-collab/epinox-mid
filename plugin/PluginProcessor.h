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

    // Grava a composicao atual em `file` como .mid (BPM do host, ou 128 se desconhecido).
    bool writeMidiFile(const juce::File& file) const;
    juce::String describePattern() const;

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
    std::atomic<bool> flushPending_{false};  // a composicao mudou: soltar as notas que estavam soando

    std::vector<epinox::playback::Event> events_;  // reservado em prepareToPlay; reutilizado a cada bloco

    // estado da thread de audio
    epinox::playback::Sounding sounding_{};
    double lastEndPpq_ = -1.0;
    bool wasPlaying_ = false;

    std::unique_ptr<ParamWatcher> watcher_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EpinoxProcessor)
};
