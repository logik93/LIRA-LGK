#pragma once
#include "Parameters.hpp"
#include <filesystem>
#include <fstream>
#include <random>
#include <mutex>
#include <stdexcept>
#define PDINSTANCE 1
#define PDTHREADS 1
#define EXTERN extern
#include "z_libpd.h"
#undef EXTERN

namespace lgk {
namespace pd {
namespace fs=std::filesystem;
inline std::mutex lifecycle;

// The unmodified Camomile patch resolves its abstractions by filename.
// Materialize them only while loading, outside audio processing.
struct Files {
    fs::path dir;
    Files() {
        std::random_device random;
        dir=fs::temp_directory_path()/("lgk-"+std::to_string(random())+"-"+std::to_string(random()));
        if(!fs::create_directory(dir)) throw std::runtime_error("Cannot create patch directory");
    }
    void write() {
        fs::create_directory(dir/"abs");
        static const struct { const char *path,*data; } files[]={
#include "build/reference.inc"
        };
        for(auto f:files) {
            std::ofstream out(dir/f.path,std::ios::binary);
            out.exceptions(std::ios::badbit|std::ios::failbit);
            out<<f.data;
            out.close();
        }
    }
    ~Files() { std::error_code ec; fs::remove_all(dir,ec); }
};

inline constexpr unsigned order[]={
    Fast,Fast+1,Fast+2,Fast+3,Tune,Tune+1,Tune+2,Tune+3,Tune+4,Tune+5,Tune+6,Tune+7,
    Sharp,Sharp+1,Sharp+2,Sharp+3,Mod,Mod+1,Mod+2,Mod+3,Source,Source+1,Source+2,Source+3,
    Pitch,Pitch+1,Hold,Hold+1,Switch,Total,Vibrato,RateA,RateB,Logic,Link,Time1,Time2,
    Feedback,DelayMix,Depth1,Depth2,DelaySource,Wave,Drive,DistMix,Volume,Quantize
};

class Original {
    t_pdinstance* instance=nullptr;
    void* patch=nullptr;
    void* lampReceiver=nullptr;
    bool blink=false;
    int sampleRate=0;
    float previous[47]{};
    unsigned held[8]{}, sent=0, pos=0;
    float buffer[128]{};
    void close() {
        if(!instance) return;
        libpd_set_instance(instance);
        if(lampReceiver) libpd_unbind(lampReceiver);
        lampReceiver=nullptr;
        if(patch) libpd_closefile(patch);
        libpd_free_instance(instance);
        instance=nullptr;
        patch=nullptr;
    }
    void tick(const Values& v) {
        libpd_set_instance(instance);
        for(unsigned j=0;j<std::size(order);++j) {
            unsigned id=order[j];
            const float value=patchValue(id,v);
            if(previous[j]==value) continue;
            previous[j]=value;
            libpd_start_message(2);
            libpd_add_float(j+1);
            libpd_add_float(value);
            libpd_finish_list("param");
        }
        for(unsigned i=0;i<8;++i) {
            bool on=held[i] || v[Pad+i];
            if(on==bool(sent&(1u<<i))) continue;
            libpd_noteon(0,36+i,on?127:0);
            sent^=1u<<i;
        }
        libpd_process_float(1,nullptr,buffer);
    }
public:
    Original()=default;
    Original(const Original&)=delete;
    ~Original() { std::lock_guard<std::mutex> guard(lifecycle); close(); }
    void prepare(int rate) {
        if(patch && sampleRate==rate) { leave(); return; }
        std::lock_guard<std::mutex> guard(lifecycle);
        close();
        static const int initialized=libpd_init();
        (void)initialized;
        try {
            Files files;
            files.write();
            instance=libpd_new_instance();
            if(!instance) throw std::runtime_error("Pd instance");
            libpd_set_instance(instance);
            if(libpd_init_audio(0,2,rate) || libpd_blocksize()!=64)
                throw std::runtime_error("Pd audio");
            patch=libpd_openfile("LIRA-8.pd",files.dir.u8string().c_str());
            if(!patch) throw std::runtime_error("Pd patch");
            libpd_start_message(1);
            libpd_add_float(1);
            libpd_finish_message("pd","dsp");
            // Observe the existing Pd LED send without modifying the patch.
            libpd_set_instancedata(this,nullptr);
            libpd_set_banghook([](const char*) {
                static_cast<Original*>(libpd_get_instancedata())->blink=true;
            });
            auto name=std::to_string(libpd_getdollarzero(patch))+"-r-led";
            lampReceiver=libpd_bind(name.c_str());
            sampleRate=rate;
            std::fill_n(previous,47,-1);
            sent=0;
            leave();
        } catch(...) { close(); std::fputs("LYRA-LGK: LIRA-8 engine unavailable\n",stderr); }
    }
    void clearDelay() {
        if(!patch) return;
        libpd_set_instance(instance);
        libpd_bang("lgk-clear-delay");
        pos=0; // Discard any remaining frames of the previous Pd block.
    }
    bool takeBlink() { bool b=blink; blink=false; return b; }
    void leave() { blink=false; std::fill_n(held,8,0); pos=0; }
    void midi(unsigned status,unsigned key,unsigned velocity) {
        const unsigned bit=1u<<(status&15);
        const unsigned command=status&240;
        if(command==176 && (key==120 || key==123)) {
            for(auto& mask:held) mask&=~bit;
        } else if(key>=36 && key<=43 && (command==144 || command==128)) {
            if(command==144 && velocity) held[key-36]|=bit;
            else held[key-36]&=~bit;
        }
    }
    void process(const Values& v,float& left,float& right) {
        if(!patch) { left=right=0; return; }
        if(!pos) tick(v);
        left=buffer[pos++]; right=buffer[pos++];
        pos%=128;
    }
};
}
}
