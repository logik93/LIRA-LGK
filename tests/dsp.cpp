#include "../Engine.hpp"
#include "../Factory.hpp"
#include <cassert>
#include <iostream>

using namespace lgk;

static void glideTest(double rate) {
    Engine e;
    e.prepare(rate);
    float l,r;
    for (unsigned i=0; i<8; ++i) e.params[Tune+i]+=12;
    e.beginBlock();
    double previous=e.pitch(0);
    int samples=int(0.016*rate);
    for (int k=0; k<samples; ++k) {
        e.process(l,r);
        assert(e.pitch(0)>previous && e.pitch(0)-previous<0.018);
        previous=e.pitch(0);
        if (k%17==0) e.beginBlock();
    }
    for (unsigned i=0; i<8; ++i) {
        double expected=spec[Tune+i].initial+12*(1-std::exp(-samples/(rate*0.016)));
        assert(std::abs(e.pitch(i)-expected)<1e-6);
    }
    e.params[Tune]=45.01f;
    e.beginBlock();
    for(int k=0;k<rate*0.5;++k) e.process(l,r);
    assert(std::abs(e.pitch(0)-45.01)<0.00001);
    e.params[Quantize]=1;
    e.beginBlock();
    for(int k=0;k<rate*0.5;++k) e.process(l,r);
    assert(std::abs(e.pitch(0)-45)<0.00001);
    std::cout << rate << " Hz: glide, one cent and quantization OK\n";
}

static void continuityTest() {
    Voice v{0.35,57,1};
    double previous=v.process(57,0.001,1,0,48000);
    for(int i=0; i<48000; ++i) {
        double x=v.process(i%2000<1000 ? 69:45,0.001,1,0,48000);
        // A full pulse reversal spans 2 units before triangle gain.
        assert(std::abs(x-previous)<=2*2.65*(1-std::exp(-tau*110./48000))+1e-9);
        previous=x;
    }
}

static void stressTest() {
    Engine e;
    e.prepare(48000);
    float l,r;
    for(unsigned i=0; i<Count; ++i) e.params[i]=spec[i].high;
    for(int k=0; k<192000; ++k) {
        if (k%4096==0) {
            for(unsigned i=0; i<4; ++i) e.params[Source+i]=(k/4096+i)%3;
            e.params[DelaySource]=(k/4096)%3;
            e.params[Time1]= k%8192 ? 1600:5;
            e.beginBlock();
        }
        e.process(l,r);
        assert(std::abs(l)<=1 && std::abs(r)<=1);
    }
}

static void midiTest() {
    Engine e;
    e.params[Keys]=PadsMode;
    e.prepare(44100);
    float l,r;
    e.midi(144,35,127);
    e.process(l,r);
    assert(l==0 && r==0);
    for(unsigned key=36; key<=43; ++key) {
        e.midi(144,key,127);
        e.midi(145,key,127);
        e.midi(144,key,0);
        double energy=0;
        for(int i=0; i<10000; ++i) { e.process(l,r); energy+=l*l+r*r; }
        assert(energy>10);
        e.midi(177,123,0);
        for(int i=0; i<22050; ++i) e.process(l,r);
        assert(std::abs(l)+std::abs(r)<1e-7);
    }
}

static void keyboardTest() {
    Engine e;
    e.params[Keys]=1;
    e.prepare(48000);
    float l,r;
    for(int k=0;k<8;++k) {
        e.midi(144,60+k,110);
        e.beginBlock();
        e.process(l,r);
        assert(e.pitch(k)==60+k);
    }
    for(int i=0;i<5000;++i) e.process(l,r);
    e.midi(144,80,127);
    e.midi(128,60,0);
    for(int i=0;i<24000;++i) e.process(l,r);
    assert(std::abs(e.pitch(0)-80)<1e-5);
    e.midi(176,123,0);
    for(int i=0;i<24000;++i) e.process(l,r);
    assert(std::abs(l)+std::abs(r)<1e-7);
    e.params[Keys]=0;
    e.beginBlock();
    e.midi(144,36,127);
    for(int i=0;i<24000;++i) e.process(l,r);
    assert(std::abs(e.pitch(0)-33)<1e-5);
}

static void unisonTest() {
    Engine e;
    float l,r;
    e.params[Keys]=UnisonMode;
    e.params[Pitch]=1.25f;
    e.params[Tune+7]=69.125f;
    e.params[Hold]=100;
    e.params[Pad+5]=1;
    e.prepare(48000);
    e.process(l,r);
    assert(l==0 && r==0);

    auto settle=[&](int transpose) {
        for(int block=0;block<100;++block) {
            e.beginBlock();
            for(int i=0;i<256;++i) e.process(l,r);
        }
        for(unsigned i=0;i<8;++i)
            assert(std::abs(e.pitch(i)-note(e.params,i)-transpose)<1e-6);
    };
    e.midi(0x90,60,90);
    settle(0);
    e.midi(0x91,67,127);
    e.process(l,r);
    assert(e.pitch(0)>34.25 && e.pitch(0)<34.27);
    settle(7);
    e.midi(0x90,72,80);
    settle(12);
    e.midi(0x90,72,0);
    settle(7);
    e.midi(0xb1,123,0);
    settle(0);
    e.params[Tune+3]+=0.55f;
    e.midi(0x90,57,85);
    e.midi(0x80,60,0);
    settle(-3);
    e.midi(0x80,57,0);
    settle(-3);
    assert(std::abs(l)+std::abs(r)<1e-6);

    e.midi(0x90,64,127);
    e.params[Keys]=KeysMode;
    e.beginBlock();
    e.params[Keys]=UnisonMode;
    e.beginBlock();
    e.midi(0x90,72,127);
    e.midi(0x80,72,0);
    e.process(l,r);
    assert(std::abs(l)+std::abs(r)<1e-6);
    for(unsigned i=0;i<8;++i) {
        assert(!enabled(Tune+i,KeysMode) && enabled(Tune+i,UnisonMode));
        assert(!enabled(Pad+i,UnisonMode) && enabled(Pad+i,PadsMode));
    }
    assert(!enabled(Pitch,KeysMode) && enabled(Pitch,UnisonMode));
    assert(!enabled(Hold,UnisonMode) && enabled(Volume,KeysMode));
    std::cout << "Unison, legato, priority, mode changes and control availability OK\n";
}

static void factoryTest() {
    for (const auto& patch : factory) {
        Engine e;
        e.params=patch.sound();
        for(unsigned i=0;i<Count;++i)
            assert(spec[i].limit(e.params[i])==e.params[i]);
        e.prepare(48000);
        float l,r;
        for(int i=0;i<512;++i) {
            e.process(l,r);
            assert(l==0 && r==0);
        }
        e.params[Keys]=UnisonMode;
        e.beginBlock();
        e.midi(144,60,110);
        double energy=0;
        for(int i=0;i<96000;++i) {
            e.process(l,r);
            assert(std::abs(l)<=1 && std::abs(r)<=1);
            energy+=l*l+r*r;
        }
        assert(energy>1);
        std::cout << patch.name << " OK\n";
    }
}

static void referenceTest() {
    // Measured in Pure Data at 48 kHz, see docs/Comparison.md.
    for(int square=0;square<=1;++square) {
        Voice voice{0,69,1};
        double sum=0,squares=0;
        for(int i=0;i<48000;++i) {
            double x=voice.process(69,1-std::exp(-1/1114.56),1,square,48000);
            if(i>=24000) { sum+=x; squares+=x*x; }
        }
        double mean=sum/24000;
        double deviation=std::sqrt(squares/24000-mean*mean);
        assert(std::abs(deviation-(square?0.583767:0.580766))<0.00001);
    }
    Hyper h;
    h.b=0.5;
    h.tick(0,0,0,0);
    assert(h.voices==-1 && h.square==0 && h.tri==0);
    h.tick(0,0.1,1,1);
    assert(h.voices==0 && std::abs(h.b-0.65)<1e-10);
    Engine e;
    e.params[Tune]=57;
    e.params[Glide]=23.22f;
    e.prepare(48000);
    e.params[Tune]=69;
    e.beginBlock();
    float l,r;
    for(int i=0;i<1115;++i) e.process(l,r);
    assert(std::abs(hz(e.pitch(0))-341)<0.01);
}

int main() {
    referenceTest();
    factoryTest();
    unisonTest();
    keyboardTest();
    for(double rate : {44100.,48000.,96000.,192000.}) glideTest(rate);
    continuityTest();
    midiTest();
    stressTest();
    std::cout << "Phase continuity, MIDI and feedback stress OK\n";
}
