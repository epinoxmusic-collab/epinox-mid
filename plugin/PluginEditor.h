#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <functional>
#include <memory>

#include "PluginProcessor.h"

// Visualizacao dos padroes MIDI (bass e sub bass).
class PianoRollView final : public juce::Component, private juce::Timer {
public:
    explicit PianoRollView(EpinoxProcessor& p);
    ~PianoRollView() override { stopTimer(); }
    void paint(juce::Graphics& g) override;

private:
    void timerCallback() override;
    EpinoxProcessor& proc_;
    epinox::midi::Composition comp_;
    int seenGeneration_ = -1;
};

// Arraste para uma faixa MIDI do Ableton: cria o clip a partir do .mid.
class DragHandle final : public juce::Component {
public:
    explicit DragHandle(std::function<juce::File()> provider) : provider_(std::move(provider)) {}
    void paint(juce::Graphics& g) override;
    void mouseDrag(const juce::MouseEvent& e) override;

private:
    std::function<juce::File()> provider_;
};

class EpinoxEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit EpinoxEditor(EpinoxProcessor& p);
    ~EpinoxEditor() override;
    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    class Look;
    void timerCallback() override;  // mantem a caixa de vertente igual ao parametro (host/estado salvo)

    juce::File tempMidiFile() const;

    EpinoxProcessor& proc_;
    std::unique_ptr<Look> look_;

    juce::ComboBox keyBox_, scaleBox_, barsBox_;
    juce::Slider density_, variation_, swing_, octave_, seed_;
    juce::Label keyL_, scaleL_, barsL_, densityL_, variationL_, swingL_, octaveL_, seedL_, status_;
    juce::ToggleButton leadBtn_{"LEAD"}, arpBtn_{"ARP"};
    juce::ToggleButton leadSeqBtn_{"SEQUENCED LEAD"}, chordsBtn_{"CHORDS"}, padsBtn_{"PADS"},
        bassFollowBtn_{"BASS FOLLOWS CHORDS"}, arrangeBtn_{"ARRANGEMENT"};
    juce::ComboBox arpDirBox_, genreBox_, moodBox_;
    juce::Slider arpOcts_, breath_, tension_, groove_, humanize_, complexity_;
    juce::Label arpDirL_, arpOctsL_, genreL_, breathL_, tensionL_, grooveL_, humanizeL_, moodL_, complexityL_;
    juce::TextButton newSeedBtn_{"NEW SEED"}, randomizeBtn_{"RANDOMIZE"}, saveBtn_{"SAVE .MID"};
    DragHandle drag_;
    PianoRollView roll_;

    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<CA> keyA_, scaleA_, barsA_, arpDirA_, moodA_;
    std::unique_ptr<SA> densityA_, variationA_, swingA_, octaveA_, seedA_, arpOctsA_, breathA_, tensionA_, grooveA_, humanizeA_, complexityA_;
    std::unique_ptr<BA> leadA_, arpA_, leadSeqA_, chordsA_, padsA_, bassFollowA_, arrangeA_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EpinoxEditor)
};
