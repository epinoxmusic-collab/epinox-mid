#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include <array>
#include <functional>
#include <memory>
#include <vector>

#include "PluginProcessor.h"

// Botao desenhado por uma funcao (icones, setas, botoes de painel). O painter recebe o botao e o estado do mouse.
class PaintButton final : public juce::Button {
public:
    using Painter = std::function<void(juce::Graphics&, juce::Rectangle<float>, bool over, bool down, bool on)>;
    explicit PaintButton(const juce::String& name = {}) : juce::Button(name) {}
    void setPainter(Painter p) { painter_ = std::move(p); }

private:
    void paintButton(juce::Graphics& g, bool over, bool down) override {
        if (painter_) painter_(g, getLocalBounds().toFloat(), over, down, getToggleState());
    }
    Painter painter_;
};

// Piano roll multipista: teclado a esquerda, regua de tempo (m:ss), grade, notas por camada, faixa de percussao e playhead.
// setView(inicio, fim) em beats mostra so uma secao; (0, 0) mostra tudo.
class PianoRollView final : public juce::Component, private juce::Timer {
public:
    explicit PianoRollView(EpinoxProcessor& p);
    ~PianoRollView() override { stopTimer(); }
    void paint(juce::Graphics& g) override;
    void setView(double startBeat, double endBeat) { viewStart_ = startBeat; viewEnd_ = endBeat; repaint(); }
    void setUiScale(float s) { scale_ = s; repaint(); }

private:
    void timerCallback() override;
    EpinoxProcessor& proc_;
    epinox::midi::Composition comp_;
    int seenGeneration_ = -1;
    double viewStart_ = 0.0, viewEnd_ = 0.0;
    double playhead_ = -1.0;  // beats dentro do loop, ou -1
    float scale_ = 1.0f;
};

// Arraste para uma faixa MIDI do Ableton: cria o clip a partir do .mid.
class DragHandle final : public juce::Component, public juce::SettableTooltipClient {
public:
    // provider devolve os caminhos dos arquivos a arrastar (um ou varios)
    DragHandle(juce::String label, std::function<juce::StringArray()> provider)
        : label_(std::move(label)), provider_(std::move(provider)) {}
    void paint(juce::Graphics& g) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void setUiScale(float s) { scale_ = s; repaint(); }
    void setLabel(const juce::String& l) { label_ = l; repaint(); }

private:
    juce::String label_;
    std::function<juce::StringArray()> provider_;
    float scale_ = 1.0f;
};

class EpinoxEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit EpinoxEditor(EpinoxProcessor& p);
    ~EpinoxEditor() override;
    void paint(juce::Graphics& g) override;
    void resized() override;
    void parentHierarchyChanged() override;  // v1.0.6: garante o renderizador por software no Windows
    void selectPage(int page);  // usado pelo menu lateral e pela ferramenta de captura de tela

private:
    class Look;
    struct Item {  // um controle da faixa de parametros: rotulo + componente
        juce::String label;
        juce::Component* comp;
    };

    void timerCallback() override;  // sincroniza vertente, abas de secao, duracao e visualizadores
    void showPage(int page);
    void rebuildSections();
    void selectSection(int index);
    void updateActivity();
    void generateBatch();
    void saveBatch();
    void saveAs();
    void setZoomPercent(int pct);
    int zoomPercent() const;
    juce::File tempMidiFile() const;
    juce::Rectangle<int> R(float x, float y, float w, float h) const;  // coordenadas do mockup (1672x941) -> pixels

    EpinoxProcessor& proc_;
    std::unique_ptr<Look> look_;
    juce::Image header_;
    juce::Image logo_;
    float s_ = 1.0f;  // pixels por unidade do mockup
    juce::ComponentBoundsConstrainer constrainer_;
    juce::TooltipWindow tooltip_{this, 700};  // mostra as dicas (tooltips) dos controles

    // barra superior
    juce::ComboBox presetBox_, keyBox_, scaleBox_, barsBox_;
    PaintButton presetPrev_, presetNext_, generateBtn_, zoomBtn_;
    juce::Slider density_;

    // menu lateral
    std::array<PaintButton, 7> pageBtns_;
    int page_ = 0;
    std::vector<std::vector<Item>> pages_;
    std::vector<juce::Rectangle<int>> cellRects_;  // rotulos da pagina atual (calculados em resized)

    // parametros das paginas
    juce::ComboBox moodBox_, arpDirBox_;
    juce::Slider evolve_, variation_, complexity_, seed_, tension_, octave_, swing_, groove_, humanize_, breath_, arpOcts_;
    juce::Label arrangeNote_, fxNote_, status_;
    juce::ToggleButton leadSeqBtn_{"LEAD SEQUENCIADO"}, bassFollowBtn_{"BAIXO SEGUE OS ACORDES"}, arrangeBtn_{"ARRANJO"},
        lockBtn_{"TRAVAR HARMONIA"};
    juce::TextButton variationBtn_{"VARIACAO"};
    DragHandle drag_;
    DragHandle batchDrag_;  // arrasta todos os arquivos do lote de uma vez
    juce::TextButton saveAsBtn_{"SALVAR COMO..."};

    // geracao em lote (pagina Exportar)
    juce::Slider batchQty_;
    juce::ComboBox batchLayerBox_;
    juce::ToggleButton batchKeepBtn_{"MESMOS ACORDES"};
    juce::TextButton batchGenBtn_{"GERAR LOTE"}, batchSaveBtn_{"SALVAR LOTE..."};
    juce::File batchDir_;          // pasta temporaria com os arquivos do lote
    juce::StringArray batchFiles_; // caminhos, em ordem
    std::unique_ptr<juce::FileChooser> chooser_;

    // camadas: liga/desliga (bolinha + nome), nivel (slider -> CC7), pan (knob -> CC10)
    std::array<juce::ToggleButton, 7> layerBtns_;
    std::array<juce::Slider, 7> levelS_, panS_;
    // efeitos globais (knobs -> CC91/94/93/74)
    std::array<juce::Slider, 4> fxS_;

    // rodape
    juce::ComboBox genreBox_;
    PaintButton genrePrev_, genreNext_, exportBtn_, inspireBtn_;

    // abas de secao sobre o piano roll
    std::vector<std::unique_ptr<juce::TextButton>> sectionBtns_;
    int sectionBars_ = -1;
    int sectionSelected_ = 0;
    PianoRollView roll_;

    std::array<float, 96> activity_{};  // atividade de notas ao longo da composicao (0..1), p/ medidores
    int seenGeneration_ = -1;
    double shownBpm_ = -1.0;
    int shownGenre_ = -1;

    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<CA> keyA_, scaleA_, barsA_, arpDirA_, moodA_;
    std::unique_ptr<SA> evolveA_, densityA_, variationA_, complexityA_, seedA_, tensionA_, octaveA_, swingA_, grooveA_,
        humanizeA_, breathA_, arpOctsA_;
    std::unique_ptr<BA> lockA_, leadSeqA_, bassFollowA_, arrangeA_;
    std::array<std::unique_ptr<BA>, 7> layerA_;
    std::array<std::unique_ptr<SA>, 7> levelA_, panA_;
    std::array<std::unique_ptr<SA>, 4> fxA_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EpinoxEditor)
};
