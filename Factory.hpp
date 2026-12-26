#pragma once
#include "Parameters.hpp"

namespace lgk {
// Each patch begins from the same neutral state. Leave pads and HOLD off
// so browsing sounds cannot start unattended drones.
struct FactoryPatch {
    const char* name;
    std::array<float,8> tuning;
    std::array<float,4> sharp, depth, source;
    float slow, glide, rateA, rateB;
    float left, right, feedback, wet, wobble;
    float drive, mix, level;
    bool ring=false, total=false, link=false;

    Values sound() const {
        Values v=defaults();
        for(unsigned i=0;i<8;++i) v[Tune+i]=tuning[i];
        for(unsigned i=0;i<4;++i) {
            v[Sharp+i]=sharp[i];
            v[Mod+i]=depth[i];
            v[Source+i]=source[i];
            v[Fast+i]=1-slow;
        }
        v[Glide]=glide;
        v[RateA]=rateA; v[RateB]=rateB;
        v[Time1]=left; v[Time2]=right;
        v[Feedback]=feedback; v[DelayMix]=wet;
        v[Depth1]=wobble; v[Depth2]=wobble*0.68f;
        v[Drive]=drive; v[DistMix]=mix; v[Volume]=level;
        v[Switch]=ring; v[Total]=total; v[Link]=link;
        return v;
    }
};

// Sources: 0 = paired FM, 1 = off, 2 = LFO / feedback.
inline constexpr FactoryPatch factory[]={
    {"Velvet Unison", {59.93f,60.07f,59.98f,60.02f,59.89f,60.11f,59.96f,60.04f},
     {15,24,33,12},{0,0,0,0},{1,1,1,1},
     0,48,0.12f,0.19f,259,383,32,19,3,18,14,54},
    {"Tidal Glass", {38,50,57.02f,62,69,76.04f,81,86},
     {8,12,10,5},{34,40,47,51},{0,0,0,0},
     1,98,0.08f,0.13f,651,977,67,43,9,10,12,69,true,false,true},
    {"Carbon Bass", {35.96f,36.04f,48,48.07f,55,60,67,72},
     {88,78,50,27},{49,39,23,11},{0,0,0,0},
     0,25,0.6f,1.3f,96,144,14,7,0,65,58,46},
    {"Polar Choir", {41,48,53.05f,55,60,65,69.92f,72},
     {30,38,53,24},{15,23,21,19},{2,2,2,2},
     1,152,0.18f,0.29f,403,610,47,37,5,23,24,58,false,false,true},
    {"Copper Bells", {48,60,67.02f,73.6f,76,79,84,86.9f},
     {4,9,18,6},{71,58,76,63},{0,0,0,0},
     0,4,0.35f,0.55f,311,467,64,46,0,9,8,68,true},
    {"Fault Line", {30,30.23f,42,49,53.86f,54.1f,66,73},
     {69,82,39,57},{57,69,55,47},{2,0,2,0},
     0,74,1.2f,0.6f,177,261,40,26,6,74,46,49,true,true},
    {"Solar Pulse", {45,52,57,60,64,69,76,81},
     {44,66,79,53},{46,39,57,50},{2,2,2,2},
     0,12,2,3,250,375,49,32,0,39,38,57},
    {"Night Ferry", {33,40,45,52.03f,57,59,64,68.98f},
     {58,34,26,9},{34,43,37,22},{0,0,2,2},
     1,202,0.05f,0.12f,802,1193,72,48,15,32,24,61,false,false,true}
};
}
