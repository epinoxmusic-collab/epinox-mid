#include "PluginEditor.h"

namespace {
const juce::Colour kBlack(0xff0b0d0c), kGraphite(0xff1a1d1b), kPanel(0xff232724);
const juce::Colour kNeon(0xff39ff14), kDim(0xff7a8a78), kSub(0xff00c2a8);
const juce::Colour kLead(0xffffe94d), kArp(0xff4da6ff), kChords(0xffff7a59), kPads(0xffb28dff);

juce::Colour trackColour(const std::string& name) {
    if (name == "Sub Bass") return kSub;
    if (name == "Lead") return kLead;
    if (name == "Arp") return kArp;
    if (name == "Chords") return kChords;
    if (name == "Pads") return kPads;
    return kNeon;
}
juce::Font fontOf(float h, int style = juce::Font::plain) { return juce::Font(juce::FontOptions(h, style)); }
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
    g.fillRoundedRectangle(r, 6.0f);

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
    const float w = r.getWidth(), h = r.getHeight();
    const float pxBeat = w / static_cast<float>(total);

    for (int beat = 0; beat <= static_cast<int>(total); ++beat) {
        const bool bar = beat % comp_.beatsPerBar == 0;
        g.setColour(juce::Colours::white.withAlpha(bar ? 0.18f : 0.06f));
        g.drawVerticalLine(static_cast<int>(r.getX() + beat * pxBeat), r.getY(), r.getBottom());
    }
    const float rowH = h / static_cast<float>(hi - lo + 1);
    for (std::size_t ti = 0; ti < comp_.tracks.size(); ++ti) {
        g.setColour(trackColour(comp_.tracks[ti].name).withAlpha(0.9f));
        for (const auto& n : comp_.tracks[ti].notes) {
            const float x = r.getX() + static_cast<float>(n.start) * pxBeat;
            const float y = r.getBottom() - static_cast<float>(n.pitch - lo + 1) * rowH;
            g.fillRect(x, y, std::max(2.0f, static_cast<float>(n.length) * pxBeat - 1.0f), std::max(2.0f, rowH - 1.0f));
        }
    }
}

// ---------------------------------------------------------------- drag handle
void DragHandle::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(kPanel);
    g.fillRoundedRectangle(r, 6.0f);
    g.setColour(kNeon);
    g.drawRoundedRectangle(r, 6.0f, 1.2f);
    g.setFont(fontOf(13.0f, juce::Font::bold));
    g.drawText("DRAG MIDI TO A TRACK", getLocalBounds(), juce::Justification::centred);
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
    setupLabel(keyL_, "KEY");
    setupLabel(scaleL_, "SCALE");
    setupLabel(barsL_, "BARS");
    setupLabel(densityL_, "DENSITY");
    setupLabel(variationL_, "VARIATION");
    setupLabel(swingL_, "SWING");
    setupLabel(octaveL_, "OCTAVE");
    setupLabel(seedL_, "SEED");
    setupLabel(genreL_, "GENRE");
    setupLabel(breathL_, "BREATH");
    setupLabel(moodL_, "MOOD");
    setupLabel(complexityL_, "COMPLEXITY");
    setupLabel(grooveL_, "GROOVE");
    setupLabel(humanizeL_, "HUMANIZE");
    setupLabel(tensionL_, "TENSION");

    {
        const char* names[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        for (int i = 0; i < 12; ++i) keyBox_.addItem(names[i], i + 1);
        for (int i = 0; i <= epinox::theory::ScaleId::MinorPentatonic; ++i)
            scaleBox_.addItem(epinox::theory::ScaleLibrary::instance().get(i).name, i + 1);
        const int bars[7] = {1, 2, 4, 8, 16, 32, 64};
        for (int i = 0; i < 7; ++i) barsBox_.addItem(juce::String(bars[i]), i + 1);
    }
    for (auto* c : {&keyBox_, &scaleBox_, &barsBox_}) addAndMakeVisible(c);

    auto setupSlider = [this](juce::Slider& s, juce::Slider::SliderStyle st) {
        s.setSliderStyle(st);
        s.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 20);
        addAndMakeVisible(s);
    };
    for (auto* s : {&density_, &variation_, &swing_, &octave_, &seed_, &arpOcts_, &breath_, &tension_, &groove_, &humanize_, &complexity_})
        setupSlider(*s, juce::Slider::LinearHorizontal);
    seed_.setNumDecimalPlacesToDisplay(0);
    octave_.setNumDecimalPlacesToDisplay(0);
    arpOcts_.setNumDecimalPlacesToDisplay(0);

    setupLabel(arpDirL_, "ARP DIRECTION");
    setupLabel(arpOctsL_, "ARP OCTAVES");
    arpDirBox_.addItemList({"Up", "Down", "Up/Down", "Random"}, 1);
    moodBox_.addItemList({"Dark", "Neutral", "Bright"}, 1);
    addAndMakeVisible(moodBox_);
    addAndMakeVisible(arpDirBox_);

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
    addAndMakeVisible(genreBox_);

    for (auto* b : {&leadSeqBtn_, &chordsBtn_, &padsBtn_, &bassFollowBtn_, &arrangeBtn_}) {
        b->setColour(juce::ToggleButton::textColourId, kNeon);
        b->setColour(juce::ToggleButton::tickColourId, kNeon);
        addAndMakeVisible(*b);
    }
    leadSeqBtn_.setTooltip("Lead toca todos os passos, sem pausas");
    bassFollowBtn_.setTooltip("Baixo e sub tocam a fundamental do acorde de cada compasso");
    arrangeBtn_.setTooltip("Arranjo por secoes: Intro, Build, Drop, Breakdown, Outro (use 16+ compassos)");
    bassFollowA_ = std::make_unique<BA>(proc_.apvts, "bassFollow", bassFollowBtn_);
    arrangeA_ = std::make_unique<BA>(proc_.apvts, "arrange", arrangeBtn_);
    chordsA_ = std::make_unique<BA>(proc_.apvts, "chordsOn", chordsBtn_);
    padsA_ = std::make_unique<BA>(proc_.apvts, "padsOn", padsBtn_);
    tensionA_ = std::make_unique<SA>(proc_.apvts, "tension", tension_);
    leadSeqA_ = std::make_unique<BA>(proc_.apvts, "leadSeq", leadSeqBtn_);
    breathA_ = std::make_unique<SA>(proc_.apvts, "breath", breath_);
    grooveA_ = std::make_unique<SA>(proc_.apvts, "groove", groove_);
    humanizeA_ = std::make_unique<SA>(proc_.apvts, "humanize", humanize_);

    for (auto* b : {&leadBtn_, &arpBtn_}) {
        b->setColour(juce::ToggleButton::textColourId, kNeon);
        b->setColour(juce::ToggleButton::tickColourId, kNeon);
        b->setColour(juce::ToggleButton::tickDisabledColourId, kDim);
        addAndMakeVisible(*b);
    }
    leadA_ = std::make_unique<BA>(proc_.apvts, "leadOn", leadBtn_);
    arpA_ = std::make_unique<BA>(proc_.apvts, "arpOn", arpBtn_);
    arpDirA_ = std::make_unique<CA>(proc_.apvts, "arpDir", arpDirBox_);
    moodA_ = std::make_unique<CA>(proc_.apvts, "mood", moodBox_);
    complexityA_ = std::make_unique<SA>(proc_.apvts, "complexity", complexity_);
    arpOctsA_ = std::make_unique<SA>(proc_.apvts, "arpOcts", arpOcts_);

    keyA_ = std::make_unique<CA>(proc_.apvts, "key", keyBox_);
    scaleA_ = std::make_unique<CA>(proc_.apvts, "scale", scaleBox_);
    barsA_ = std::make_unique<CA>(proc_.apvts, "bars", barsBox_);
    densityA_ = std::make_unique<SA>(proc_.apvts, "density", density_);
    variationA_ = std::make_unique<SA>(proc_.apvts, "variation", variation_);
    swingA_ = std::make_unique<SA>(proc_.apvts, "swing", swing_);
    octaveA_ = std::make_unique<SA>(proc_.apvts, "octave", octave_);
    seedA_ = std::make_unique<SA>(proc_.apvts, "seed", seed_);

    newSeedBtn_.onClick = [this] { proc_.randomizeSeed(); };
    randomizeBtn_.onClick = [this] {
        proc_.randomizeAll();
        status_.setText("Randomize: tonalidade, escala e controles sorteados dentro da vertente", juce::dontSendNotification);
    };
    saveBtn_.onClick = [this] {
        const auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Epinox");
        auto name = proc_.describePattern().retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 #|");
        name = name.replace("|", "-").replace("#", "s").trim().replace("  ", " ").replace(" ", "_");
        const auto file = dir.getChildFile("EpinoxMidi_" + name + ".mid");
        status_.setText(proc_.writeMidiFile(file) ? "Saved: " + file.getFullPathName() : "Could not save file",
                        juce::dontSendNotification);
    };
    addAndMakeVisible(newSeedBtn_);
    addAndMakeVisible(randomizeBtn_);
    addAndMakeVisible(saveBtn_);
    addAndMakeVisible(drag_);
    addAndMakeVisible(roll_);

    status_.setFont(fontOf(11.0f));
    status_.setColour(juce::Label::textColourId, kDim);
    addAndMakeVisible(status_);

    setSize(760, 935);
    startTimerHz(5);
}

EpinoxEditor::~EpinoxEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void EpinoxEditor::timerCallback() {
    const int g = juce::roundToInt(proc_.apvts.getRawParameterValue("genre")->load());
    if (genreBox_.getSelectedItemIndex() != g) genreBox_.setSelectedItemIndex(g, juce::dontSendNotification);
}

juce::File EpinoxEditor::tempMidiFile() const {
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("EpinoxMidi")
        .getChildFile("EpinoxMidi_" + juce::String(juce::Time::currentTimeMillis()) + ".mid");
}

void EpinoxEditor::paint(juce::Graphics& g) {
    g.fillAll(kBlack);
    g.setColour(kNeon);
    g.setFont(fontOf(28.0f, juce::Font::bold));
    g.drawText("EPINOX MIDI", 24, 14, 300, 36, juce::Justification::centredLeft);
    g.setColour(kDim);
    g.setFont(fontOf(12.0f));
    g.drawText(juce::String("BASS + SUB + LEAD + ARP + CHORDS + PADS   |   v") + JucePlugin_VersionString, 24, 48, 400, 18, juce::Justification::centredLeft);
    g.setColour(kNeon.withAlpha(0.35f));
    g.drawHorizontalLine(74, 24.0f, static_cast<float>(getWidth() - 24));

    // legenda do piano roll (acima da area do piano roll, ver resized())
    g.setFont(fontOf(11.0f, juce::Font::bold));
    const auto legendY = roll_.getY() - 16;
    int x = getWidth() - 24;
    const std::pair<const char*, juce::Colour> legend[] = {{"PADS", kPads}, {"CHORDS", kChords}, {"ARP", kArp},
                                                           {"LEAD", kLead}, {"SUB", kSub}, {"BASS", kNeon}};
    for (const auto& [label, colour] : legend) {
        g.setColour(colour);
        g.drawText(label, x - 50, legendY, 50, 14, juce::Justification::centredRight);
        x -= 56;
    }
}

void EpinoxEditor::resized() {
    auto r = getLocalBounds().reduced(24);
    r.removeFromTop(58);  // cabecalho

    auto row1 = r.removeFromTop(48);
    const int w = row1.getWidth() / 3;
    auto place = [](juce::Label& l, juce::Component& c, juce::Rectangle<int> a) {
        a.reduce(4, 0);
        l.setBounds(a.removeFromTop(16));
        c.setBounds(a.removeFromTop(26));
    };
    place(keyL_, keyBox_, row1.removeFromLeft(w));
    place(scaleL_, scaleBox_, row1.removeFromLeft(w));
    place(barsL_, barsBox_, row1);

    r.removeFromTop(4);
    auto row2 = r.removeFromTop(48);  // vertente, direcao do arp, liga/desliga Lead e Arp
    const int w4 = row2.getWidth() / 4;
    place(genreL_, genreBox_, row2.removeFromLeft(w4));
    place(arpDirL_, arpDirBox_, row2.removeFromLeft(w4));
    {
        auto a = row2.removeFromLeft(w4).reduced(4, 0);
        a.removeFromTop(16);
        leadBtn_.setBounds(a.removeFromTop(26));
        auto b = row2.reduced(4, 0);
        b.removeFromTop(16);
        arpBtn_.setBounds(b.removeFromTop(26));
    }
    {
        auto rowMood = r.removeFromTop(48);  // clima da faixa
        place(moodL_, moodBox_, rowMood.removeFromLeft(rowMood.getWidth() / 3));
    }
    {
        auto row3 = r.removeFromTop(30);  // sequenced lead, chords, pads
        const int w3 = row3.getWidth() / 3;
        leadSeqBtn_.setBounds(row3.removeFromLeft(w3).reduced(4, 2));
        chordsBtn_.setBounds(row3.removeFromLeft(w3).reduced(4, 2));
        padsBtn_.setBounds(row3.reduced(4, 2));
    }
    {
        auto row4 = r.removeFromTop(30);  // bass follows chords, arrangement
        const int w2 = row4.getWidth() / 2;
        bassFollowBtn_.setBounds(row4.removeFromLeft(w2).reduced(4, 2));
        arrangeBtn_.setBounds(row4.reduced(4, 2));
    }

    r.removeFromTop(2);
    auto slider = [&r](juce::Label& l, juce::Slider& s) {
        auto a = r.removeFromTop(30);
        l.setBounds(a.removeFromLeft(90));
        s.setBounds(a);
    };
    slider(densityL_, density_);
    slider(variationL_, variation_);
    slider(swingL_, swing_);
    slider(breathL_, breath_);
    slider(tensionL_, tension_);
    slider(complexityL_, complexity_);
    slider(grooveL_, groove_);
    slider(humanizeL_, humanize_);
    slider(octaveL_, octave_);
    slider(seedL_, seed_);
    slider(arpOctsL_, arpOcts_);

    r.removeFromTop(10);
    auto buttons = r.removeFromBottom(34);
    status_.setBounds(r.removeFromBottom(20));
    r.removeFromBottom(6);
    roll_.setBounds(r.withTrimmedTop(18));

    const int bw = buttons.getWidth() / 4;
    newSeedBtn_.setBounds(buttons.removeFromLeft(bw).reduced(4, 0));
    randomizeBtn_.setBounds(buttons.removeFromLeft(bw).reduced(4, 0));
    saveBtn_.setBounds(buttons.removeFromLeft(bw).reduced(4, 0));
    drag_.setBounds(buttons.reduced(4, 0));
}
