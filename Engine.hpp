#pragma once
#include "Parameters.hpp"
#include <vector>

namespace lgk {
inline double wrap(double phase) { return phase - std::floor(phase); }
inline double triangle(double phase) { return 1 - 4*std::abs(phase - 0.5); }

// Polynomial corrections for value steps (square) and slope steps (triangle).
inline double corner(double phase, double step, bool slope) {
    double x = std::min(phase, 1-phase);
    if (x >= step) return 0;
    double u = 1 - x/step;
    if (slope) return (4.0/3)*step*u*u*u;
    return phase < 0.5 ? -u*u : u*u;
}

struct Voice {
    double phase = 0, pitch = 0, level = 0;
    double process(double target, double glide, double fm, double sharp, double rate) {
        // Only the semitone target slews. FM remains audio-rate and the phase
        // accumulator survives parameter edits, note gates and block boundaries.
        pitch += (target-pitch)*glide;
        double dt = std::clamp(hz(pitch)*fm/rate, 1e-8, 0.45);
        double tri = triangle(phase) + corner(phase,dt,true)
                   - corner(wrap(phase+0.5),dt,true);
        double sq = (phase >= 0.25 && phase < 0.75 ? 1 : -1)
                  + corner(wrap(phase+0.75),dt,false) - corner(wrap(phase+0.25),dt,false);
        phase = wrap(phase + dt);
        return (tri + sharp*(0.78*sq-tri))*level;
    }
};

struct Tap {
    std::vector<float> memory;
    unsigned head = 0;
    double last = 0, offset = 0;
    void reset(double rate) {
        memory.assign(size_t(rate*2)+4, 0);
        head = 0;
        last = offset = 0;
    }
    double process(double input, double samples, double feedback) {
        const unsigned size = memory.size();
        double pos = head - std::clamp(samples, 2.0, double(size-2));
        if (pos < 0) pos += size;
        unsigned i = unsigned(pos);
        double next = memory[i]+(pos-i)*(memory[(i+1)%size]-memory[i]);
        memory[head] = float(std::tanh(input + feedback*last));
        head = (head+1)%size;
        last = next;
        return next;
    }
};

class Engine {
    double rate = 48000, smooth = 0, attack[2]{}, release[2]{};
    double lfoA = 0, lfoB = 0, vibrato = 0, total = 0;
    double current[Count]{}, pairs[4]{}, target[8]{}, glide = 0;
    Voice voices[8]{};
    Tap taps[2];
    int mode=-1;
    // At most one held key per (channel, note). No heap work on note events.
    struct Held { unsigned id; float strength; };
    std::array<Held,16*128> held{};
    unsigned heldCount=0;
    int transpose=0;

    void unisonEvent(unsigned channel, unsigned command, unsigned key, unsigned value) {
        const bool panic=command==0xb0 && (key==120 || key==123);
        if(!panic && command!=0x90 && command!=0x80) return;
        const unsigned id=128*channel+key;
        auto end=std::remove_if(held.begin(),held.begin()+heldCount,[=](Held h) {
            return panic ? h.id/128==channel : h.id==id;
        });
        heldCount=unsigned(end-held.begin());
        if(command==0x90 && value) held[heldCount++]={id,value/127.f};
        if(!heldCount) {
            std::fill_n(velocity,8,0);
            return; // Keep the last pitch through the release.
        }
        const auto latest=held[heldCount-1];
        transpose=int(latest.id%128)-60;
        for(unsigned i=0;i<8;++i) {
            target[i]=note(params,i)+transpose;
            if(voices[i].level<0.0001) voices[i].pitch=target[i];
            velocity[i]=latest.strength;
        }
    }
    int assigned[8]{};
    unsigned cursor=0;
    float gates[16][8]{}, velocity[8]{};

    double coefficient(double ms) const { return -std::expm1(-1000/(ms*rate)); }

public:
    Values params = defaults();
    void prepare(double sampleRate) {
        rate = sampleRate;
        smooth = coefficient(6);
        attack[0] = coefficient(65); attack[1] = coefficient(16);
        release[0] = coefficient(1300); release[1] = coefficient(20);
        for (auto& tap : taps) tap.reset(rate);
        for (auto& channel : gates) std::fill_n(channel,8,0);
        std::fill_n(velocity,8,0);
        std::fill_n(pairs,4,0);
        lfoA = lfoB = vibrato = total = 0;
        std::copy(params.begin(), params.end(), current);
        mode=-1;
        beginBlock();
        for (unsigned i=0; i<8; ++i) voices[i] = {0, target[i], 0};
    }
    void beginBlock() {
        if (mode != int(params[Keys])) {
            mode=int(params[Keys]);
            transpose=0;
            heldCount=0;
            for(auto& row:gates) std::fill_n(row,8,0);
            std::fill_n(velocity,8,0);
            std::fill_n(assigned,8,-1);
            cursor=0;
        }
        glide = coefficient(params[Glide]);
        for (unsigned i=0; i<8; ++i) target[i] = mode==KeysMode && assigned[i]>=0 ? assigned[i]%128 : note(params,i)+transpose;
    }
    double pitch(unsigned i) const { return voices[i].pitch; }

    void midi(unsigned status, unsigned key, unsigned value) {
        unsigned command = status & 0xf0;
        if (key>127 || value>127) return;
        if (mode==UnisonMode) {
            unisonEvent(status&15,command,key,value);
            return;
        }
        if (mode==KeysMode) {
            const int id=int((status&15)*128+key);
            if (command==0xb0 && (key==120 || key==123)) {
                for(unsigned i=0;i<8;++i)
                    if(assigned[i]>=0 && assigned[i]/128==id/128) velocity[i]=0;
                return;
            }
            if(command!=0x90 && command!=0x80) return;
            unsigned slot=cursor;
            for(unsigned n=0;n<8;++n) {
                unsigned i=(cursor+n)%8;
                if(!velocity[i]) { slot=i; break; }
            }
            for(unsigned i=0;i<8;++i)
                if(assigned[i]==id) {slot=i; break;}
            if(command==0x80 || !value) {
                if(assigned[slot]==id) velocity[slot]=0;
                return;
            }
            if(voices[slot].level<0.0001) voices[slot].pitch=key;
            assigned[slot]=id;
            target[slot]=key;
            velocity[slot]=value/127.f;
            cursor=(slot+1)%8;
            return;
        }
        auto& channel = gates[status & 15];
        if (command == 0xb0 && (key == 120 || key == 123))
            std::fill_n(channel,8,0);
        else if ((command == 0x90 || command == 0x80) && key >= 36 && key <= 43)
            channel[key-36] = command == 0x90 ? value/127.f : 0;
        else return;
        std::fill_n(velocity,8,0);
        for (auto& row : gates)
            for (int i=0; i<8; ++i) velocity[i] = std::max(velocity[i],row[i]);
    }

    void process(float& left, float& right) {
        for (unsigned k=Sharp; k<Finish; ++k)
            current[k] += smooth*(params[k]-current[k]);
        const auto& p = current;
        lfoA = wrap(lfoA + p[RateA]/rate);
        lfoB = wrap(lfoB + p[RateB]*(1+0.85*p[Link]*triangle(lfoA))/rate);
        vibrato = wrap(vibrato+3.1/rate);
        const double a = triangle(lfoA), b = triangle(lfoB);
        const double logical = params[Logic] ? std::max(a,b) : std::min(a,b);
        const double pulse = logical >= 0 ? 1 : -1;
        const double vib = 0.009*p[Vibrato]*std::sin(6.28318530718*vibrato);

        // All four pairs read the same previous sample, even in a feedback loop.
        double next[4]{}, dry[2]{};
        for (unsigned j=0; j<4; ++j) {
            double adjacent = pairs[j^1];
            double routed = adjacent + p[Switch]*(pairs[(j+3)%4]-adjacent);
            double external = pulse + p[Total]*(total-pulse);
            double mod = routed*std::max(0.,1-p[Source+j])
                       + external*std::max(0.,p[Source+j]-1);
            double depth = p[Mod+j]*0.01;
            depth *= depth;
            double fm = 1 + vib + 1.8*depth*depth*mod;
            double sharp = p[Sharp+j]*0.01;
            for (unsigned i=2*j; i<2*j+2; ++i) {
                Voice& v = voices[i];
                const int fast = params[Fast+j] > 0;
                double gate = std::max(double(std::max(params[Pad+i],velocity[i])),
                                       p[Hold+i/4]*0.01);
                if(mode!=PadsMode) gate=velocity[i];
                v.level += (gate-v.level)*(gate>v.level ? attack[fast] : release[fast]);
                double sample = v.process(target[i],glide,fm,sharp*sharp,rate);
                next[j] += sample*0.5;
                dry[i%2] += sample*0.20;
                dry[1-i%2] += sample*0.14;
            }
        }
        std::copy_n(next,4,pairs);
        double sum = 0;
        for (unsigned i=0; i<2; ++i) {
            Tap& tap = taps[i];
            double wave = logical + p[Wave]*(pulse-logical);
            double mod = tap.last*std::max(0.,1-p[DelaySource])
                       + wave*std::max(0.,p[DelaySource]-1);
            tap.offset += smooth*(mod-tap.offset);
            double delay = p[Time1+i]*rate*0.001*(1+0.002*p[Depth1+i]*tap.offset);
            double wet = tap.process(dry[i], delay, p[Feedback]*0.0105);
            double x = dry[i]+0.01*p[DelayMix]*(wet-dry[i]);
            double drive = 1+p[Drive]*p[Drive]*0.002;
            x += 0.01*p[DistMix]*(std::tanh(x*drive)-x);
            sum += x;
            (i==0 ? left : right) = float(std::tanh(x)*p[Volume]*0.01);
        }
        total = std::tanh(sum);
    }
};
}
