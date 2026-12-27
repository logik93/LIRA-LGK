#pragma once
#include <array>
#include <algorithm>
#include <cmath>

namespace lgk {
// Each group begins at its first member. Keep host indices stable.
enum Id : unsigned {
    Tune, Pad = Tune+8, Fast = Pad+8, Sharp = Fast+4, Mod = Sharp+4,
    Source = Mod+4, Pitch = Source+4, Hold = Pitch+2, Switch = Hold+2,
    Total, Vibrato, Quantize, Glide, RateA, RateB, Logic, Link,
    Time1, Time2, Feedback, DelayMix, Depth1, Depth2, DelaySource, Wave,
    Drive, DistMix, Volume, Finish, Keys, Units, Sensitivity, SmoothTuning, LfoLamp, PresetSerial, Count
};

struct Spec {
    const char* name;
    const char* symbol;
    float low, high, initial;
    const char* unit = "";
    const char* choices[6] = {};
    bool stepped() const { return choices[0] != nullptr; }
    float limit(float x) const {
        return std::clamp(stepped() ? std::round(x) : x, low, high);
    }
};
#define KNOB(name, n, value) {#name " " #n, #name #n, 0, 100, value, "%"}
#define BUTTON(name, n, value) {#name " " #n, #name #n, 0, 1, value, "", {"OFF","ON"}}
#define ROUTE(n) {"Source " #n, "Source" #n, 0, 2, 1, "", {"FM","OFF","LFO"}}
inline constexpr Spec spec[] = {
    {"Tune 1","Tune1",-16,93,33,"st"}, {"Tune 2","Tune2",-16,93,40,"st"},
    {"Tune 3","Tune3",7,109,45,"st"}, {"Tune 4","Tune4",9,107,52,"st"},
    {"Tune 5","Tune5",20,116.54f,57,"st"}, {"Tune 6","Tune6",20,116.54f,64,"st"},
    {"Tune 7","Tune7",33,126.24f,69,"st"}, {"Tune 8","Tune8",33,131.22f,76,"st"},
    BUTTON(Pad,1,0), BUTTON(Pad,2,0), BUTTON(Pad,3,0), BUTTON(Pad,4,0),
    BUTTON(Pad,5,0), BUTTON(Pad,6,0), BUTTON(Pad,7,0), BUTTON(Pad,8,0),
    BUTTON(Fast,12,1), BUTTON(Fast,34,1), BUTTON(Fast,56,1), BUTTON(Fast,78,1),
    KNOB(Sharp,12,0), KNOB(Sharp,34,0), KNOB(Sharp,56,0), KNOB(Sharp,78,0),
    KNOB(Mod,12,0), KNOB(Mod,34,0), KNOB(Mod,56,0), KNOB(Mod,78,0),
    ROUTE(12), ROUTE(34), ROUTE(56), ROUTE(78),
    {"Pitch 1234","PitchA",-24,24,0,"st"}, {"Pitch 5678","PitchB",-24,24,0,"st"},
    KNOB(Hold,1234,0), KNOB(Hold,5678,0),
    {"Switch","Switch",0,1,0,"",{"PAIR","RING"}},
    {"Total FB","TotalFB",0,1,0,"",{"LFO","TOTAL FB"}},
    {"Vibrato","Vibrato",0,1,0,"",{"OFF","ON"}},
    {"Quantize","Quantize",0,1,0,"",{"FREE","SNAP"}},
    {"Glide","Glide",1,250,16,"ms"},
    {"Rate A","RateA",0.02f,164.814f,0.42f,"Hz"}, {"Rate B","RateB",0.02f,164.814f,0.17f,"Hz"},
    {"Logic","Logic",0,1,0,"",{"AND","OR"}}, {"Link","Link",0,1,0,"",{"OFF","ON"}},
    {"Time 1","Time1",5,1600,370,"ms"}, {"Time 2","Time2",5,1600,540,"ms"},
    {"Feedback","Feedback",0,100,45,"%"}, {"Delay Mix","DelayMix",0,100,0,"%"},
    KNOB(Depth,1,0), KNOB(Depth,2,0),
    {"Delay Source","DelaySource",0,2,2,"",{"SELF","OFF","LFO"}},
    {"Wave","Wave",0,1,0,"",{"TRI","SQR"}},
    {"Drive","Drive",0,100,30,"%"}, {"Dist Mix","DistMix",0,100,20,"%"},
    {"Volume","Volume",0,100,70,"%"},
    {"Panel","Panel",0,5,2,"",{"WHITE","ROSE","BLACK","MINT","INDIGO","AMBER"}},
    {"MIDI mode","Keys",0,3,3,"",{"PADS","KEYS","UNISON","LIRA-8"}},
    {"Tune units","Units",0,1,0,"",{"HZ","SEMITONES"}},
    {"Mouse sensitivity","Sensitivity",0,2,1,"",{"FINE","SMOOTH","FAST"}},
    {"LIRA-8 tuning","SmoothTuning",0,1,1,"",{"CLASSIC","SMOOTH"}},
    {"Hyper LFO LED","LfoLamp",0,1,0},
    {"Preset serial","PresetSerial",0,65535,0}
};
#undef KNOB
#undef BUTTON
#undef ROUTE
static_assert(sizeof(spec)/sizeof(Spec)==Count);
using Values = std::array<float,Count>;
enum MidiMode { PadsMode, KeysMode, UnisonMode, OriginalMode };
inline int originalValue(unsigned id,float value) {
    const auto& s=spec[id];
    return s.stepped()?int(value):int(std::round(127*(value-s.low)/(s.high-s.low)));
}
inline bool fractional(unsigned id,const Values& v) {
    return v[SmoothTuning] && (id<Pad || id==Pitch || id==Pitch+1);
}
inline float patchValue(unsigned id,const Values& v) {
    if(!fractional(id,v)) return originalValue(id,v[id]);
    const auto& s=spec[id];
    return std::clamp(127.f*(v[id]-s.low)/(s.high-s.low),0.f,127.f);
}
inline float originalControl(unsigned id,double raw) {
    const auto& s=spec[id];
    return s.stepped()?raw:s.low+raw*(s.high-s.low)/127;
}
inline bool enabled(unsigned id, float mode) {
    if(mode==OriginalMode) return id!=Glide && id!=Units;
    if(mode!=PadsMode && ((id>=Pad && id<Fast) || (id>=Hold && id<Switch))) return false;
    return mode!=KeysMode || !(id<Pad || id==Pitch || id==Pitch+1 || id==Quantize || id==Units);
}
inline Values defaults() {
    Values p{};
    for (unsigned i=0; i<Count; ++i) p[i]=spec[i].initial;
    return p;
}
inline double note(const Values& p, unsigned i) {
    double n = double(p[Tune+i]) + p[Pitch+i/4];
    return p[Quantize] ? std::round(n) : n;
}
inline double hz(double n) { return 440.0 * std::exp2((n-69.0)/12.0); }
}
