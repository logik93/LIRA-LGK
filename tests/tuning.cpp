#include "../Original.hpp"
#include <cassert>
#include <cstdio>
using namespace lgk;
// Estimate pitch after the original Pd ramp and attack have settled.
int main() {
    pd::Original patch;
    patch.prepare(48000);
    auto v=defaults();
    v[Pad]=1;
    v[Pitch]=originalControl(Pitch,64);
    v[DistMix]=0;
    auto measure=[&](double raw,bool smooth) {
        v[Tune]=originalControl(Tune,raw);
        v[SmoothTuning]=smooth;
        float last=0,l,r;
        double first=0,end=0;
        int n=0;
        for(int i=0;i<72000;++i) {
            patch.process(v,l,r);
            if(i>=24000 && last<0 && l>=0) {
                end=i-l/(l-last);
                if(!n++) first=end;
            }
            last=l;
        }
        assert(n>100);
        double hz=48000.*(n-1)/(end-first);
        std::printf("%s %.3f => %.5f Hz\n",smooth?"Smooth":"Classic",raw,hz);
        return hz;
    };
    double a=measure(90,false), b=measure(90.125,false);
    assert(std::abs(a-b)<0.01);
    double c=measure(90,true), d=measure(90.125,true);
    assert(std::abs(1200*std::log2(d/c)-100*109*0.125/127)<0.05);
}
