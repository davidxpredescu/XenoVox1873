#pragma once
static const Colour neon(0xffb8ff3d), panelCol(0xff17131f), dim(0xff2b2635);

struct Skin : LookAndFeel_V4 {
    Skin() {
        setColour(Slider::textBoxTextColourId, Colour(0xffe6ffd0));
        setColour(Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour(TextButton::buttonColourId, panelCol);
        setColour(TextButton::textColourOffId, neon);
    }
    void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) override {
        auto r = Rectangle<int>(x, y, w, h).toFloat().reduced(5);
        const float rad = jmin(r.getWidth(), r.getHeight()) / 2, a = a0 + pos * (a1 - a0);
        auto c = r.getCentre();
        g.setGradientFill(ColourGradient(Colour(0xff524b62), c.x, c.y - rad, Colour(0xff0d0b12), c.x, c.y + rad, false));
        g.fillEllipse(Rectangle<float>(rad * 1.6f, rad * 1.6f).withCentre(c));
        Path track, value;
        track.addCentredArc(c.x, c.y, rad, rad, 0, a0, a1, true);
        value.addCentredArc(c.x, c.y, rad, rad, 0, a0, a, true);
        g.setColour(dim); g.strokePath(track, PathStrokeType(4));
        g.setColour(s.isEnabled() ? neon : Colours::grey); g.strokePath(value, PathStrokeType(4));
        g.drawLine(Line<float>(c.getPointOnCircumference(rad * 0.25f, a), c.getPointOnCircumference(rad * 0.7f, a)), 2.5f);
    }
    void drawToggleButton(Graphics& g, ToggleButton& b, bool, bool) override {
        auto r = b.getLocalBounds().toFloat().reduced(1);
        const bool on = b.getToggleState();
        g.setColour(on ? neon : dim); g.fillRoundedRectangle(r, r.getHeight() / 2);
        g.setColour(on ? Colours::black : Colours::grey);
        g.drawText(on ? "ON" : "OFF", r, Justification::centred);
    }
};

class Panel : public AudioProcessorEditor {
    static constexpr int N = (int) std::size(fx);
    struct Knob { Slider s; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> a; };
    Skin skin;
    AudioProcessorValueTreeState& state;
    Knob knobs[N + 4];
    ToggleButton power[N];
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> links[N];
    TextButton presets[5];

    static Rectangle<int> card(int i) { return { 10 + (i % 4) * 215, 64 + (i / 4) * 106, 210, 100 }; }

    void load(int p) {
        static const float t = -1; // -1 = effect off. Order matches the fx list.
        static const float v[5][N] = {
            {.3f,1,t,.3f,.7f,.6f,.25f,t,.25f,t,t,.25f,t,t,.12f,.15f},
            {.3f,1,t,.5f,.7f,.6f,.3f,t,.2f,t,t,.5f,.4f,t,.35f,.35f},
            {.3f,1,1,.4f,.7f,.6f,.2f,.3f,.2f,t,.35f,.4f,.4f,.5f,.25f,.35f},
            {.3f,1,0,.1f,.6f,.7f,.35f,t,.25f,t,t,t,t,t,.2f,.3f},
            {.3f,1,t,.3f,.5f,.6f,.3f,t,.3f,1,t,t,t,t,.25f,.1f} };
        auto set = [this](const String& id, float x) { if (auto* q = state.getParameter(id)) q->setValueNotifyingHost(x); };
        for (int i = 0; i < N; ++i) {
            set(String(fx[i].id) + "On", v[p][i] < 0 ? 0.0f : 1.0f);
            if (v[p][i] >= 0) set(fx[i].id, v[p][i]);
        }
    }

public:
    Panel(AudioProcessor& p, AudioProcessorValueTreeState& s) : AudioProcessorEditor(p), state(s) {
        setLookAndFeel(&skin);
        static const char* names[] = { "MAIN", "AD-LIB", "ALIEN", "DEMON", "PHONE" };
        for (int i = 0; i < 5; ++i) {
            presets[i].setButtonText(names[i]);
            presets[i].onClick = [this, i] { load(i); };
            presets[i].setBounds(330 + i * 108, 16, 102, 32);
            addAndMakeVisible(presets[i]);
        }
        static const char* bottom[] = { "key", "scale", "speed", "out" };
        for (int i = 0; i < N + 4; ++i) {
            auto& k = knobs[i];
            const bool isFx = i < N;
            k.s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            k.s.setTextBoxStyle(isFx ? Slider::NoTextBox : Slider::TextBoxBelow, false, 100, 18);
            if (isFx) k.s.setPopupDisplayEnabled(true, false, this);
            k.a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(state, isFx ? fx[i].id : bottom[i - N], k.s);
            if (isFx) k.s.textFromValueFunction = [i](double x) {
                return i == 2 ? String(roundToInt((x - 0.5) * 24)) + " st" : String(roundToInt(x * 100)) + "%"; };
            if (i == N + 2) k.s.textFromValueFunction = [](double x) { return String(roundToInt(x)) + " ms"; };
            if (i == N + 3) k.s.textFromValueFunction = [](double x) { return String(x, 1) + " dB"; };
            k.s.updateText();
            k.s.setBounds(isFx ? card(i).removeFromRight(100).reduced(6)
                               : Rectangle<int>(130 + (i - N) * 180, 508, 90, 84));
            addAndMakeVisible(k.s);
        }
        for (int i = 0; i < N; ++i) {
            power[i].setBounds(card(i).getX() + 14, card(i).getY() + 58, 56, 24);
            addAndMakeVisible(power[i]);
            links[i] = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(state, String(fx[i].id) + "On", power[i]);
            power[i].onStateChange = [this, i] { knobs[i].s.setEnabled(power[i].getToggleState()); repaint(); };
            power[i].onStateChange();
        }
        setSize(875, 600);
    }
    ~Panel() override { setLookAndFeel(nullptr); }

    void paint(Graphics& g) override {
        g.setGradientFill(ColourGradient(Colour(0xff1d1230), 0, 0, Colour(0xff07060a), 0, 600, false));
        g.fillAll();
        g.setColour(neon); g.setFont(FontOptions(34.0f, Font::bold));
        g.drawText("XENOVOX", 16, 10, 260, 44, Justification::centredLeft);
        g.setFont(FontOptions(15.0f, Font::bold));
        for (int i = 0; i < N; ++i) {
            auto r = card(i).toFloat();
            g.setColour(panelCol); g.fillRoundedRectangle(r, 12);
            g.setColour(power[i].getToggleState() ? neon : dim); g.drawRoundedRectangle(r, 12, 1.5f);
            g.setColour(Colours::white);
            g.drawText(String(fx[i].name).toUpperCase(), card(i).getX() + 14, card(i).getY() + 16, 100, 34,
                       Justification::centredLeft);
        }
        static const char* labels[] = { "KEY", "SCALE", "RETUNE", "OUTPUT" };
        for (int i = 0; i < 4; ++i) g.drawText(labels[i], 130 + i * 180, 488, 90, 18, Justification::centred);
    }
};
