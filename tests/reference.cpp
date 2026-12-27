// Linux integration test. Link the host to a separate, static libpd and
// compare its on-disk patch with the CLAP plug-in's embedded patch.
#include "../Original.hpp"
#include <cassert>
#include <cstdio>
#include <dlfcn.h>
#include "clap/entry.h"
#include "clap/plugin-factory.h"
#include "clap/ext/params.h"
#include "clap/ext/state.h"
#include <string>
using namespace lgk;
int main(int argc,char** argv) {
    assert(argc==4 || argc==5);
    std::string mode=argc==5?argv[4]:"classic";
    bool smooth=mode=="smooth";
    int rate=std::atoi(argv[2]);
    int frames=std::atoi(argv[3]);
    assert(frames>0 && frames<=512);
    libpd_init();
    libpd_new_instance();
    libpd_init_audio(0,2,rate);
    auto patch=libpd_openfile("LIRA-8.pd","original");
    assert(patch);
    libpd_start_message(1);
    libpd_add_float(1);
    libpd_finish_message("pd","dsp");

    auto handle=dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    assert(handle);
    auto entry=static_cast<const clap_plugin_entry_t*>(dlsym(handle,"clap_entry"));
    assert(entry && entry->init(argv[1]));
    auto factory=static_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    auto noop=[](const clap_host_t*) {};
    clap_host_t host{CLAP_VERSION,nullptr,"Reference","wavelogik","","1.0",
        [](const clap_host_t*,const char*) -> const void* { return nullptr; },noop,noop,noop};
    auto p=factory->create_plugin(factory,&host,"com.wavelogik.lyra-lgk");
    assert(p && p->init(p) && p->activate(p,rate,1,512));
    auto params=static_cast<const clap_plugin_params_t*>(p->get_extension(p,CLAP_EXT_PARAMS));
    clap_input_events_t in{nullptr, [](const clap_input_events_t* e)->uint32_t {return e->ctx ? 1:0;},
        [](const clap_input_events_t* e,uint32_t) {return static_cast<const clap_event_header_t*>(e->ctx);}};
    clap_output_events_t out{nullptr,[](const clap_output_events_t*,const clap_event_header_t*){return true;}};
    auto send=[&](unsigned id,double value) {
        clap_event_param_value_t event{};
        event.header={sizeof(event),0,0,CLAP_EVENT_PARAM_VALUE,0};
        event.param_id=id;
        event.value=value;
        event.note_id=event.port_index=event.channel=event.key=-1;
        in.ctx=&event;
        params->flush(p,&in,&out);
        in.ctx=nullptr;
    };
    double initial;
    if(mode=="save") send(Keys,OriginalMode);
    else {
        assert(params->get_value(p,Keys,&initial) && initial==OriginalMode);
        assert(params->get_value(p,SmoothTuning,&initial) && initial==1);
        assert(params->get_value(p,Quantize,&initial) && initial==0);
    }
    if(!smooth && mode!="restore") send(SmoothTuning,0);
    // Camomile order, including all controls and both banks.
    int raw[]={1,1,0,1,32,64,32,64,32,64,32,64,12,24,55,78,43,32,60,21,
               0,2,0,2,64,64,0,0,1,0,1,77,69,1,1,61,72,48,57,20,23,2,0,46,38,100,0};
    static_assert(std::size(raw)==std::size(pd::order));
    for(unsigned j=0;j<std::size(raw);++j) {
        libpd_start_message(2);
        libpd_add_float(j+1);
        auto id=pd::order[j];
        const bool tune=id<Pad || id==Pitch || id==Pitch+1;
        float unit=raw[j]+(tune ? 0.125f : 0.f);
        float control=originalControl(id,unit);
        libpd_add_float(smooth && tune ? 127.f*(control-spec[id].low)/(spec[id].high-spec[id].low) : raw[j]);
        libpd_finish_list("param");
        send(id,control);
    }
    auto state=static_cast<const clap_plugin_state_t*>(p->get_extension(p,CLAP_EXT_STATE));
    if(mode=="save") {
        FILE* file=std::fopen("build/legacy.state","wb");
        clap_ostream_t stream{file,[](const clap_ostream_t* s,const void* bytes,uint64_t n)->int64_t {
            return std::fwrite(bytes,1,n,static_cast<FILE*>(s->ctx));
        }};
        assert(file && state->save(p,&stream));
        std::fclose(file);
    } else if(mode=="restore") {
        send(Keys,0); send(Tune,90);
        FILE* file=std::fopen("build/legacy.state","rb");
        clap_istream_t stream{file,[](const clap_istream_t* s,void* bytes,uint64_t n)->int64_t {
            return std::fread(bytes,1,n,static_cast<FILE*>(s->ctx));
        }};
        assert(file && state->load(p,&stream));
        std::fclose(file);
        double value;
        assert(params->get_value(p,SmoothTuning,&value) && value==0);
    }
    assert(p->start_processing(p));
    float l[512],r[512],ref[128];
    float* samples[]={l,r};
    clap_audio_buffer_t bus{};
    bus.channel_count=2;
    bus.data32=samples;
    clap_process_t process{};
    process.frames_count=frames;
    process.audio_outputs=&bus;
    process.audio_outputs_count=1;
    process.in_events=&in;
    process.out_events=&out;
    double peak=0,error=0;
    bool lampOn=false,lampOff=false;
    int pos=0,blocks=4*rate/frames;
    for(int block=0;block<blocks;++block) {
        clap_event_midi_t note{{sizeof(note),0,0,CLAP_EVENT_MIDI,0},0,{144,36,127}};
        if(block%100==0 && block<1600) {
            note.data[1]+=block/100%8;
            if(block>=800) note.data[2]=0;
            libpd_noteon(0,note.data[1],note.data[2]);
            in.ctx=&note;
        }
        if(smooth && block>=10 && block<60) {
            unsigned id=block<35?Tune:Pitch;
            float ctrl=originalControl(id,(id==Tune?32:64)+0.01*(block-9));
            send(id,ctrl);
            libpd_start_message(2);
            libpd_add_float(id==Tune?5:25);
            libpd_add_float(127.f*(ctrl-spec[id].low)/(spec[id].high-spec[id].low));
            libpd_finish_list("param");
        }
        process.steady_time=block*frames;
        assert(p->process(p,&process)!=CLAP_PROCESS_ERROR);
        in.ctx=nullptr;
        if(smooth) {
            double value;
            assert(params->get_value(p,LfoLamp,&value));
            if(value) lampOn=true; else lampOff=true;
        }
        for(int i=0;i<frames;++i) {
            if(pos==0) libpd_process_float(1,nullptr,ref);
            for(float x:{l[i],r[i]}) {
                assert(std::isfinite(x) && std::isfinite(ref[pos]));
                peak=std::max(peak,std::abs(double(x)));
                error=std::max(error,std::abs(double(x)-ref[pos++]));
            }
            pos%=128;
        }
    }
    std::printf("rate %d block %d samples %d peak %.9g max error %.9g\n",rate,frames,blocks*frames*2,peak,error);
    if(smooth) assert(lampOn && lampOff);
    p->stop_processing(p);
    p->deactivate(p);
    p->destroy(p);
    entry->deinit();
    libpd_closefile(patch);
    return peak<0.01 || error!=0;
}
