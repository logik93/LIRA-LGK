#include "DistrhoPlugin.hpp"
#include "Engine.hpp"
#include "Original.hpp"

START_NAMESPACE_DISTRHO
class Lira final : public Plugin {
    lgk::Engine synth;
    lgk::pd::Original original;
    float lastPreset=0;
    bool usingOriginal=false;
    int previousPulse=0;
    unsigned lampFrames=0;
public:
    Lira() : Plugin(lgk::Count,0,0) { synth.prepare(getSampleRate()); }
    const char* getLabel() const override { return "LyraLGK"; }
    const char* getMaker() const override { return "wavelogik"; }
    const char* getLicense() const override { return "MIT"; }
    uint32_t getVersion() const override { return d_version(2,0,1); }

    void initAudioPort(bool input, uint32_t index, AudioPort& port) override {
        port.groupId = kPortGroupStereo;
        Plugin::initAudioPort(input,index,port);
    }
    void initParameter(uint32_t index, Parameter& p) override {
        const auto& s = lgk::spec[index];
        p.name = s.name;
        p.symbol = s.symbol;
        p.unit = s.unit;
        p.hints = kParameterIsAutomatable;
        if(index==lgk::LfoLamp) p.hints=kParameterIsOutput;
        if(index==lgk::Finish || index==lgk::PresetSerial) p.hints=kParameterIsHidden;
        p.ranges = ParameterRanges(s.initial,s.low,s.high);
        if (s.stepped()) {
            p.hints |= kParameterIsInteger;
            if (s.high == 1) p.hints |= kParameterIsBoolean;
            p.enumValues.count = unsigned(s.high)+1;
            p.enumValues.restrictedMode = true;
            p.enumValues.values = new ParameterEnumerationValue[p.enumValues.count];
            for (unsigned i=0; i<p.enumValues.count; ++i)
                p.enumValues.values[i] = ParameterEnumerationValue(float(i),s.choices[i]);
        }
    }
    float getParameterValue(uint32_t i) const override { return synth.params[i]; }
    void setParameterValue(uint32_t i, float v) override { synth.params[i] = lgk::spec[i].limit(v); }
    void activate() override { sampleRateChanged(getSampleRate()); }
    void sampleRateChanged(double rate) override { synth.prepare(rate); original.prepare(int(rate)); }

    void run(const float**, float** outputs, uint32_t frames,
             const MidiEvent* events, uint32_t count) override {
        if(lastPreset!=synth.params[lgk::PresetSerial]) {
            lastPreset=synth.params[lgk::PresetSerial];
            synth.clearDelay();
            original.clearDelay();
        }
        bool selected=synth.params[lgk::Keys]==lgk::OriginalMode;
        if(usingOriginal && !selected) original.leave();
        if(selected!=usingOriginal) { previousPulse=0; lampFrames=0; }
        usingOriginal=selected;
        synth.beginBlock();
        uint32_t n = 0;
        for (uint32_t i=0; i<frames; ++i) {
            while (n<count && events[n].frame<=i) {
                const auto& e = events[n++];
                if(e.size!=3) continue;
                if(selected) original.midi(e.data[0],e.data[1],e.data[2]);
                else synth.midi(e.data[0],e.data[1],e.data[2]);
            }
            bool blink;
            if(selected) {
                original.process(synth.params,outputs[0][i],outputs[1][i]);
                blink=original.takeBlink();
            } else {
                synth.process(outputs[0][i], outputs[1][i]);
                const double signal=synth.lfoSignal();
                const int pulse=(signal>=1)-(signal<=-1);
                blink=pulse && pulse!=previousPulse;
                previousPulse=pulse;
            }
            if(blink) lampFrames=unsigned(getSampleRate()*0.05);
            else if(lampFrames) --lampFrames;
        }
        synth.params[lgk::LfoLamp]=lampFrames ? 1.f : 0.f;
    }
};
Plugin* createPlugin() { return new Lira; }
END_NAMESPACE_DISTRHO
