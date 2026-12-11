#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

#include "PluginProcessor.h"

// Piano roll multipista. setView(inicio, fim) em beats mostra so uma secao; (0, 0) mostra tudo.
class PianoRollView final : public juce::Component, private juce::Timer {
public:
    explicit PianoRollView(EpinoxProcessor& p);
    ~PianoRollView() override { stopTimer(); }
    void paint(juce::Graphics& g) override;
    void setView(double startBeat, double endBeat) { viewStart_ = startBeat; viewEnd_ = endBeat; repaint(); }

private:
    void timerCallback() override;
    EpinoxProcessor& proc_;
    epinox::midi::Composition comp_;
    int seenGeneration_ = -1;
    double viewStart_ = 0.0, viewEnd_ = 0.0;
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
    void selectPage(int page);  // usado pelo menu lateral e pela ferramenta de captura de tela

private:
    class Look;
    struct Item {  // uma linha da faixa de controles: rotulo opcional + componente
        juce::Label* label;
        juce::Component* comp;
    };

    void timerCallback() override;  // sincroniza vertente com o parametro e as abas de secao com bars/arrange
    void showPage(int page);
    void rebuildSections();
    void selectSection(int index);
    juce::File tempMidiFile() const;

    EpinoxProcessor& proc_;
    std::unique_ptr<Look> look_;

    // barra superior
    juce::ComboBox genreBox_, keyBox_, scaleBox_, barsBox_;
    juce::TextButton genrePrev_{"<"}, genreNext_{">"}, generateBtn_{"GERAR"};
    juce::Slider density_;
    juce::Label genreL_, keyL_, scaleL_, barsL_, densityL_;

    // menu lateral (paginas da faixa de controles)
    std::array<juce::TextButton, 7> pageBtns_;
    int page_ = 0;
    std::vector<std::vector<Item>> pages_;

    // controles das paginas
    juce::ComboBox moodBox_, arpDirBox_, presetBox_;
    juce::Slider evolve_, variation_, complexity_, seed_, tension_, octave_, swing_, groove_, humanize_, breath_, arpOcts_;
    juce::Label presetL_, moodL_, evolveL_, variationL_, complexityL_, seedL_, tensionL_, octaveL_, swingL_, grooveL_, humanizeL_,
        breathL_, arpDirL_, arpOctsL_, arrangeNote_, fxNote_, exportNote_, status_, infoL_;
    juce::ToggleButton leadSeqBtn_{"SEQUENCED LEAD"}, bassFollowBtn_{"BASS FOLLOWS CHORDS"}, arrangeBtn_{"ARRANGEMENT"},
        lockBtn_{"LOCK HARMONY"};

    // camadas (liga/desliga por pista)
    juce::ToggleButton bassBtn_{"Bass"}, subBtn_{"Sub Bass"}, leadBtn_{"Lead"}, arpBtn_{"Arp"},
        chordsBtn_{"Chords"}, padsBtn_{"Pads"}, drumsBtn_{"Drums"};

    // abas de secao sobre o piano roll
    std::vector<std::unique_ptr<juce::TextButton>> sectionBtns_;
    int sectionBars_ = -1;
    int sectionSelected_ = 0;

    juce::TextButton randomizeBtn_{"SORTEAR"}, variationBtn_{"VARIACAO"}, exportBtn_{"EXPORTAR MIDI"};
    juce::ComponentBoundsConstrainer constrainer_;
    DragHandle drag_;
    PianoRollView roll_;

    // areas desenhadas no paint (calculadas em resized)
    juce::Rectangle<int> topArea_, sideArea_, stripArea_, layersArea_;
    std::array<juce::Rectangle<int>, 7> layerRows_;

    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<CA> keyA_, scaleA_, barsA_, arpDirA_, moodA_;
    std::unique_ptr<SA> evolveA_, densityA_, variationA_, complexityA_, seedA_, tensionA_, octaveA_, swingA_, grooveA_,
        humanizeA_, breathA_, arpOctsA_;
    std::unique_ptr<BA> lockA_, leadSeqA_, bassFollowA_, arrangeA_, bassA_, subA_, leadA_, arpA_, chordsA_, padsA_, drumsA_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EpinoxEditor)
};
