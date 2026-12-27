// Minimal CLAP host for a MIDI timing and audio smoke test.
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include "clap/entry.h"
#include "clap/ext/params.h"
#include "../Parameters.hpp"
#include "clap/plugin-factory.h"

int main(int argc, char** argv) {
    assert(argc==2);
    void* library = dlopen(argv[1],RTLD_NOW|RTLD_LOCAL);
    if (!library) { std::puts(dlerror()); return 1; }
    auto* entry = static_cast<const clap_plugin_entry_t*>(dlsym(library,"clap_entry"));
    assert(entry && entry->init(argv[1]));
    auto* factory = static_cast<const clap_plugin_factory_t*>(entry->get_factory(CLAP_PLUGIN_FACTORY_ID));
    assert(factory && factory->get_plugin_count(factory)==1);
    auto* desc = factory->get_plugin_descriptor(factory,0);
    assert(desc && std::strcmp(desc->id,"com.wavelogik.lyra-lgk")==0);
    auto noop = [](const clap_host_t*) {};
    clap_host_t host{CLAP_VERSION,nullptr,"Smoke","wavelogik","","1.0",
        [](const clap_host_t*,const char*) -> const void* { return nullptr; },noop,noop,noop};
    auto* p = factory->create_plugin(factory,&host,desc->id);
    assert(p && p->init(p) && p->activate(p,48000,1,512) && p->start_processing(p));
    float l[512]{},r[512]{};
    float* samples[]={l,r};
    clap_audio_buffer_t bus{};
    bus.channel_count=2;
    bus.data32=samples;
    clap_event_midi_t note{{sizeof(clap_event_midi_t),97,0,CLAP_EVENT_MIDI,0},0,{144,36,127}};
    clap_input_events_t in{&note, [](const clap_input_events_t* e)->uint32_t {return e->ctx ? 1:0;},
        [](const clap_input_events_t* e,uint32_t) {return static_cast<const clap_event_header_t*>(e->ctx);}};
    clap_output_events_t out{nullptr,[](const clap_output_events_t*,const clap_event_header_t*){return true;}};
    // Select Pads explicitly to check sample-offset MIDI outside the Pd engine.
    auto params=static_cast<const clap_plugin_params_t*>(p->get_extension(p,CLAP_EXT_PARAMS));
    clap_event_param_value_t mode{};
    mode.header={sizeof(mode),0,0,CLAP_EVENT_PARAM_VALUE,0};
    mode.param_id=lgk::Keys;
    mode.value=lgk::PadsMode;
    mode.note_id=mode.port_index=mode.channel=mode.key=-1;
    in.ctx=&mode;
    params->flush(p,&in,&out);
    in.ctx=&note;
    clap_process_t process{};
    process.frames_count=512;
    process.audio_outputs=&bus;
    process.audio_outputs_count=1;
    process.in_events=&in;
    process.out_events=&out;
    double energy=0;
    for(int block=0;block<40;++block) {
        process.steady_time=block*512;
        assert(p->process(p,&process)!=CLAP_PROCESS_ERROR);
        in.ctx=nullptr;
        if(!block) {
            for(int i=0;i<97;++i) assert(!l[i] && !r[i]);
            assert(l[97]!=0 && r[97]!=0);
        }
        for(int i=0;i<512;++i) energy+=l[i]*l[i]+r[i]*r[i];
    }
    assert(std::isfinite(energy) && energy>5);
    std::printf("%s %s, stereo energy %.3f, event offset OK\n",desc->name,desc->version,energy);
    // Keep a note held. A fully wet delay must go quiet until the new
    // audio reaches the read heads, even across a partial Pd block.
    auto set=[&](unsigned id,double value) {
        mode.param_id=id;
        mode.value=value;
        in.ctx=&mode;
        params->flush(p,&in,&out);
        in.ctx=nullptr;
    };
    process.frames_count=257;
    auto render=[&](int blocks) {
        double power=0;
        while(blocks--) {
            process.steady_time+=257;
            assert(p->process(p,&process)!=CLAP_PROCESS_ERROR);
            in.ctx=nullptr;
            for(int i=0;i<257;++i) power+=l[i]*l[i]+r[i]*r[i];
        }
        return power;
    };
    set(lgk::Time1,1100);
    set(lgk::Time2,1100);
    set(lgk::DelayMix,100);
    set(lgk::Feedback,80);
    for(auto engine:{lgk::PadsMode,lgk::OriginalMode}) {
        set(lgk::Keys,engine);
        in.ctx=&note;
        render(300);
        double before=render(30);
        set(lgk::PresetSerial,1+engine);
        render(12);
        double after=render(30);
        render(220);
        double resumed=render(30);
        std::printf("engine %d wet energy before %.8g cleared %.8g resumed %.8g\n",engine,before,after,resumed);
        assert(before>0.01 && after<before*0.001 && resumed>0.01);
    }
    p->stop_processing(p);
    p->deactivate(p);
    p->destroy(p);
    entry->deinit();
    dlclose(library);
}
