#include <juce_audio_utils/juce_audio_utils.h>
#include <bitset>
using namespace juce;

// Memoria del e7: 512 presets de 128 bytes + 128 multis de 512 bytes
constexpr int memSize = 0x20000, cfgAddr = 0x20000;
struct Ctl { int cc, byte, cc2, byte2, x, y; const char* a; const char* b; };
static const Ctl ctl[] = {
 {76,54,-1,-1,103,134,"Rate",""},
 {62,60,67,55,103,255,"Rate","EG1 Mod"},
 {73,66,-1,-1,153,329,"Rate",""},
 {79,68,78,67,206,329,"Mod Wheel","Aftertouch"},
 {9,21,3,20,228,75,"Tune","Transpose"},
 {22,26,25,29,278,75,"LFO1 Mod","EG1 Mod"},
 {23,27,24,28,329,75,"LFO2 Mod","LFO3 Mod"},
 {15,23,-1,-1,228,135,"PW",""},
 {29,33,27,31,278,135,"EG1 PWM","LFO2 PWM"},
 {26,30,28,32,329,135,"LFO1 PWM","LFO3 PWM"},
 {31,35,30,34,228,196,"Tune","Transpose"},
 {39,40,42,43,278,196,"LFO1 Mod","EG1 Mod"},
 {40,41,41,42,329,196,"LFO2 Mod","LFO3 Mod"},
 {35,37,-1,-1,228,257,"PW",""},
 {46,47,44,45,278,257,"EG1 PWM","LFO2 PWM"},
 {43,44,45,46,329,257,"LFO1 PWM","LFO3 PWM"},
 {20,24,-1,-1,397,74,"OSC1",""},
 {21,25,-1,-1,449,74,"Sub1",""},
 {36,38,-1,-1,397,131,"OSC2",""},
 {37,39,-1,-1,449,131,"Sub2",""},
 {52,52,-1,-1,397,188,"Noise/Ext",""},
 {5,49,50,50,446,257,"Porta Time","Bend Range"},
 {74,70,-1,-1,525,84,"Cutoff",""},
 {89,76,86,73,594,76,"EG1 Mod","Vel EG1"},
 {90,77,-1,-1,643,76,"LFO1 Mod",""},
 {91,78,92,79,694,76,"LFO2 Mod","LFO3 Mod"},
 {71,71,-1,-1,567,136,"Resonance",""},
 {85,72,-1,-1,617,136,"Kbd Track",""},
 {88,75,87,74,670,136,"Mod Wheel","Aftertouch"},
 {103,82,11,108,763,76,"LFO1 Mod","Level"},
 {104,83,105,84,814,76,"LFO2 Mod","LFO3 Mod"},
 {93,80,10,123,763,136,"Kbd Track","Spread"},
 {94,81,119,124,814,136,"Vel EG2","Motion"},
 {7,-1,-1,-1,889,83,"Master Volume",""},
 {16,85,106,89,517,220,"Attack","Vel Mod"},
 {17,86,117,91,568,220,"Decay","Kbd Track"},
 {18,87,-1,-1,620,220,"Sustain",""},
 {19,88,107,90,672,220,"Release","Vel Mod"},
 {80,92,108,96,743,220,"Attack","Vel Mod"},
 {81,93,118,98,794,220,"Decay","Kbd Track"},
 {82,94,-1,-1,845,220,"Sustain",""},
 {83,95,109,97,896,220,"Release","Vel Mod"},
 {114,120,113,119,551,329,"Rate","Type"},
 {115,121,-1,-1,603,329,"Depth",""},
 {13,122,-1,-1,655,329,"Mix",""},
 {111,116,110,115,724,329,"Time","Type"},
 {112,117,-1,-1,775,329,"Feedback",""},
 {12,118,-1,-1,827,329,"Mix",""},
 };
struct Sw { int cc, byte, cc2, byte2, x, y; };
static const Sw sw[] = { {53,53,60,58,100,76}, {61,59,70,64,100,196}, {72,65,-1,-1,92,332}, {14,22,-1,-1,168,76}, {14,22,-1,-1,168,137}, {34,36,-1,-1,168,197}, {34,36,51,51,168,257}, {116,99,65,48,386,256} };
struct Sec { const char* name; int x, y, w, h; };
static const Sec secs[] = { {"LFO",79,31,60,264},{"OSCILLATORS",147,31,215,262},{"MIXER",369,31,111,196},{"",369,229,111,66},{"FILTER",487,31,241,141},{"AMPLIFIER",733,31,113,141},{"OUTPUT",851,31,75,99},{"VOICES",851,134,75,34},
 {"ENVELOPE GENERATOR 1",487,175,215,101},{"ENVELOPE GENERATOR 2",710,175,215,101},{"LFO3",79,298,162,70},{"PRESETS",248,298,264,70},{"CHORUS",521,283,165,84},{"DELAY",694,283,165,84} };
static int X(float px) { return roundToInt(27 + (px - 52) * 1.38f); }
static int Y(float py) { return roundToInt(100 + (py - 22) * 1.38f); }
static Rectangle<int> box(float cx, float cy, int w, int h) { return { X(cx) - w / 2, Y(cy) - h / 2, w, h }; }

struct Look : LookAndFeel_V4 {
    void drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) override {
        auto c = Point<float>(x + w * 0.5f, y + h * 0.5f); float R = jmin(w, h) * 0.5f, r = R * 0.76f;
        g.setColour(Colours::white.withAlpha(0.75f));
        for (int i = 0; i <= 10; ++i) { float a = a0 + (a1 - a0) * i / 10; g.drawLine({ c.getPointOnCircumference(R * 0.86f, a), c.getPointOnCircumference(R, a) }, 1.0f); }
        g.setColour(Colours::black.withAlpha(0.5f)); g.fillEllipse(c.x - r, c.y - r + 3, r * 2, r * 2);
        g.setGradientFill({ Colour(0xff4a4a4e), c.x - r, c.y - r, Colour(0xff0b0b0c), c.x + r, c.y + r, false }); g.fillEllipse(c.x - r, c.y - r, r * 2, r * 2);
        float a = a0 + pos * (a1 - a0);
        g.setColour(Colours::white.withAlpha(0.13f));
        for (int i = 0; i < 28; ++i) { float t = a + i * MathConstants<float>::twoPi / 28; g.drawLine({ c.getPointOnCircumference(r * 0.8f, t), c.getPointOnCircumference(r * 0.97f, t) }, 1.3f); }
        float k = r * 0.7f;
        g.setGradientFill({ Colour(0xff2e2e32), c.x, c.y - k, Colour(0xff161618), c.x, c.y + k, false }); g.fillEllipse(c.x - k, c.y - k, k * 2, k * 2);
        g.setColour(Colour(0xff8d8d92)); g.drawEllipse(c.x - k, c.y - k, k * 2, k * 2, 0.8f);
        g.setColour(Colours::white); g.drawLine({ c.getPointOnCircumference(r * 0.68f, a), c.getPointOnCircumference(r * 0.98f, a) }, 2.8f);
        g.setFont(FontOptions(12.0f, Font::bold));
        g.drawText(s.getProperties()["ok"] ? String((int) s.getValue()) : String("--"), Rectangle<float>(c.x - 16, c.y - 8, 32, 16), Justification::centred, false); }
    void drawButtonBackground(Graphics& g, Button& b, const Colour& col, bool over, bool down) override {
        if (col != Colours::black) { LookAndFeel_V4::drawButtonBackground(g, b, col, over, down); return; }
        auto r = b.getLocalBounds().toFloat().reduced(1);
        g.setColour(Colours::black); g.fillRoundedRectangle(r, 4);
        g.setGradientFill({ Colour(down ? 0xff1c1c1e : 0xff3c3c40), 0, r.getY(), Colour(0xff17171a), 0, r.getBottom(), false }); g.fillRoundedRectangle(r.reduced(3), 3);
        g.setColour(b.getToggleState() ? Colour(0xffff9a3c) : Colour(0xff6a6a70)); g.drawRoundedRectangle(r, 4, 1.0f); }
};

constexpr int ox = 10, oy = 100;

struct Proc : AudioProcessor, Timer {
    // parametros (uno por perilla) para Live, salida MIDI y MIDI learn
    std::array<AudioParameterInt*, 128> par {}; std::array<int, 128> last {};
    std::array<std::atomic<int>, 128> ccMap; std::atomic<int> learnCc { -1 };
    std::unique_ptr<MidiOutput> out; bool triedOut = false;
    std::function<void(int, int)> onParam; std::function<int()> onChannel;
    void addPar(int cc, const char* name) {
        if (cc < 0 || par[(size_t) cc] != nullptr) return;
        addParameter(par[(size_t) cc] = new AudioParameterInt(ParameterID { "cc" + String(cc), 1 }, String(name) + " (CC " + String(cc) + ")", 0, 127, 0));
    }
    void timerCallback() override {
        if (! out && ! triedOut && outId.isNotEmpty()) { triedOut = true; out = MidiOutput::openDevice(outId); }
        for (int cc = 0; cc < 128; ++cc) { auto* q = par[(size_t) cc]; if (q == nullptr || q->get() == last[(size_t) cc]) continue;
            int val = last[(size_t) cc] = q->get();
            if (out) out->sendMessageNow(MidiMessage::controllerEvent(onChannel ? onChannel() : channel, cc, val));
            if (onParam) onParam(cc, val); }
    }
    void learn(const MidiMessage& m) {
        if (! m.isController()) return;
        int src = m.getControllerNumber(), target = learnCc.exchange(-1);
        if (target >= 0) { for (auto& x : ccMap) if (x == target) x = -1; ccMap[(size_t) src] = target; }
        int to = ccMap[(size_t) src];
        if (to >= 0 && par[(size_t) to] != nullptr) par[(size_t) to]->setValueNotifyingHost(m.getControllerValue() / 127.0f);
    }
    String inId, outId; int channel = 1;
    std::vector<uint8> mem = std::vector<uint8>(memSize, 0), cfg = std::vector<uint8>(16, 0);
    std::bitset<memSize / 16> have; bool haveCfg = false;
    // notas sonando, para las luces de VOICES (llegan de la pista del DAW o de la entrada MIDI)
    std::atomic<uint64> held[2] {}, struck[2] {}; std::atomic<bool> sustain { false };
    void midi(const MidiMessage& m) {
        if (m.isNoteOnOrOff()) { int n = m.getNoteNumber(); auto bit = (uint64) 1 << (n & 63);
            if (m.isNoteOn()) { held[n >> 6] |= bit; struck[n >> 6] |= bit; } else held[n >> 6] &= ~bit; }
        else if (m.isController() && m.getControllerNumber() == 64) sustain = m.getControllerValue() >= 64;
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { held[0] = 0; held[1] = 0; sustain = false; }
    }
    Proc() : AudioProcessor(BusesProperties().withInput("In", AudioChannelSet::stereo()).withOutput("Out", AudioChannelSet::stereo())) {
        for (auto& x : ccMap) x = -1;
        for (auto& c : ctl) { addPar(c.cc, c.a); addPar(c.cc2, c.b); }
        startTimerHz(50);
    }
    const String getName() const override { return "E7 Editor"; }
    void prepareToPlay(double, int) override {}
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>&, MidiBuffer& b) override { for (const auto meta : b) if (meta.numBytes <= 3) { auto m = meta.getMessage(); midi(m); learn(m); } }
    double getTailLengthSeconds() const override { return 0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override;
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int, const String&) override {}
    void getStateInformation(MemoryBlock& m) override { MemoryOutputStream(m, false).writeText(inId + "\n" + outId + "\n" + String(channel) + "\n" + Base64::toBase64(mem.data(), mem.size()) + "\n" + String(have.to_string()) + "\n" + mapText(), false, false, nullptr); }
    void setStateInformation(const void* d, int n) override {
        auto a = StringArray::fromLines(String::fromUTF8((const char*) d, n)); inId = a[0]; outId = a[1]; channel = jlimit(1, 16, a[2].getIntValue());
        MemoryOutputStream o;
        if (a[4].length() == (int) have.size() && a[4].containsOnly("01") && Base64::convertFromBase64(o, a[3]) && o.getDataSize() == mem.size()) {
            std::memcpy(mem.data(), o.getData(), mem.size()); have = std::bitset<memSize / 16>(a[4].toStdString()); }
        auto t = StringArray::fromTokens(a[5], ",", "");
        if (t.size() == 128) for (int i = 0; i < 128; ++i) ccMap[(size_t) i] = jlimit(-1, 127, t[i].getIntValue()); }
    String mapText() const { StringArray t; for (auto& x : ccMap) t.add(String(x.load())); return t.joinIntoString(","); }
};

struct Encoder : Component {
    std::function<void(int)> step; int ref = 0, pos = 0; float wheel = 0;
    void turn(int d) { pos += d; repaint(); if (step) step(d); }
    void mouseDown(const MouseEvent&) override { ref = 0; }
    void mouseDrag(const MouseEvent& e) override { int now = (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 10;
        if (now != ref) { int d = now - ref; ref = now; turn(d); } }
    void mouseWheelMove(const MouseEvent&, const MouseWheelDetails& w) override { wheel += w.deltaY;
        if (std::abs(wheel) >= 0.1f) { turn(wheel > 0 ? 1 : -1); wheel = 0; } }
    void paint(Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(4); auto c = r.getCentre();
        g.setColour(Colour(0xff2e2e32)); g.fillEllipse(r); g.setColour(Colour(0xff8d8d92)); g.drawEllipse(r, 1.5f);
        g.setColour(Colours::white); auto dot = c.getPointOnCircumference(r.getWidth() * 0.32f, pos * 0.4f);
        g.fillEllipse(dot.x - 3, dot.y - 3, 6, 6); }
};

struct Editor : AudioProcessorEditor, MidiInputCallback, Thread, Timer {
    std::array<int, 7> voice { -1, -1, -1, -1, -1, -1, -1 }; std::array<bool, 7> lamp {}; int nextVoice = 0;
    Look look; Proc& p; std::unique_ptr<MidiInput> in; std::unique_ptr<MidiOutput>& out = p.out;
    ComboBox inBox, outBox, chBox, dumpBox; Label status, title;
    TextButton dump {"LEER DEL E7"}, save {"GUARDAR .SYX"}, load {"ABRIR .SYX"}, restore {"ENVIAR AL E7"};
    TextButton presetMode {"PRESET"}, multiMode {"MULTI"};
    OwnedArray<TextButton> slots, num, sws, keys; Component pad; OwnedArray<Slider> knobs; Encoder enc; TextButton shiftB {"Shift"}, bankB {"Bank/Save"}; Label oled;
    std::array<uint8, 128> v {}; std::bitset<128> known; bool autoRead = false, pending = false; std::atomic<int> otherSize { 0 }; bool shift = false; String typed; bool entering = false;
    Array<MidiDeviceInfo> ins = MidiInput::getAvailableDevices(), outs = MidiOutput::getAvailableDevices();
    std::unique_ptr<FileChooser> chooser;
    bool multi = false, writing = false; int bank = 0, sub = 0, slot = 0, part = 0, tab = 0;
    std::vector<int> jobs; CriticalSection lock; WaitableEvent got; std::vector<uint8> reply;

    Editor(Proc& pr) : AudioProcessorEditor(pr), Thread("e7"), p(pr) {
        for (auto* c : std::initializer_list<Component*>{ &inBox, &outBox, &chBox, &dumpBox, &status, &title, &dump, &save, &load, &restore, &presetMode, &multiMode }) addAndMakeVisible(c);
        for (int i = 0; i < ins.size(); ++i) inBox.addItem(ins[i].name, i + 1);
        for (int i = 0; i < outs.size(); ++i) outBox.addItem(outs[i].name, i + 1);
        for (int i = 1; i <= 16; ++i) chBox.addItem("Canal " + String(i), i);
        chBox.setSelectedId(p.channel); chBox.onChange = [this] { p.channel = chBox.getSelectedId(); };
        inBox.setTextWhenNothingSelected("Entrada MIDI"); outBox.setTextWhenNothingSelected("Salida MIDI");
        for (int i = 0; i < ins.size(); ++i) if (ins[i].identifier == p.inId) inBox.setSelectedId(i + 1, dontSendNotification);
        for (int i = 0; i < outs.size(); ++i) if (outs[i].identifier == p.outId) outBox.setSelectedId(i + 1, dontSendNotification);
        inBox.onChange = outBox.onChange = [this] { open(); };
        dumpBox.addItemList({ "Preset actual", "Banco actual", "Todos los presets", "Todos los multi", "TODO + configuracion" }, 1);
        dumpBox.setSelectedId(5);
        dump.onClick = [this] { startDump(); }; save.onClick = [this] { saveFile(); }; load.onClick = [this] { loadFile(); }; restore.onClick = [this] { confirmRestore(); };
        for (auto& c : ctl) {
            auto* k = knobs.add(new Slider(Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox)); addAndMakeVisible(k);
            k->setRange(0, 127, 1); k->setLookAndFeel(&look); k->addMouseListener(this, false); k->setBounds(box((float) c.x, (float) c.y, 60, 60));
            if (c.cc == 74 || c.cc == 7) k->setBounds(box((float) c.x, (float) c.y, 82, 82));
            k->onValueChange = [this, k, &c] { bool alt = shift && c.cc2 >= 0; control(alt ? c.cc2 : c.cc, (int) k->getValue());
                say(out ? String(alt ? c.b : c.a) + ": " + String((int) k->getValue()) + "  (canal " + String(channelNow()) + ")" : String("SIN SALIDA MIDI: no se envia nada")); };
        }
        for (int i = 0; i < 8; ++i) {
            auto* b = sws.add(new TextButton()); addAndMakeVisible(b); b->setBounds(box((float) sw[i].x, (float) sw[i].y, 36, 36)); b->onClick = [this, i] { toggle(i); };
            auto* n = num.add(new TextButton()); static const int nx[] = { 325,350,374,398,421,444,466,489 }; addAndMakeVisible(n); n->setBounds(box((float) nx[i], 338, 31, 40)); n->onClick = [this, i] { number(i); };
            auto* t = slots.add(new TextButton()); addAndMakeVisible(t); t->setBounds(10 + i * 160, 608, 156, 46); t->onClick = [this, i] { slot = i; select(); };
        }
        addAndMakeVisible(shiftB); shiftB.setBounds(box(265, 338, 31, 40)); shiftB.onClick = [this] { shift = ! shift; refresh(); repaint(); };
        addAndMakeVisible(bankB); bankB.setButtonText(""); shiftB.setButtonText(""); bankB.setBounds(box(290, 338, 31, 40));
        bankB.onClick = [this] { if (shift) { say("Guarda desde el panel del e7"); return; } showPad(true); };
        addAndMakeVisible(oled); oled.setBounds(536, 304, 80, 76); oled.setFont(FontOptions(13.0f, Font::bold)); oled.setBorderSize({ 1, 2, 1, 2 });
        oled.addMouseListener(this, false); oled.setMouseCursor(MouseCursor::PointingHandCursor); oled.setJustificationType(Justification::centred); oled.setMinimumHorizontalScale(0.6f);
        oled.setColour(Label::backgroundColourId, Colours::black); oled.setColour(Label::textColourId, Colour(0xffcfefff));
        for (auto* a : { &slots, &num }) for (auto* b : *a) b->setColour(TextButton::buttonOnColourId, Colour(0xffc2571a));
        for (auto* a : { &num, &sws }) for (auto* b : *a) { b->setLookAndFeel(&look); b->setColour(TextButton::buttonColourId, Colours::black); b->setColour(TextButton::buttonOnColourId, Colours::black); }
        for (auto* b : { &shiftB, &bankB }) { b->setLookAndFeel(&look); b->setColour(TextButton::buttonColourId, Colours::black); b->setColour(TextButton::buttonOnColourId, Colours::black); }
        addChildComponent(pad); pad.setBounds(624, 200, 180, 236); setWantsKeyboardFocus(true);
        for (int i = 0; i < 10; ++i) { // 1-8, borrar y cerrar
            auto* k = keys.add(new TextButton(i < 8 ? String(i + 1) : String(i == 8 ? "Borrar" : "Cerrar"))); pad.addAndMakeVisible(k);
            k->setBounds(i < 8 ? Rectangle<int>((i % 3) * 60, (i / 3) * 59, 58, 57) : Rectangle<int>(i == 8 ? 120 : 0, i == 8 ? 118 : 177, i == 8 ? 58 : 178, 57));
            k->setWantsKeyboardFocus(false); k->setColour(TextButton::buttonColourId, Colour(0xff2c2c33));
            k->onClick = [this, i] { if (i < 8) number(i); else if (i == 8) erase(); else showPad(false); };
        }
        inBox.setBounds(10, 8, 280, 40); outBox.setBounds(300, 8, 280, 40); chBox.setBounds(590, 8, 110, 40); status.setBounds(710, 8, 260, 40); title.setBounds(970, 8, 320, 40);
        dumpBox.setBounds(10, 54, 280, 40); dump.setBounds(300, 54, 190, 40); save.setBounds(500, 54, 190, 40); load.setBounds(700, 54, 190, 40); restore.setBounds(900, 54, 190, 40);
        addAndMakeVisible(enc); enc.setBounds(1110, 48, 50, 50); enc.step = [this](int d) { stepPreset(d); };
        p.onChannel = [this] { return channelNow(); };
        p.onParam = [this](int cc, int val) { v[(size_t) cc] = (uint8) val; known.set((size_t) cc); update(); };
        setSize(1300, 660); open(); refresh(); startTimerHz(30);
    }
    ~Editor() override { p.onParam = nullptr; p.onChannel = nullptr; stopTimer(); for (auto* k : knobs) k->setLookAndFeel(nullptr); for (auto* a : { &num, &sws }) for (auto* b : *a) b->setLookAndFeel(nullptr); shiftB.setLookAndFeel(nullptr); bankB.setLookAndFeel(nullptr); in.reset(); signalThreadShouldExit(); got.signal(); stopThread(2000); }

    // ---- luces de voces (7): simula el reparto a partir de las notas ----
    void timerCallback() override {
        uint64 on[2], hit[2];
        for (int i = 0; i < 2; ++i) { hit[i] = p.struck[i].exchange(0); on[i] = p.held[i].load() | hit[i]; }
        auto playing = [&on](int n) { return (on[n >> 6] >> (n & 63)) & 1; };
        std::array<bool, 7> now {};
        for (int k = 0; k < 7; ++k) if (voice[(size_t) k] >= 0 && ! playing(voice[(size_t) k]) && ! p.sustain) voice[(size_t) k] = -1;
        for (int n = 0; n < 128; ++n) if (playing(n) && std::find(voice.begin(), voice.end(), n) == voice.end()) {
            int k = 0; while (k < 7 && voice[(size_t) ((nextVoice + k) % 7)] >= 0) ++k;
            int use = (nextVoice + (k < 7 ? k : 0)) % 7; voice[(size_t) use] = n; nextVoice = (use + 1) % 7; }
        bool any = false; for (int k = 0; k < 7; ++k) { now[(size_t) k] = voice[(size_t) k] >= 0; any = any || now[(size_t) k]; }
        int mode = v[116]; // 16-47 mono, 48-79 unison
        if (mode >= 48 && mode < 80) now.fill(any); else if (mode >= 16 && mode < 48) { now.fill(false); now[0] = any; }
        if (now != lamp) { lamp = now; repaint(); }
    }

    // ---- teclado numerico: tocar la pantalla y marcar banco, sub y preset ----
    void mouseUp(const MouseEvent& e) override { if (e.eventComponent == &oled) showPad(! pad.isVisible()); }
    int knobCc(Component* c) const {
        for (int i = 0; i < knobs.size(); ++i) if (knobs[i] == c) return shift && ctl[i].cc2 >= 0 ? ctl[i].cc2 : ctl[i].cc;
        return -1;
    }
    void mouseDown(const MouseEvent& e) override {
        int cc = knobCc(e.eventComponent); if (cc < 0 || ! e.mods.isPopupMenu()) return;
        PopupMenu m; m.addItem(1, "MIDI Learn"); m.addItem(2, "Borrar asignacion");
        Component::SafePointer<Editor> safe(this);
        m.showMenuAsync(PopupMenu::Options().withParentComponent(this), [safe, cc](int r) {
            if (safe == nullptr) return;
            if (r == 1) { safe->p.learnCc = cc; safe->say("Move un control MIDI..."); }
            if (r == 2) { safe->p.learnCc = -1; for (auto& x : safe->p.ccMap) if (x == cc) x = -1; safe->say("Asignacion borrada"); } });
    }
    void mouseDoubleClick(const MouseEvent& e) override {
        int cc = knobCc(e.eventComponent); if (cc < 0 || e.mods.isPopupMenu()) return;
        auto* aw = new AlertWindow("Valor", "0 a 127", MessageBoxIconType::NoIcon);
        aw->addTextEditor("v", known[(size_t) cc] ? String((int) v[(size_t) cc]) : String());
        aw->getTextEditor("v")->setInputRestrictions(3, "0123456789");
        aw->addButton("OK", 1, KeyPress(KeyPress::returnKey)); aw->addButton("Cancelar", 0, KeyPress(KeyPress::escapeKey));
        addAndMakeVisible(aw); aw->centreWithSize(aw->getWidth(), aw->getHeight());
        Component::SafePointer<Editor> safe(this);
        aw->enterModalState(true, ModalCallbackFunction::create([safe, aw, cc](int ok) {
            auto t = aw->getTextEditorContents("v");
            if (ok && safe != nullptr && t.isNotEmpty()) { safe->control(cc, jlimit(0, 127, t.getIntValue())); safe->update(); } }), true);
        aw->getTextEditor("v")->grabKeyboardFocus(); aw->getTextEditor("v")->selectAll();
    }
    // encoder sin fin: recorre todos los presets (o multis)
    void stepPreset(int d) {
        int n = multi ? 128 : 512, i = (index() + d % n + n) % n;
        bank = i / 64; sub = (i / 8) % 8; slot = i % 8; select();
    }
    void showPad(bool on) {
        entering = on; typed.clear(); pad.setVisible(on);
        if (on) { pad.toFront(false); grabKeyboardFocus(); say("Marca 3 numeros (1 a 8)"); showTyped(); } else refresh();
    }
    void showTyped() {
        String t; for (int i = 0; i < 3; ++i) t << (i ? "." : "") << (i < typed.length() ? typed.substring(i, i + 1) : String("_"));
        oled.setText(String(multi ? "MULTI" : "PRESET") + "\n" + t, dontSendNotification);
    }
    void erase() { typed = typed.dropLastCharacters(1); showTyped(); }
    bool keyPressed(const KeyPress& k) override {
        int c = (int) k.getTextCharacter(), code = k.getKeyCode();
        for (int d = 1; d <= 8; ++d) if (c == '0' + d || code == KeyPress::numberPad0 + d) { number(d - 1); return true; }
        if (! entering) return false;
        if (code == KeyPress::backspaceKey) { erase(); return true; }
        if (code == KeyPress::escapeKey) { showPad(false); return true; }
        return false;
    }

    void open() {
        if (isThreadRunning()) return;
        in.reset(); out.reset(); int i = inBox.getSelectedId() - 1, o = outBox.getSelectedId() - 1;
        if (i >= 0) { p.inId = ins[i].identifier; in = MidiInput::openDevice(p.inId, this); if (in) in->start(); }
        if (o >= 0) { p.outId = outs[o].identifier; out = MidiOutput::openDevice(p.outId); }
        say(i < 0 || o < 0 ? "Elegi los puertos MIDI" : ! out ? "SALIDA OCUPADA: cerrala en el DAW" : ! in ? "ENTRADA OCUPADA: cerrala en el DAW" : "Puertos abiertos");
    }
    void say(const String& s) { status.setText(s, dontSendNotification); }
    int index() const { return bank * 64 + sub * 8 + slot; }
    int base(int i) const { return multi ? 0x10000 + i * 512 : i * 128; }
    int partBase() const { return base(index()) + (multi ? part * 128 : 0); }
    int channelNow() const { if (multi && p.have[(size_t) (partBase() + 113) / 16]) return 1 + (p.mem[(size_t) partBase() + 113] & 15); return p.channel; }
    String nameAt(int addr) const {
        if (! p.have[(size_t) addr / 16]) return "---";
        String s; for (int i = 0; i < 20; ++i) { int c = p.mem[(size_t) (addr + i)]; if (c >= 32 && c < 127) s << (char) c; } return s.trim();
    }

    // ---- transferencia: un bloque de 16 bytes por vez, con reintento ----
    static std::vector<uint8> message(int cmd, int addr) {
        return { 0, 0x21, 0x62, 1, 0x10, (uint8) cmd, (uint8) (addr & 127), (uint8) ((addr >> 7) & 127), (uint8) ((addr >> 14) & 127) }; }
    std::vector<uint8> writeBlock(int addr) const {
        auto d = message(0x0F, addr); for (int i = 0; i < 16; ++i) { auto b = p.mem[(size_t) (addr + i)]; d.push_back(b & 15); d.push_back(b >> 4); } return d; }
    void send(const std::vector<uint8>& d) { out->sendMessageNow(MidiMessage::createSysExMessage(d.data(), (int) d.size())); }
    bool exchange(const std::vector<uint8>& d) {
        for (int t = 0; t < 3 && ! threadShouldExit(); ++t) {
            { const ScopedLock l(lock); reply.clear(); } got.reset(); send(d);
            if (got.wait(600)) { const ScopedLock l(lock); if (reply.size() == 32) return true; }
        }
        return false;
    }
    void run() override {
        Component::SafePointer<Editor> safe(this);
        size_t n = 0; String result = "Listo";
        otherSize = 0;
        for (int addr : jobs) {
            if (threadShouldExit()) return;
            if (! exchange(writing ? writeBlock(addr) : message(0x0E, addr))) { result = otherSize > 0 ? "Llega SysEx de " + String(otherSize.load()) + " bytes, no el del e7" : "No llega nada del e7 (bloque " + String((int) n) + ")"; break; }
            if (writing) { auto sent = writeBlock(addr);
                if (! std::equal(reply.begin(), reply.end(), sent.begin() + 9)) { result = "Error de verificacion"; break; } }
            else { const ScopedLock l(lock);
                for (int i = 0; i < 16; ++i) { auto b = (uint8) (reply[(size_t) i * 2] | (reply[(size_t) i * 2 + 1] << 4));
                    if (addr == cfgAddr) p.cfg[(size_t) i] = b; else p.mem[(size_t) (addr + i)] = b; }
                if (addr == cfgAddr) p.haveCfg = true; else p.have[(size_t) addr / 16] = true; }
            if (++n % 64 == 0) { auto msg = String((int) (100 * n / jobs.size())) + " %";
                MessageManager::callAsync([safe, msg] { if (safe) { safe->say(msg); safe->refreshNames(); } }); }
        }
        MessageManager::callAsync([safe, result] { if (safe) { safe->say(result); safe->refresh();
            if (safe->wantCfg) { safe->wantCfg = false; safe->stopThread(500); if (result == "Listo") safe->showConfig(); }
            if (safe->pending) { safe->pending = false; safe->stopThread(500); safe->select(); } } });
    }
    void handleIncomingMidiMessage(MidiInput*, const MidiMessage& m) override {
        if (m.isSysEx()) { if (m.getSysExDataSize() != 32) { otherSize = m.getSysExDataSize(); return; } // eco u otro equipo: seguir esperando
            const ScopedLock l(lock); reply.assign(m.getSysExData(), m.getSysExData() + m.getSysExDataSize()); got.signal(); return; }
        p.midi(m);
        if (! m.isController()) return;
        Component::SafePointer<Editor> safe(this); int cc = m.getControllerNumber(), v = m.getControllerValue(), ch = m.getChannel();
        MessageManager::callAsync([safe, cc, v, ch] { if (safe && ch == safe->channelNow())
            { safe->v[(size_t) cc] = (uint8) v; safe->known.set((size_t) cc); safe->update(); } });
    }
    void add(int from, int len) { for (int a = from; a < from + len; a += 16) jobs.push_back(a); }
    bool ready() { if (isThreadRunning()) { say("Espera a que termine"); return false; } if (! in || ! out) { say("Elegi los puertos MIDI"); return false; } return true; }
    void startDump() {
        if (! ready()) return;
        jobs.clear(); writing = false; autoRead = false; int s = dumpBox.getSelectedId(), size = multi ? 512 : 128;
        if (s == 1) add(base(index()), size);
        if (s == 2) add(base(bank * 64), 64 * size);
        if (s == 3 || s == 5) add(0, 0x10000);
        if (s == 4 || s == 5) add(0x10000, 0x10000);
        if (s == 5) jobs.push_back(cfgAddr);
        say("Leyendo..."); startThread();
    }
    void confirmRestore() {
        if (! ready()) return;
        if (p.have.none()) { say("Primero abri un .syx"); return; }
        Component::SafePointer<Editor> safe(this);
        AlertWindow::showOkCancelBox(MessageBoxIconType::WarningIcon, "Enviar al e7",
            "Se sobrescriben en el e7 todas las memorias cargadas en el editor (incluso las bloqueadas). Haz un respaldo antes.", "Enviar", "Cancelar", this,
            ModalCallbackFunction::create([safe](int ok) { if (ok && safe && safe->ready()) {
                safe->jobs.clear(); safe->writing = true; safe->autoRead = false;
                for (int a = 0; a < memSize; a += 16) if (safe->p.have[(size_t) a / 16]) safe->jobs.push_back(a);
                safe->say("Enviando..."); safe->startThread(); } }));
    }
    void saveFile() {
        if (isThreadRunning() || p.have.none()) { say("Primero lee memorias del e7"); return; }
        chooser = std::make_unique<FileChooser>("Guardar", File::getSpecialLocation(File::userDocumentsDirectory).getChildFile("e7-respaldo.syx"), "*.syx");
        chooser->launchAsync(FileBrowserComponent::saveMode | FileBrowserComponent::warnAboutOverwriting, [this](const FileChooser& c) {
            if (c.getResult() == File()) return;
            MemoryOutputStream o;
            auto put = [&o](const std::vector<uint8>& d) { o.writeByte((char) 0xF0); o.write(d.data(), d.size()); o.writeByte((char) 0xF7); };
            for (int a = 0; a < memSize; a += 16) if (p.have[(size_t) a / 16]) put(writeBlock(a));
            if (p.haveCfg) put({ 0, 0x21, 0x62, 1, 0x10, 0x0D, p.cfg[0], p.cfg[1], p.cfg[2], p.cfg[3], p.cfg[4], 0, 0 });
            say(c.getResult().replaceWithData(o.getData(), o.getDataSize()) ? "Archivo guardado" : "No se pudo guardar"); });
    }
    void loadFile() {
        if (isThreadRunning()) return;
        chooser = std::make_unique<FileChooser>("Abrir", File(), "*.syx");
        chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this](const FileChooser& c) {
            MemoryBlock m; if (! c.getResult().loadFileAsData(m)) return;
            auto* d = (const uint8*) m.getData(); int count = 0; p.have.reset(); known.reset();
            for (size_t i = 0; i + 43 <= m.getSize(); ++i) if (d[i] == 0xF0 && d[i + 2] == 0x21 && d[i + 3] == 0x62 && d[i + 6] == 0x0F && d[i + 42] == 0xF7) {
                int a = d[i + 7] | (d[i + 8] << 7) | (d[i + 9] << 14);
                if (a < 0 || a > memSize - 16 || a % 16) continue;
                for (int k = 0; k < 16; ++k) p.mem[(size_t) (a + k)] = (uint8) (d[i + 10 + k * 2] | (d[i + 11 + k * 2] << 4));
                p.have[(size_t) a / 16] = true; ++count; }
            say(count ? "Archivo abierto" : "El archivo no tiene memorias compatibles"); refresh(); });
    }

    // ---- interfaz ----
    void control(int cc, int value) { v[(size_t) cc] = (uint8) value; known.set((size_t) cc); if (out) out->sendMessageNow(MidiMessage::controllerEvent(channelNow(), cc, value));
        if (auto* q = p.par[(size_t) cc]) { p.last[(size_t) cc] = value; q->beginChangeGesture(); q->setValueNotifyingHost(value / 127.0f); q->endChangeGesture(); } }
    void toggle(int i) {
        auto& s = sw[i]; bool alt = shift && s.cc2 >= 0; int cc = alt ? s.cc2 : s.cc, x = v[(size_t) cc], n = x;
        if (i < 2) n = alt ? ((x / 16 + 1) % 6) * 16 + 8 : ((jmin(x / 16, 4) + 1) % 5) * 16 + 8;
        else if (i == 2) n = ((x / 32 + 1) % 4) * 32 + 16;
        else if (i == 3 || i == 5) n = (x & 64) | (((x / 16 + 1) % 4) * 16 + 8);
        else if (i == 4 || (i == 6 && ! alt)) n = x ^ 64;
        else if (alt) n = x < 64 ? 127 : 0;
        else n = ((jmin(x / 16, 4) + 1) % 5) * 16 + 8;
        control(cc, n); update();
    }
    void number(int i) {
        if (entering) { typed << (i + 1); say("Banco " + typed); showTyped(); if (typed.length() == 3) { entering = false; pad.setVisible(false);
                bank = (typed[0] - '1') % (multi ? 2 : 8); sub = typed[1] - '1'; slot = typed[2] - '1'; select(); } return; }
        if (shift) { shift = false;
            if (i < 4 && multi) part = i;
            else if (i == 5) { multi = true; bank %= 2; select(); return; }
            else if (i == 6) { multi = false; select(); return; }
            else if (i == 4 || i == 7) { refresh(); repaint(); openConfig(); return; }
            refresh(); repaint(); return; }
        slot = i; select();
    }
    // ---- configuracion global (lo que la documentacion MIDI del e7 permite leer y escribir) ----
    bool wantCfg = false;
    void openConfig() {
        if (! ready()) return;
        jobs.clear(); jobs.push_back(cfgAddr); writing = false; autoRead = false; wantCfg = true;
        say("Leyendo configuracion..."); startThread();
    }
    void showConfig() {
        auto* aw = new AlertWindow("Configuracion del e7", "MPE no se puede leer: elegilo antes de enviar.", MessageBoxIconType::NoIcon);
        StringArray rx, tx, num8, num16;
        for (int i = 1; i <= 16; ++i) rx.add(String(i));
        tx = rx; rx.add("Omni"); tx.add("Apagado");
        for (int i = 0; i < 16; ++i) { if (i < 8) num8.add(String(i)); num16.add(String(i)); }
        const char* ids[] = { "rx", "tx", "filter", "thru", "clock", "mpe" };
        const char* names[] = { "Canal de recepcion", "Canal de transmision", "Filtro MIDI (0-7)", "Soft Thru (0-15)", "Clock", "MPE" };
        const StringArray items[] = { rx, tx, num8, num16, { "MIDI", "USB" }, { "Desactivado", "Activado" } };
        for (int i = 0; i < 6; ++i) { aw->addComboBox(ids[i], items[i], names[i]);
            aw->getComboBoxComponent(ids[i])->setSelectedItemIndex(i < 5 ? jmin((int) p.cfg[(size_t) i], items[i].size() - 1) : 0); }
        aw->addButton("Enviar al e7", 1); aw->addButton("Cancelar", 0);
        addAndMakeVisible(aw); aw->centreWithSize(aw->getWidth(), aw->getHeight());
        Component::SafePointer<Editor> safe(this);
        aw->enterModalState(true, ModalCallbackFunction::create([safe, aw](int ok) {
            if (! ok || safe == nullptr || ! safe->ready()) return;
            const char* k[] = { "rx", "tx", "filter", "thru", "clock", "mpe" };
            std::vector<uint8> d { 0, 0x21, 0x62, 1, 0x10, 0x0D };
            for (int i = 0; i < 6; ++i) d.push_back((uint8) aw->getComboBoxComponent(k[i])->getSelectedItemIndex());
            d.push_back(0); safe->send(d);
            for (int i = 0; i < 5; ++i) safe->p.cfg[(size_t) i] = d[(size_t) (6 + i)];
            if (d[6] < 16) safe->chBox.setSelectedId(d[6] + 1);
            safe->say("Configuracion enviada"); }), true);
    }
    void select() {
        known.reset();
        const bool busy = isThreadRunning();
        if (busy && autoRead) pending = true;
        if (out && (! busy || autoRead)) { int i = index();
            out->sendMessageNow(MidiMessage::controllerEvent(p.channel, 0, multi ? 1 : 0));
            out->sendMessageNow(MidiMessage::controllerEvent(p.channel, 32, multi ? 0 : i / 128));
            out->sendMessageNow(MidiMessage::programChange(p.channel, i % 128)); }
        refresh(); repaint();
        if (in && out && ! busy) { jobs.clear(); writing = false; autoRead = true;
            for (int s = 0; s < 8; ++s) { int a = base(bank * 64 + sub * 8 + s); if (! p.have[(size_t) a / 16]) add(a, 32); }
            add(base(index()), multi ? 512 : 128); startThread(); }
    }
    void refreshNames() {
        const ScopedLock l(lock);
        String addr = String(bank + 1) + "." + String(sub + 1) + ".";
        for (int s = 0; s < 8; ++s) { slots[s]->setButtonText(addr + String(s + 1) + "\n" + nameAt(base(bank * 64 + sub * 8 + s))); slots[s]->setToggleState(s == slot, dontSendNotification); num[s]->setToggleState(s == slot, dontSendNotification); }
        auto head = String(multi ? "MULTI " : "PRESET ") + addr + String(slot + 1) + (multi ? "  P" + String(part + 1) : String());
        if (entering) showTyped(); else oled.setText(head + "\n" + nameAt(base(index())), dontSendNotification);
        title.setText(head + "  " + nameAt(base(index())), dontSendNotification);
    }
    void update() {
        for (int i = 0; i < numElementsInArray(ctl); ++i) { auto cc = (size_t) (shift && ctl[i].cc2 >= 0 ? ctl[i].cc2 : ctl[i].cc);
            knobs[i]->getProperties().set("ok", (bool) known[cc]); knobs[i]->setValue(v[cc], dontSendNotification); knobs[i]->repaint(); }
        repaint();
    }
    void refresh() {
        refreshNames(); shiftB.setToggleState(shift, dontSendNotification);
        auto load = [this](int cc, int byte) { if (cc < 0 || byte < 0) return; int a = (byte >= 115 && byte <= 124 ? base(index()) : partBase()) + byte; if (p.have[(size_t) a / 16]) { v[(size_t) cc] = (uint8) (p.mem[(size_t) a] & 127); known.set((size_t) cc); } };
        for (auto& c : ctl) { load(c.cc, c.byte); load(c.cc2, c.byte2); }
        for (auto& c : sw) { load(c.cc, c.byte); load(c.cc2, c.byte2); }
        update();
    }
    static void led(Graphics& g, float px, float py, bool on) {
        float x = (float) X(px), y = (float) Y(py);
        if (on) { g.setColour(Colour(0x55ff2a1a)); g.fillEllipse(x - 8, y - 8, 16, 16); }
        g.setColour(on ? Colour(0xffff3b2a) : Colour(0xff4a1512)); g.fillEllipse(x - 4, y - 4, 8, 8); }
    static void wave(Graphics& g, float px, float py, int type) { // 0 tri, 1 saw-tri, 2 saw, 3 bajada, 4 pulso, 5 S&H
        static const float pts[6][10] = { {0,1,.5f,0,1,1,1,1,1,1}, {0,1,.75f,0,1,1,1,1,1,1}, {0,1,1,0,1,1,1,1,1,1}, {0,0,1,1,1,0,1,0,1,0}, {0,1,0,0,.5f,0,.5f,1,1,1}, {0,.7f,.3f,.2f,.55f,1,.8f,0,1,.6f} };
        Path p; float x = (float) X(px) - 6, y = (float) Y(py) - 4;
        for (int i = 0; i < 10; i += 2) { auto a = x + 12 * pts[type][i], b = y + 8 * pts[type][i + 1]; if (i == 0) p.startNewSubPath(a, b); else p.lineTo(a, b); }
        g.setColour(Colours::white); g.strokePath(p, PathStrokeType(1.1f)); }
    void tag(Graphics& g, const String& text, int cx, int y, bool inverted, bool active) {
        int w = jmin(92, (int) text.length() * 6 + 8); Rectangle<int> r(cx - w / 2, y, w, 12);
        if (inverted) { g.setColour(active ? Colour(0xffff9a3c) : Colours::white); g.fillRoundedRectangle(r.toFloat(), 2); }
        g.setColour(inverted ? Colours::black : Colours::white); g.drawFittedText(text, r.expanded(3, 0), Justification::centred, 1); }
    void paint(Graphics& g) override {
        g.fillAll(Colour(0xff15171b));
        for (int x : { 0, 1272 }) { g.setGradientFill({ Colour(0xff9a4a22), (float) x, 100, Colour(0xff4d1f0d), (float) x + 28, 590, false }); g.fillRoundedRectangle((float) x, 96, 28, 500, 8); }
        g.setGradientFill({ Colour(0xff262629), 0, 100, Colour(0xff151517), 0, 592, false }); g.fillRect(27, 100, 1246, 492);
        for (auto& s : secs) { Rectangle<int> r(X((float) s.x), Y((float) s.y), roundToInt(s.w * 1.38f), roundToInt(s.h * 1.38f));
            g.setColour(Colours::white.withAlpha(0.85f)); g.drawRoundedRectangle(r.toFloat(), 7, 1.4f);
            g.setFont(15.0f); g.drawText(s.name, r.getX(), r.getY() + 3, r.getWidth(), 16, Justification::centred); }
        g.setFont(FontOptions(10.5f, Font::bold));
        for (auto& c : ctl) { bool big = c.cc == 74 || c.cc == 7; int cx = X((float) c.x), y = Y((float) c.y) + (big ? 42 : 29);
            tag(g, c.a, cx, y, false, false); if (c.cc2 >= 0) tag(g, c.b, cx, y + 12, true, shift); }
        auto at = [this](int cc) { return (int) v[(size_t) cc]; };
        for (int n = 0; n < 2; ++n) { float y0 = n ? 179.0f : 59.0f; int sel = jmin(4, at(sw[n].cc) / 16); const int sh[] = { 0, 2, 3, 4, 5 };
            for (int i = 0; i < 5; ++i) { led(g, 118, y0 + i * 9, i == sel); wave(g, 130, y0 + i * 9, sh[i]); }
            tag(g, "Wave shape", X(100), Y(n ? 213.0f : 93.0f), false, false); tag(g, "Mode", X(100), Y(n ? 213.0f : 93.0f) + 13, true, shift);
            g.setColour(Colours::white); g.drawText("LFO " + String(n + 1), X(80), Y(n ? 167.0f : 47.0f), 50, 14, Justification::centred); }
        { const int sh[] = { 0, 2, 3, 4 }; for (int i = 0; i < 4; ++i) { led(g, 111, 318.0f + i * 10, i == at(72) / 32); wave(g, 124, 318.0f + i * 10, sh[i]); } tag(g, "Wave shape", X(94), Y(352), false, false); }
        for (int n = 0; n < 2; ++n) { float y0 = n ? 186.0f : 65.0f; int val = at(n ? 34 : 14);
            for (int i = 0; i < 3; ++i) { led(g, 187, y0 + i * 11, ((val / 16) & 3) == i); wave(g, 199, y0 + i * 11, i); }
            led(g, 187, n ? 257.0f : 137.0f, (val & 64) != 0); wave(g, 199, n ? 257.0f : 137.0f, 4);
            g.setColour(Colours::white); g.drawText("OSC " + String(n + 1), X(150), Y(n ? 167.0f : 47.0f), 50, 14, Justification::centred); }
        tag(g, "Autotuning", X(168), Y(152), true, false); tag(g, "Sync", X(168), Y(272), true, shift);
        const char* poly[] = { "Poly", "ST", "MT", "Unison" }; int m = jmin(3, at(116) / 16);
        for (int i = 0; i < 4; ++i) { led(g, 404, 240.0f + i * 11, i == m); g.setColour(Colours::white); g.drawText(poly[i], X(410), Y(240.0f + i * 11) - 6, 50, 12, Justification::centredLeft); }
        tag(g, "Mode", X(386), Y(271), false, false);
        const char* under[] = { "P1", "P2", "P3", "P4", "Menu", "Multi", "Panel", "Config" }; const int nx[] = { 325,350,374,398,421,444,466,489 };
        for (int i = 0; i < 8; ++i) { led(g, (float) nx[i], 318, i == slot); g.setFont(FontOptions(i < 4 ? 10.5f : 9.0f, Font::bold)); tag(g, under[i], X((float) nx[i]), Y(353) + (i == 5 || i == 7 ? 12 : 0), true, shift); g.setColour(Colours::white); g.drawText(String(i + 1), X((float) nx[i]) - 18, Y(318) - 6, 10, 12, Justification::centred); }
        led(g, 265, 318, shift); tag(g, "Shift", X(265), Y(353), true, shift); tag(g, "Bank", X(290), Y(353), false, false);
        for (int i = 0; i < 7; ++i) led(g, 859.0f + i * 10, 158, lamp[(size_t) i]);
        g.setColour(Colours::white); g.setFont(FontOptions(30.0f, Font::bold)); g.drawText("e7", X(858), Y(318), 110, 40, Justification::centred);
    }
};
AudioProcessorEditor* Proc::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
