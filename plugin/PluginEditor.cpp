#include "PluginEditor.h"

#include "epinox/Arrangement.h"

namespace {
const juce::Colour kBlack(0xff0b0d0c), kGraphite(0xff1a1d1b), kPanel(0xff232724);
const juce::Colour kNeon(0xff39ff14), kDim(0xff7a8a78), kSub(0xff00c2a8);
const juce::Colour kLead(0xffffe94d), kArp(0xff4da6ff), kChords(0xffff7a59), kPads(0xffb28dff), kDrums(0xffff9f1c);

juce::Colour trackColour(const std::string& name) {
    if (name == "Sub Bass") return kSub;
    if (name == "Lead") return kLead;
    if (name == "Arp") return kArp;
    if (name == "Chords") return kChords;
    if (name == "Pads") return kPads;
    if (name == "Drums") return kDrums;
    return kNeon;
}
juce::Font fontOf(float h, int style = juce::Font::plain) { return juce::Font(juce::FontOptions(h, style)); }
juce::String T(const char* utf8) { return juce::String::fromUTF8(utf8); }  // textos em portugues (UTF-8)
}  // namespace

// ---------------------------------------------------------------- look & feel
class EpinoxEditor::Look final : public juce::LookAndFeel_V4 {
public:
    Look() {
        setColour(juce::ComboBox::backgroundColourId, kPanel);
        setColour(juce::ComboBox::outlineColourId, kNeon.withAlpha(0.5f));
        setColour(juce::ComboBox::textColourId, kNeon);
        setColour(juce::ComboBox::arrowColourId, kNeon);
        setColour(juce::PopupMenu::backgroundColourId, kGraphite);
        setColour(juce::PopupMenu::textColourId, juce::Colours::white);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, kNeon.withAlpha(0.3f));
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::Slider::thumbColourId, kNeon);
        setColour(juce::Slider::trackColourId, kNeon.withAlpha(0.8f));
        setColour(juce::Slider::backgroundColourId, kPanel);
        setColour(juce::Slider::textBoxTextColourId, kNeon);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Label::textColourId, kDim);
        setColour(juce::TextButton::buttonColourId, kPanel);
        setColour(juce::TextButton::textColourOffId, kNeon);
        setColour(juce::TextButton::textColourOnId, kBlack);
    }
};

// ---------------------------------------------------------------- piano roll
PianoRollView::PianoRollView(EpinoxProcessor& p) : proc_(p) { startTimerHz(10); }

void PianoRollView::timerCallback() {
    if (seenGeneration_ != proc_.generation()) {
        seenGeneration_ = proc_.generation();
        comp_ = proc_.snapshot();
        repaint();
    }
}

void PianoRollView::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(kGraphite);
    g.fillRoundedRectangle(r, 8.0f);

    double total = 0.0;
    int lo = 127, hi = 0;
    for (const auto& t : comp_.tracks)
        for (const auto& n : t.notes) {
            total = std::max(total, n.end());
            lo = std::min(lo, n.pitch);
            hi = std::max(hi, n.pitch);
        }
    if (total <= 0.0) return;
    lo -= 1; hi += 1;
    const double v0 = viewEnd_ > viewStart_ ? viewStart_ : 0.0;
    const double v1 = viewEnd_ > viewStart_ ? std::min(viewEnd_, total) : total;
    const double span = std::max(1.0, v1 - v0);
    const float w = r.getWidth(), h = r.getHeight();
    const float pxBeat = w / static_cast<float>(span);

    g.saveState();
    g.reduceClipRegion(r.toNearestInt());
    for (int beat = static_cast<int>(std::ceil(v0)); beat <= static_cast<int>(v1); ++beat) {
        const bool bar = beat % comp_.beatsPerBar == 0;
        g.setColour(juce::Colours::white.withAlpha(bar ? 0.18f : 0.06f));
        g.drawVerticalLine(static_cast<int>(r.getX() + static_cast<float>(beat - v0) * pxBeat), r.getY(), r.getBottom());
    }
    const float rowH = h / static_cast<float>(hi - lo + 1);
    for (std::size_t ti = 0; ti < comp_.tracks.size(); ++ti) {
        const auto colour = trackColour(comp_.tracks[ti].name);
        for (const auto& n : comp_.tracks[ti].notes) {
            if (n.end() <= v0 || n.start >= v1) continue;
            const float x = r.getX() + static_cast<float>(n.start - v0) * pxBeat;
            const float y = r.getBottom() - static_cast<float>(n.pitch - lo + 1) * rowH;
            const float nw = std::max(2.0f, static_cast<float>(n.length) * pxBeat - 1.0f);
            const float nh = std::max(2.0f, rowH - 1.0f);
            g.setColour(colour.withAlpha(0.22f));  // brilho suave
            g.fillRoundedRectangle(x - 1.0f, y - 1.0f, nw + 2.0f, nh + 2.0f, 2.0f);
            g.setColour(colour.withAlpha(0.95f));
            g.fillRoundedRectangle(x, y, nw, nh, 1.5f);
        }
    }
    g.restoreState();
}

// ---------------------------------------------------------------- drag handle
void DragHandle::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(kPanel);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(kNeon);
    g.drawRoundedRectangle(r, 6.0f, 1.2f);
    g.setFont(fontOf(13.0f, juce::Font::bold));
    g.drawText(T("ARRASTE O MIDI PARA UMA PISTA"), getLocalBounds(), juce::Justification::centred);
}

void DragHandle::mouseDrag(const juce::MouseEvent& e) {
    if (e.getDistanceFromDragStart() < 6 || !provider_) return;
    const auto file = provider_();
    if (file.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles({file.getFullPathName()}, false, this);
}

// ---------------------------------------------------------------- editor
EpinoxEditor::EpinoxEditor(EpinoxProcessor& p)
    : AudioProcessorEditor(&p), proc_(p), look_(std::make_unique<Look>()),
      drag_([this] {
          const auto f = tempMidiFile();
          return proc_.writeMidiFile(f) ? f : juce::File();
      }),
      roll_(p) {
    setLookAndFeel(look_.get());

    auto setupLabel = [this](juce::Label& l, const juce::String& text) {
        l.setText(text, juce::dontSendNotification);
        l.setFont(fontOf(11.0f, juce::Font::bold));
        l.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(l);
    };
    setupLabel(genreL_, T("GÊNERO"));
    setupLabel(keyL_, T("TONALIDADE"));
    setupLabel(scaleL_, T("ESCALA"));
    setupLabel(barsL_, T("COMPASSOS"));
    setupLabel(densityL_, T("INTENSIDADE"));
    setupLabel(presetL_, "PRESET");
    setupLabel(moodL_, T("CLIMA"));
    setupLabel(variationL_, T("VARIAÇÃO"));
    setupLabel(evolveL_, T("EVOLUÇÃO"));
    setupLabel(complexityL_, T("COMPLEXIDADE"));
    setupLabel(seedL_, "SEED");
    setupLabel(tensionL_, T("TENSÃO"));
    setupLabel(octaveL_, T("OITAVA DO BAIXO"));
    setupLabel(swingL_, "SWING");
    setupLabel(grooveL_, "GROOVE");
    setupLabel(humanizeL_, T("HUMANIZAR"));
    setupLabel(breathL_, T("RESPIRO"));
    setupLabel(arpDirL_, T("DIREÇÃO"));
    setupLabel(arpOctsL_, T("OITAVAS"));

    {
        const char* names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        for (int i = 0; i < 12; ++i) keyBox_.addItem(names[i], i + 1);
        for (int i = 0; i <= epinox::theory::ScaleId::MinorPentatonic; ++i)
            scaleBox_.addItem(epinox::theory::ScaleLibrary::instance().get(i).name, i + 1);
        const int bars[7] = {1, 2, 4, 8, 16, 32, 64};
        for (int i = 0; i < 7; ++i) barsBox_.addItem(juce::String(bars[i]), i + 1);
        moodBox_.addItemList({"Escuro", "Neutro", "Claro"}, 1);
        arpDirBox_.addItem("Subindo", 1);
        arpDirBox_.addItem("Descendo", 2);
        arpDirBox_.addItem("Sobe e desce", 3);
        arpDirBox_.addItem(T("Aleatório"), 4);
    }
    for (std::size_t i = 0; i < epinox::gen::factoryPresets().size(); ++i)
        presetBox_.addItem(epinox::gen::factoryPresets()[i].name, static_cast<int>(i) + 1);
    presetBox_.setTextWhenNothingSelected(T("Presets de fábrica..."));
    presetBox_.onChange = [this] {
        const int idx = presetBox_.getSelectedItemIndex();
        if (idx < 0) return;
        proc_.applyFactoryPreset(idx);
        const auto& f = epinox::gen::factoryPreset(idx);
        status_.setText(juce::String("Preset: ") + f.name + "  |  BPM sugerido " + juce::String(f.bpm) +
                            (f.drums ? "  |  percussao ligada (canal 10)" : ""),
                        juce::dontSendNotification);
    };
    for (auto* c : {&keyBox_, &scaleBox_, &barsBox_, &moodBox_, &arpDirBox_, &presetBox_}) addAndMakeVisible(c);

    for (auto* s : {&density_, &evolve_, &variation_, &complexity_, &seed_, &tension_, &octave_, &swing_, &groove_, &humanize_,
                    &breath_, &arpOcts_}) {
        s->setSliderStyle(juce::Slider::LinearHorizontal);
        s->setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 20);
        addAndMakeVisible(*s);
    }
    seed_.setNumDecimalPlacesToDisplay(0);
    octave_.setNumDecimalPlacesToDisplay(0);
    arpOcts_.setNumDecimalPlacesToDisplay(0);

    // Vertente: ao escolher, aplica o preset dela. Sem ComboBoxAttachment de proposito: o attachment dispara
    // onChange tambem quando o host/estado salvo muda o parametro, e isso nao pode sobrescrever os controles.
    for (int g = 0; g < epinox::gen::kGenreCount; ++g)
        genreBox_.addItem(epinox::gen::genreProfile(static_cast<epinox::gen::Genre>(g)).name, g + 1);
    genreBox_.setSelectedItemIndex(juce::roundToInt(proc_.apvts.getRawParameterValue("genre")->load()),
                                   juce::dontSendNotification);
    genreBox_.onChange = [this] {
        const int idx = genreBox_.getSelectedItemIndex();
        if (idx < 0) return;
        proc_.selectGenre(idx);
        const auto& pr = epinox::gen::genreProfile(static_cast<epinox::gen::Genre>(idx));
        status_.setText(juce::String(pr.name) + ": preset aplicado  |  BPM sugerido " + juce::String(pr.bpmMin) +
                            "-" + juce::String(pr.bpmMax),
                        juce::dontSendNotification);
    };
    genrePrev_.onClick = [this] {
        const int n = epinox::gen::kGenreCount;
        genreBox_.setSelectedItemIndex((genreBox_.getSelectedItemIndex() + n - 1) % n, juce::sendNotificationSync);
    };
    genreNext_.onClick = [this] {
        genreBox_.setSelectedItemIndex((genreBox_.getSelectedItemIndex() + 1) % epinox::gen::kGenreCount,
                                       juce::sendNotificationSync);
    };
    addAndMakeVisible(genreBox_);
    addAndMakeVisible(genrePrev_);
    addAndMakeVisible(genreNext_);

    auto styleToggle = [this](juce::ToggleButton& b, juce::Colour c) {
        b.setColour(juce::ToggleButton::textColourId, juce::Colours::white);
        b.setColour(juce::ToggleButton::tickColourId, c);
        b.setColour(juce::ToggleButton::tickDisabledColourId, kDim);
        addAndMakeVisible(b);
    };
    styleToggle(bassBtn_, kNeon);
    styleToggle(subBtn_, kSub);
    styleToggle(leadBtn_, kLead);
    styleToggle(arpBtn_, kArp);
    styleToggle(chordsBtn_, kChords);
    styleToggle(padsBtn_, kPads);
    styleToggle(drumsBtn_, kDrums);
    for (auto* b : {&leadSeqBtn_, &bassFollowBtn_, &arrangeBtn_, &lockBtn_}) styleToggle(*b, kNeon);
    leadSeqBtn_.setButtonText("LEAD SEQUENCIADO");
    bassFollowBtn_.setButtonText("BAIXO SEGUE OS ACORDES");
    arrangeBtn_.setButtonText(T("ARRANJO POR SEÇÕES"));
    lockBtn_.setButtonText("TRAVAR HARMONIA");
    bassBtn_.setButtonText("Baixo");
    subBtn_.setButtonText("Sub");
    arpBtn_.setButtonText("Arpejo");
    chordsBtn_.setButtonText("Acordes");
    drumsBtn_.setButtonText("Bateria");
    lockBtn_.setTooltip("Trava a progressao: GENERATE e VARIATION mudam os padroes mas mantem os acordes");
    leadSeqBtn_.setTooltip("Lead toca todos os passos, sem pausas");
    bassFollowBtn_.setTooltip("Baixo e sub tocam a fundamental do acorde de cada compasso");
    arrangeBtn_.setTooltip("Arranjo por secoes: Intro, Build, Drop, Break, Outro (use 16+ compassos)");
    arrangeNote_.setText("Divide a faixa em Intro, Build, Drop, Break e Outro. Use 16 compassos ou mais.",
                         juce::dontSendNotification);
    arrangeNote_.setFont(fontOf(12.0f));
    arrangeNote_.setColour(juce::Label::textColourId, kDim);
    addAndMakeVisible(arrangeNote_);

    fxNote_.setText(T("Reverb, Chorus, Delay e Filter chegam na v0.20.0 (enviados como MIDI CC para o instrumento da pista)."),
                    juce::dontSendNotification);
    exportNote_.setText(T("EXPORTAR MIDI salva em Documentos\\Epinox (Windows) ou ~/Documents/Epinox (Mac). "
                          "Use ARRASTE O MIDI (rodapé) para soltar o arquivo direto em uma pista do Ableton."),
                        juce::dontSendNotification);
    for (auto* n : {&fxNote_, &exportNote_}) {
        n->setFont(fontOf(12.0f));
        n->setColour(juce::Label::textColourId, kDim);
        n->setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(*n);
    }

    // menu lateral: cada botao mostra um grupo de controles na faixa abaixo do piano roll
    const juce::String pageNames[7] = {"COMPOSER", T("PROGRESSÃO"), "ARPEJOS", T("PERCUSSÃO"), "ESTRUTURA", T("FX & ATMOSFERA"), "EXPORTAR"};
    for (int i = 0; i < 7; ++i) {
        auto& b = pageBtns_[static_cast<std::size_t>(i)];
        b.setButtonText(pageNames[i]);
        b.setRadioGroupId(1);
        b.setClickingTogglesState(true);
        b.setColour(juce::TextButton::buttonOnColourId, kNeon.withAlpha(0.85f));
        b.onClick = [this, i] { showPage(i); };
        addAndMakeVisible(b);
    }
    pages_ = {
        {{&presetL_, &presetBox_}, {&moodL_, &moodBox_}, {&complexityL_, &complexity_}, {&variationL_, &variation_}, {&seedL_, &seed_}, {&evolveL_, &evolve_}},
        {{&tensionL_, &tension_}, {&octaveL_, &octave_}, {nullptr, &bassFollowBtn_}, {nullptr, &leadSeqBtn_}, {nullptr, &lockBtn_}},
        {{&arpDirL_, &arpDirBox_}, {&arpOctsL_, &arpOcts_}},
        {{&swingL_, &swing_}, {&grooveL_, &groove_}, {&humanizeL_, &humanize_}, {&breathL_, &breath_}},
        {{nullptr, &arrangeBtn_}, {nullptr, &arrangeNote_}},
        {{nullptr, &fxNote_}},
        {{nullptr, &exportNote_}},
    };

    auto a = [this](auto& ptr, const char* id, auto& comp) {
        using T = typename std::remove_reference_t<decltype(ptr)>::element_type;
        ptr = std::make_unique<T>(proc_.apvts, id, comp);
    };
    a(keyA_, "key", keyBox_);       a(scaleA_, "scale", scaleBox_);   a(barsA_, "bars", barsBox_);
    a(moodA_, "mood", moodBox_);    a(arpDirA_, "arpDir", arpDirBox_);
    a(densityA_, "density", density_);       a(variationA_, "variation", variation_);
    a(complexityA_, "complexity", complexity_); a(seedA_, "seed", seed_);
    a(tensionA_, "tension", tension_);       a(octaveA_, "octave", octave_);
    a(swingA_, "swing", swing_);             a(grooveA_, "groove", groove_);
    a(humanizeA_, "humanize", humanize_);    a(breathA_, "breath", breath_);
    a(arpOctsA_, "arpOcts", arpOcts_);
    a(leadSeqA_, "leadSeq", leadSeqBtn_);    a(bassFollowA_, "bassFollow", bassFollowBtn_);
    a(arrangeA_, "arrange", arrangeBtn_);
    a(evolveA_, "evolve", evolve_);          a(lockA_, "lockHarmony", lockBtn_);
    a(bassA_, "bassOn", bassBtn_);           a(subA_, "subOn", subBtn_);
    a(leadA_, "leadOn", leadBtn_);           a(arpA_, "arpOn", arpBtn_);
    a(chordsA_, "chordsOn", chordsBtn_);     a(padsA_, "padsOn", padsBtn_);
    a(drumsA_, "drumsOn", drumsBtn_);

    generateBtn_.setColour(juce::TextButton::buttonColourId, kNeon);  // verde solido + texto preto: contraste alto
    generateBtn_.setColour(juce::TextButton::textColourOffId, kBlack);
    generateBtn_.setColour(juce::TextButton::textColourOnId, kBlack);
    generateBtn_.onClick = [this] { proc_.randomizeSeed(); };
    variationBtn_.setTooltip("Variacao inteligente: mantem os acordes e gera padroes novos");
    variationBtn_.onClick = [this] {
        proc_.smartVariation();
        status_.setText("Variation: mesmos acordes, padroes novos (progressao travada)", juce::dontSendNotification);
    };
    randomizeBtn_.onClick = [this] {
        proc_.randomizeAll();
        status_.setText("Randomize: tonalidade, escala e controles sorteados dentro da vertente", juce::dontSendNotification);
    };
    exportBtn_.onClick = [this] {
        const auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Epinox");
        auto name = proc_.describePattern().retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 #|");
        name = name.replace("|", "-").replace("#", "s").trim().replace("  ", " ").replace(" ", "_");
        const auto file = dir.getChildFile("EpinoxMidi_" + name + ".mid");
        status_.setText(proc_.writeMidiFile(file) ? "Salvo: " + file.getFullPathName() : T("Não foi possível salvar o arquivo"),
                        juce::dontSendNotification);
    };
    addAndMakeVisible(generateBtn_);
    addAndMakeVisible(randomizeBtn_);
    addAndMakeVisible(variationBtn_);
    addAndMakeVisible(exportBtn_);
    addAndMakeVisible(drag_);
    addAndMakeVisible(roll_);

    status_.setFont(fontOf(11.0f));
    status_.setColour(juce::Label::textColourId, kDim);
    addAndMakeVisible(status_);
    infoL_.setFont(fontOf(11.0f));
    infoL_.setColour(juce::Label::textColourId, kDim);
    infoL_.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(infoL_);

    pageBtns_[0].setToggleState(true, juce::dontSendNotification);
    // janela 16:9 redimensionavel (1280x720 por padrao)
    constrainer_.setMinimumSize(960, 540);
    constrainer_.setMaximumSize(1920, 1080);
    constrainer_.setFixedAspectRatio(16.0 / 9.0);
    setConstrainer(&constrainer_);
    setResizable(true, true);
    setSize(1280, 720);
    showPage(0);
    rebuildSections();
    startTimerHz(5);
}

EpinoxEditor::~EpinoxEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void EpinoxEditor::selectPage(int page) {
    const int i = juce::jlimit(0, static_cast<int>(pageBtns_.size()) - 1, page);
    pageBtns_[static_cast<std::size_t>(i)].setToggleState(true, juce::dontSendNotification);
    showPage(i);
}

void EpinoxEditor::showPage(int page) {
    page_ = juce::jlimit(0, static_cast<int>(pages_.size()) - 1, page);
    for (std::size_t i = 0; i < pages_.size(); ++i)
        for (const auto& it : pages_[i]) {
            const bool vis = static_cast<int>(i) == page_;
            if (it.label) it.label->setVisible(vis);
            it.comp->setVisible(vis);
        }
    resized();
    repaint();
}

void EpinoxEditor::rebuildSections() {
    const auto p = proc_.currentParams();
    sectionBars_ = p.bars;
    sectionBtns_.clear();
    std::vector<std::pair<juce::String, int>> tabs;  // nome, indice
    tabs.push_back({"TUDO", 0});  // as abas ficam sempre visiveis; com o arranjo desligado elas apenas dao zoom no trecho
    for (const auto& s : epinox::gen::makeArrangement(p.bars)) tabs.push_back({juce::String(s.name).toUpperCase(), 0});
    for (std::size_t i = 0; i < tabs.size(); ++i) {
        auto b = std::make_unique<juce::TextButton>(tabs[i].first);
        b->setRadioGroupId(2);
        b->setClickingTogglesState(true);
        b->setColour(juce::TextButton::buttonOnColourId, kNeon.withAlpha(0.85f));
        b->onClick = [this, i] { selectSection(static_cast<int>(i)); };
        addAndMakeVisible(*b);
        sectionBtns_.push_back(std::move(b));
    }
    sectionSelected_ = 0;
    sectionBtns_[0]->setToggleState(true, juce::dontSendNotification);
    roll_.setView(0.0, 0.0);
    resized();
}

void EpinoxEditor::selectSection(int index) {
    sectionSelected_ = index;
    if (index <= 0) { roll_.setView(0.0, 0.0); return; }
    const auto secs = epinox::gen::makeArrangement(sectionBars_);
    const auto& s = secs[static_cast<std::size_t>(index - 1)];
    const double bpb = proc_.currentParams().beatsPerBar;
    roll_.setView(s.startBar * bpb, (s.startBar + s.bars) * bpb);
}

void EpinoxEditor::timerCallback() {
    const int g = juce::roundToInt(proc_.apvts.getRawParameterValue("genre")->load());
    if (genreBox_.getSelectedItemIndex() != g) genreBox_.setSelectedItemIndex(g, juce::dontSendNotification);
    const auto p = proc_.currentParams();
    if (p.bars != sectionBars_) rebuildSections();
    infoL_.setText(proc_.describePattern(), juce::dontSendNotification);
}

juce::File EpinoxEditor::tempMidiFile() const {
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("EpinoxMidi")
        .getChildFile("EpinoxMidi_" + juce::String(juce::Time::currentTimeMillis()) + ".mid");
}

void EpinoxEditor::paint(juce::Graphics& g) {
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0d2a14), 0.0f, 0.0f, kBlack, 0.0f, 260.0f, false));
    g.fillAll();
    g.setColour(kBlack);
    g.fillRect(0, 260, getWidth(), std::max(0, getHeight() - 260));

    // cabecalho
    g.setColour(kNeon);
    g.setFont(fontOf(40.0f, juce::Font::bold));
    g.drawText("EPINOX MIDI", 24, 10, 420, 46, juce::Justification::centredLeft);
    g.setColour(kDim);
    g.setFont(fontOf(12.0f));
    g.drawText(juce::String("EPINOX MUSIC   |   v") + JucePlugin_VersionString, 26, 56, 420, 16, juce::Justification::centredLeft);
    g.setColour(kNeon.withAlpha(0.8f));
    g.setFont(fontOf(13.0f, juce::Font::bold));
    g.drawText("COMPONHA  .  CRIE  .  INSPIRE", getWidth() - 344, 24, 320, 20, juce::Justification::centredRight);

    auto panel = [&g](juce::Rectangle<int> r) {
        g.setColour(kPanel.withAlpha(0.92f));
        g.fillRoundedRectangle(r.toFloat(), 10.0f);
        g.setColour(kNeon.withAlpha(0.35f));
        g.drawRoundedRectangle(r.toFloat().reduced(0.5f), 10.0f, 1.0f);
    };
    panel(topArea_);
    panel(sideArea_);
    panel(stripArea_);
    panel(layersArea_);

    // painel de camadas
    g.setColour(kNeon);
    g.setFont(fontOf(14.0f, juce::Font::bold));
    g.drawText("CAMADAS", layersArea_.getX() + 14, layersArea_.getY() + 8, 200, 22, juce::Justification::centredLeft);
    const juce::Colour cols[7] = {kNeon, kSub, kLead, kArp, kChords, kPads, kDrums};
    for (std::size_t i = 0; i < 7; ++i) {
        const auto row = layerRows_[i];
        g.setColour(cols[i]);
        g.fillEllipse(static_cast<float>(row.getX() + 6), static_cast<float>(row.getCentreY() - 5), 10.0f, 10.0f);
        g.setColour(cols[i].withAlpha(0.25f));
        g.drawHorizontalLine(row.getBottom(), static_cast<float>(row.getX()), static_cast<float>(row.getRight()));
    }
}

void EpinoxEditor::resized() {
    auto r = getLocalBounds().reduced(16);
    r.removeFromTop(78);  // cabecalho

    // barra superior: vertente (com setas), tonalidade, escala, GENERATE, duracao, intensidade
    topArea_ = r.removeFromTop(68);
    {
        auto t = topArea_.reduced(10, 8);
        auto cell = [&t](int w) { auto c = t.removeFromLeft(w); t.removeFromLeft(8); return c; };
        auto place = [](juce::Label& l, juce::Component& c, juce::Rectangle<int> a) {
            l.setBounds(a.removeFromTop(16));
            c.setBounds(a.removeFromTop(30));
        };
        auto g = cell(270);
        genreL_.setBounds(g.removeFromTop(16));
        auto gr = g.removeFromTop(30);
        genrePrev_.setBounds(gr.removeFromLeft(30));
        genreNext_.setBounds(gr.removeFromRight(30));
        genreBox_.setBounds(gr.reduced(4, 0));
        place(keyL_, keyBox_, cell(86));
        place(scaleL_, scaleBox_, cell(150));
        generateBtn_.setBounds(cell(150).withTrimmedTop(4).withTrimmedBottom(2));
        place(barsL_, barsBox_, cell(110));
        densityL_.setBounds(t.removeFromTop(16));
        density_.setBounds(t.removeFromTop(30));
    }
    r.removeFromTop(8);

    // rodape: botoes e status
    auto bottom = r.removeFromBottom(44);
    r.removeFromBottom(8);
    {
        auto b = bottom;
        drag_.setBounds(b.removeFromRight(220).reduced(0, 4));
        b.removeFromRight(8);
        exportBtn_.setBounds(b.removeFromRight(150).reduced(0, 4));
        b.removeFromRight(8);
        randomizeBtn_.setBounds(b.removeFromRight(140).reduced(0, 4));
        b.removeFromRight(8);
        variationBtn_.setBounds(b.removeFromRight(140).reduced(0, 4));
        status_.setBounds(b);
    }

    // menu lateral
    sideArea_ = r.removeFromLeft(150);
    r.removeFromLeft(8);
    {
        auto s = sideArea_.reduced(10, 12);
        for (auto& b : pageBtns_) {
            b.setBounds(s.removeFromTop(40));
            s.removeFromTop(6);
        }
    }

    // camadas (direita)
    layersArea_ = r.removeFromRight(240);
    r.removeFromRight(8);
    {
        auto l = layersArea_.reduced(12, 10);
        l.removeFromTop(26);
        juce::ToggleButton* btns[7] = {&bassBtn_, &subBtn_, &leadBtn_, &arpBtn_, &chordsBtn_, &padsBtn_, &drumsBtn_};
        for (std::size_t i = 0; i < 7; ++i) {
            layerRows_[i] = l.removeFromTop(40);
            btns[i]->setBounds(layerRows_[i].withTrimmedLeft(26));
        }
        l.removeFromTop(10);
        infoL_.setBounds(l);
    }

    // centro: abas de secao, piano roll, faixa de controles
    auto tabs = r.removeFromTop(30);
    r.removeFromTop(6);
    if (!sectionBtns_.empty()) {
        const int tw = std::min(120, tabs.getWidth() / static_cast<int>(sectionBtns_.size()));
        for (auto& b : sectionBtns_) b->setBounds(tabs.removeFromLeft(tw).reduced(2, 0));
    }
    stripArea_ = r.removeFromBottom(150);
    r.removeFromBottom(8);
    roll_.setBounds(r);

    {
        auto s = stripArea_.reduced(14, 10);
        const auto& items = pages_[static_cast<std::size_t>(page_)];
        const int colW = s.getWidth() / 2;
        int idx = 0;
        for (const auto& it : items) {
            auto col = (idx % 2 == 0) ? s.withWidth(colW).reduced(6, 0) : s.withTrimmedLeft(colW).reduced(6, 0);
            col = col.withHeight(30).translated(0, (idx / 2) * 34);
            if (it.label) {
                it.label->setBounds(col.removeFromLeft(130));
                it.comp->setBounds(it.comp == static_cast<juce::Component*>(&moodBox_) || it.comp == static_cast<juce::Component*>(&arpDirBox_) ||
                                           it.comp == static_cast<juce::Component*>(&presetBox_)
                                       ? col.withWidth(std::min(col.getWidth(), 220))
                                       : col);
            } else {
                it.comp->setBounds(it.comp == static_cast<juce::Component*>(&arrangeNote_)   ? s.withTrimmedTop(40)
                                   : (it.comp == static_cast<juce::Component*>(&fxNote_) || it.comp == static_cast<juce::Component*>(&exportNote_)) ? s
                                                                                                                                     : col);
            }
            ++idx;
        }
    }
}
