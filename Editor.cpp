#include "DistrhoUI.hpp"
#include "Parameters.hpp"
#include <cstdio>
#include "Presets.hpp"
#include "Factory.hpp"
#include <sstream>
#include <chrono>

START_NAMESPACE_DISTRHO
using namespace lgk;

class Panel final : public UI {
    using Color = DGL_NAMESPACE::Color;
    static constexpr int ink=0x1c191d, silver=0xd4d3cc;
    static constexpr float pi=3.14159265f;
    DGL_NAMESPACE::NanoImage steel;
    struct Control {
        float x,y,r;
        const char* label;
    };
    Control controls[Count]{};
    Appearance appearance;
    unsigned pendingWidth=0;
    std::chrono::steady_clock::time_point resized;
    void storeWidth(unsigned width) {
        if(width<600 || width>4096 || width==appearance.width) return;
        appearance.width=width;
        appearance.theme=Appearance::read().theme;
        appearance.save();
    }
    void uiIdle() override {
        const auto now=std::chrono::steady_clock::now();
        if(getWidth()!=pendingWidth) {
            pendingWidth=getWidth();
            resized=now;
        } else if(now-resized>std::chrono::milliseconds(300)) storeWidth(pendingWidth);
    }
    Values values = defaults();
    unsigned active=Count, hover=Count;
    double lastY=0;

    bool logScale(unsigned id) const { return values[Keys]!=OriginalMode && (id==RateA || id==RateB || id==Glide); }
    double position(unsigned id) const {
        const auto& s=spec[id];
        return logScale(id) ? std::log(values[id]/s.low)/std::log(s.high/s.low)
                            : (values[id]-s.low)/(s.high-s.low);
    }
    void change(unsigned id, float value) {
        values[id]=spec[id].limit(value);
        setParameterValue(id,values[id]);
        repaint();
    }
    void adjust(unsigned id, double delta, bool fine) {
        const auto& s=spec[id];
        double t=std::clamp(position(id)+delta*(fine ? 0.025 : 1),0.,1.);
        change(id,logScale(id) ? s.low*std::pow(s.high/s.low,t) : s.low+t*(s.high-s.low));
    }
    unsigned hit(const DGL_NAMESPACE::Point<double>& pos) const {
        double x=pos.getX()*800/getWidth(), y=pos.getY()*828/getHeight();
        for (unsigned i=0; i<Finish; ++i) {
            if(!available(i)) continue;
            const auto& c=controls[i];
            bool pad = i>=Pad && i<Fast;
            if (std::abs(x-c.x)<=c.r+3 && std::abs(y-c.y)<=(pad ? 50 : c.r+4))
                return i;
        }
        return Count;
    }
    void parameterChanged(uint32_t id, float value) override {
        if (id>=Count) return;
        // The global panel preference takes precedence over project recall.
        if (id==Finish) return;
        values[id]=spec[id].limit(value);
        if(field!=Count && !available(field)) closeEntry();
        repaint();
    }
    enum Page { Closed, Settings, About, Search, Save, Confirm };
    Page page=Closed;
    static constexpr unsigned rows=5;
    unsigned selected=0, field=Count, lastClick=Count;
    std::chrono::steady_clock::time_point clickTime{};
    double clickX=0, clickY=0;
    bool replaceText=false, invalid=false;
    struct Entry {
        std::string name;
        int patch=-1;
        bool builtin() const { return patch>=0; }
    };
    enum Bank { All, Factory, User };
    Bank bank=All;
    std::string input, message, pending;
    Entry loaded;
    std::vector<Entry> names, matches;
    struct Theme { int top, bottom; bool dark; };
    static constexpr Theme themes[]={
        {0xffffff,0xe6e9e9,false}, {0xf0b1b8,0xd5939b,false},
        {0x292a30,0x191a1d,true}, {0xc4eddb,0x7dc7ba,false},
        {0x48467c,0x222640,true}, {0xffcf80,0xe89645,false}
    };
    static constexpr int accent=0xffbf77, paper=0xf5f6fa, muted=0xb6bbc7;
    const Theme& theme() const { return themes[int(values[Finish])]; }
    bool black() const { return theme().dark; }
    // Defaults from original/LIRA-8.txt, expressed in Camomile units.
    static float originalDefault(unsigned id) {
        if(id<Pad) return originalControl(id,id%2 ? 64 : 32);
        if(id==Pitch || id==Pitch+1 || id==RateA || id==RateB ||
           id==Time1 || id==Time2 || id==Feedback || id==Drive || id==DistMix)
            return originalControl(id,64);
        if(id==Volume) return originalControl(id,127);
        return spec[id].initial;
    }
    bool available(unsigned id) const { return enabled(id,values[Keys]); }
    void apply(unsigned i,float v) {
        editParameter(i,true); change(i,v); editParameter(i,false);
    }
    void cycle(unsigned id) { apply(id,values[id]>=spec[id].high?0:values[id]+1); }

    double displayValue(unsigned id) const {
        if(values[Keys]==OriginalMode) return patchValue(id,values);
        if(id>=Pad) return values[id];
        return values[Units]?note(values,id):hz(note(values,id));
    }
    void startEntry(unsigned id) {
        field=id;
        std::ostringstream s;
        s.imbue(std::locale::classic());
        s<<std::fixed<<std::setprecision(3)<<displayValue(id);
        input=s.str();
        while(input.back()=='0') input.pop_back();
        if(input.back()=='.') input.pop_back();
        replaceText=true;
        invalid=false;
        repaint();
    }
    void closeEntry() {
        field=Count;
        input.clear();
        invalid=replaceText=false;
        repaint();
    }
    void commitEntry() {
        if(replaceText || !available(field)) { closeEntry(); return; }
        std::istringstream parser(input);
        parser.imbue(std::locale::classic());
        double v;
        invalid=true;
        repaint();
        if(!(parser>>v) || !parser.eof()) return;
        if(values[Keys]==OriginalMode) {
            if(v<0 || v>127) return;
            v=originalControl(field,fractional(field,values)?v:std::round(v));
        } else if(field<Pad) {
            if(!values[Units]) {
                if(v<=0) return;
                v=69+12*std::log2(v/440);
            }
            v-=values[Pitch+field/4];
        }
        const float result=float(v);
        if(!(result>=spec[field].low && result<=spec[field].high)) return;
        apply(field,result);
        closeEntry();
    }
    static std::string lower(std::string s) {
        for(char& c:s) if(c>='A'&&c<='Z') c+='a'-'A';
        return s;
    }
    void filterNames() {
        matches.clear();
        selected=0;
        const auto key=lower(input);
        for(const auto& entry:names) {
            if(bank==Factory && !entry.builtin()) continue;
            if(bank==User && entry.builtin()) continue;
            if(lower(entry.name).find(key)!=std::string::npos) matches.push_back(entry);
        }
    }
    void refresh() {
        names.clear();
        try {
            if(fs::exists(library())) for(const auto& entry:fs::directory_iterator(library())) {
                if(!fs::is_regular_file(entry.symlink_status())) continue;
                auto p=entry.path();
                auto s=p.stem().string();
                if(p.extension()==".lgk" && s.find("sound-")==0 && validName(s.substr(6)))
                    names.push_back({s.substr(6)});
            }
        } catch(...) { message="Cannot read presets"; }
        std::sort(names.begin(),names.end(),[](const auto& a,const auto& b){return lower(a.name)<lower(b.name);});
        for(unsigned i=0;i<std::size(factory);++i)
            names.push_back({factory[i].name,int(i)});
        filterNames();
    }
    void openPage(Page next) {
        closeEntry();
        page=next; message.clear(); pending.clear(); lastClick=Count;
        if(next==Search) refresh();
    }
    void moveSelection(int delta) {
        if(matches.empty()) return;
        selected=unsigned(std::clamp(int(selected)+delta,0,int(matches.size())-1));
        repaint();
    }
    void askDelete() {
        if(matches.empty() || matches[selected].builtin()) return;
        pending=matches[selected].name;
        message.clear();
        page=Confirm;
        repaint();
    }
    void confirmDelete() {
        const unsigned previous=selected;
        try {
            if(!deletePreset(pending)) message="File unavailable";
            else {
                if(!loaded.builtin() && loaded.name==pending) loaded={};
                message="Preset deleted";
            }
        } catch(...) { message="Could not delete preset"; }
        page=Search;
        pending.clear();
        refresh();
        moveSelection(int(previous));
        repaint();
    }
    void advancePreset() { apply(PresetSerial, float((unsigned(values[PresetSerial])+1)%65536)); }
    bool loadSound(const Entry& entry) {
        Values sound{};
        if(entry.builtin()) sound=factory[entry.patch].sound();
        else if(!loadPreset(entry.name,sound)) return false;
        for(unsigned i=0;i<Finish;++i) apply(i,sound[i]);
        if(!entry.builtin()) apply(SmoothTuning,sound[SmoothTuning]);
        advancePreset();
        loaded=entry;
        return true;
    }
    void browse(int direction) {
        openPage(Search);
        if(matches.empty()) return;
        int n=int(matches.size());
        int index=direction>0?0:n-1;
        for(int i=0;i<n;++i) {
            if(matches[i].name==loaded.name && matches[i].patch==loaded.patch) {
                index=(i+direction+n)%n;
                break;
            }
        }
        selected=unsigned(index);
        submit();
    }
    void submit() {
        try {
            if(page==Save) {
                if(!savePreset(input,values)) { message="Use a unique name and check folder access"; return; }
                loaded={input};
                bank=All;
            } else if(page==Search) {
                if(matches.empty()) return;
                if(!loadSound(matches[selected])) { message="Invalid preset"; return; }
            } else return;
            openPage(Closed);
        } catch(...) { message="File access failed"; }
    }
    bool onKeyboard(const KeyboardEvent& e) override {
        if(page==Closed && field==Count) return false;
        if(!e.press) return true;
        repaint();
        unsigned key=e.key;
        if(key==27) {
            if(page==Confirm) page=Search;
            else openPage(Closed);
            return true;
        }
        if(page==Confirm || page==About || page==Settings) return true;
        if(key==13 || key==DGL_NAMESPACE::kKeyPadEnter) {
            if(field!=Count) commitEntry(); else submit();
            return true;
        }
        if(page==Search) {
            if(key==DGL_NAMESPACE::kKeyUp) { moveSelection(-1); return true; }
            if(key==DGL_NAMESPACE::kKeyDown) { moveSelection(1); return true; }
            if(key==DGL_NAMESPACE::kKeyDelete) { askDelete(); return true; }
        }
        if(key>=DGL_NAMESPACE::kKeyPad0 && key<=DGL_NAMESPACE::kKeyPad9)
            key='0'+key-DGL_NAMESPACE::kKeyPad0;
        if(key==DGL_NAMESPACE::kKeyPadDecimal || key==',') key='.';
        if(key==DGL_NAMESPACE::kKeyPadSubtract) key='-';
        if(key==8 || key==DGL_NAMESPACE::kKeyDelete) {
            if(replaceText) input.clear();
            else if(!input.empty()) input.pop_back();
        } else if(key>=32 && key<127) {
            char c=char(key);
            if(field!=Count) {
                if(std::string("0123456789.-").find(c)==std::string::npos) return true;
                if(replaceText) input.clear();
                if(input.size()<10) input+=c;
            } else if(validName(input+c)) input+=c;
        } else return true;
        invalid=replaceText=false;
        message.clear();
        if(page==Search) filterNames();
        return true;
    }
    static constexpr unsigned options[]={Keys,Units,Quantize,Sensitivity};
    void menuClick(double x,double y) {
        repaint();
        if(y>=780) {
            if(x<150) { openPage(Closed); cycle(Keys); }
            else if(x<190) browse(-1);
            else if(x>=452 && x<492) browse(1);
            else openPage(x<594?Search:x<688?Save:Settings);
            return;
        }
        if(page==Confirm) {
            if(y>=420 && y<=460) {
                if(x>=222 && x<=390) page=Search;
                if(x>=410 && x<=578) confirmDelete();
            }
            return;
        }
        if(x<125 || x>675 || y<158 || y>622 || (x>610 && y<222)) {
            openPage(Closed); return;
        }
        if((page==Settings || page==About) && y<222) {
            if(x>=155 && x<365) openPage(Settings);
            if(x>=365 && x<585) openPage(About);
            return;
        }
        if(page==Settings) {
            if(values[Keys]==OriginalMode && std::abs(y-307)<18 && x>=303 && x<=645) {
                if(x<531) {
                    apply(SmoothTuning,x<417?0:1);
                    return;
                }
                apply(SmoothTuning,1);
                for(unsigned id=0;id<Finish;++id)
                    if(id!=Glide) apply(id,originalDefault(id));
                advancePreset();
                loaded={};
                openPage(Closed);
                return;
            }
            if(y>=576 && y<=612) {
                for(unsigned i=0;i<6;++i)
                    if(std::abs(x-261-70*int(i))<33)
                        setSize(600+200*i,621+207*i);
                return;
            }
            for(unsigned j=0;j<4;++j) {
                unsigned id=options[j];
                if(std::abs(y-255-52*j)>18 || !available(id)) continue;
                const int count=int(spec[id].high)+1;
                for(int i=0;i<count;++i)
                    if(std::abs(x-300-(i+0.5)*348/count)<174/count-3) apply(id,float(i));
            }
            for(unsigned i=0;i<6;++i)
                if(std::abs(x-193-83*int(i))<36 && y>=490 && y<=570) {
                    values[Finish]=float(i);
                    auto prefs=Appearance::read();
                    prefs.theme=int(i);
                    prefs.save();
                }
        } else if(page==Search) {
            if(y>236 && y<276) {
                message.clear();
                if(x>=430 && x<646) bank=Bank(int(x-430)/72);
                else if(x>367 && x<422) input.clear();
                filterNames();
            }
            for(unsigned j=0;j<rows;++j) {
                unsigned index=selected/rows*rows+j;
                if(index>=matches.size() || std::abs(y-306-44*j)>19 || x<153 || x>647) continue;
                selected=index;
                if(x>=552 && !matches[index].builtin()) askDelete(); else submit();
                return;
            }
            if(y>=513 && y<=549) {
                if(x>=153 && x<=282 && selected>=rows) selected=(selected/rows-1)*rows;
                if(x>=518 && x<=647 && (selected/rows+1)*rows<matches.size()) selected=(selected/rows+1)*rows;
            }
        } else if(page==Save && x>=265 && x<=535 && y>=373 && y<=417) submit();
    }
    void button(float x,float y,float width,const char* s,bool on=false,int color=paper) {
        box(x-width/2,y-17,width,34,6,on?accent:0x353942);
        label(x,y,s,10,on?0x17181c:color);
    }
    void menus() {
        box(0,780,800,48,0,0x141519);
        const char* tabs[]={"MIDI   PADS","MIDI   KEYS","MIDI   UNISON","LIRA-8"};
        label(75,804,tabs[int(values[Keys])],11,accent);
        box(150,787,342,34,7,0x2a2d34);
        const auto& title=loaded.name;
        label(321,804,title.empty()?"Init":title.c_str(),title.size()>18?9:12,paper,0.3f);
        for(int side:{-1,1}) {
            float x=321+side*151;
            segment(x-3*side,798,x+3*side,804,2,accent);
            segment(x+3*side,804,x-3*side,810,2,accent);
        }
        label(543,804,"PRESETS",11,paper);
        label(641,804,"SAVE AS",11,paper);
        label(744,804,"SETTINGS",11,paper);
        if(page==Closed) return;
        beginPath(); rect(0,0,800,780); fillColor(rgb(0x080a10,0.64f)); fill();
        if(page==Confirm) {
            box(184,294,432,192,14,0x22252c);
            label(400,334,"DELETE PRESET?",15,paper);
            label(400,379,pending.c_str(),13,accent);
            button(306,440,168,"CANCEL");
            button(494,440,168,"DELETE",false,0xff908a);
            return;
        }
        box(125,158,550,464,14,0x20232b);
        if(page==Settings || page==About) {
            button(260,194,204,"SETTINGS",page==Settings);
            button(475,194,204,"ABOUT",page==About);
        } else label(400,194,page==Search?"PRESET LIBRARY":"SAVE PRESET",16,paper,1.3f);
        label(634,194,"X",14,muted);
        segment(152,222,648,222,1,0x454954);
        if(page==Settings) {
            label(191,594,"SCALE",10,muted);
            for(unsigned i=0;i<6;++i) {
                std::string percent=std::to_string(75+25*i)+"%";
                button(261+70*i,594,64,percent.c_str(),getWidth()==600+200*i);
            }
            const char* captions[]={"MIDI","TUNE DISPLAY","QUANTIZE","MOUSE"};
            for(unsigned j=0;j<4;++j) {
                unsigned id=options[j];
                float y=255+52*j;
                if(id==Units && values[Keys]==OriginalMode) {
                    label(222,y,"LIRA-8 TUNING",10,muted);
                    button(358,y,110,"CLASSIC",!values[SmoothTuning]);
                    button(474,y,110,"SMOOTH",values[SmoothTuning]);
                    button(590,y,110,"DEFAULTS");
                    continue;
                }
                save();
                if(!available(id)) globalAlpha(0.35f);
                label(222,y,captions[j],10,muted);
                const auto& s=spec[id];
                float width=348/(s.high+1);
                for(int i=0;i<=s.high;++i)
                    button(300+(i+0.5f)*width,y,width-6,s.choices[i],values[id]==i);
                restore();
            }
            label(400,463,"PANEL THEME",11,muted,1.5f);
            for(unsigned i=0;i<6;++i) {
                float x=193+83*i;
                if(values[Finish]==i) box(x-35,489,70,51,9,accent);
                box(x-32,492,64,45,7,themes[i].top);
                label(x,558,spec[Finish].choices[i],9,values[Finish]==i?accent:paper);
            }
        } else if(page==About) {
            label(400,266,"LYRA-LGK   2.0.2",20,paper);
            label(400,302,"wavelogik    /    MIT License",12,accent);
            label(400,339,"github.com/logik93/LYRA-LGK",11,paper);
            segment(152,365,648,365,1,0x454954);
            label(400,397,"SOURCES",11,accent);
            label(400,430,"LIRA-8 patch by Mike Moreno DSP (BSD)",12,paper);
            label(400,458,"github.com/MikeMorenoDSP/LIRA-8",11,muted);
            label(400,495,"SOMA LYRA-8  /  User Manual 2.1",11,paper);
            label(400,542,"Pure Data   /   libpd   /   DPF   /   Orbitron",11,paper);
            label(400,580,"Third-party notices in the licenses folder",10,muted);
        } else if(page==Search) {
            box(153,236,269,40,6,0x11141b);
            const char* banks[]={"ALL","FACTORY","USER"};
            for(int i=0;i<3;++i) {
                box(431+i*72,239,70,34,5,i==bank?accent:0x353942);
                label(466+i*72,256,banks[i],8,i==bank?0x17181c:paper);
            }
            label(269,256,input.empty()?"Type to search...":(input+"|").c_str(),input.size()>16?8:11,input.empty()?muted:paper);
            if(!input.empty()) label(401,256,"X",9,accent);
            for(unsigned j=0;j<rows;++j) {
                unsigned index=selected/rows*rows+j;
                if(index>=matches.size()) break;
                float y=306+j*44;
                box(153,y-19,494,38,5,index==selected?0x464449:0x2d3039);
                if(index==selected) box(153,y-17,4,34,2,accent);
                label(349,y,matches[index].name.c_str(),11,paper,0.3f);
                segment(552,y-11,552,y+11,1,0x626472);
                if(matches[index].builtin()) label(598,y,"FACTORY",8,accent);
                else label(598,y,"DELETE",9,0xffaaa2);
            }
            if(matches.empty()) label(400,387,bank==User && input.empty()?"Use SAVE AS to add a sound":"No matches",12,muted);
            if(selected>=rows) button(217,531,128,"PREVIOUS");
            if((selected/rows+1)*rows<matches.size()) button(583,531,128,"NEXT");
            std::string count=std::to_string(matches.empty()?0:selected+1)+" / "+std::to_string(matches.size());
            label(400,531,count.c_str(),11,muted);
            if(message.empty()) label(400,584,"Click to load   /   Arrows to browse   /   Enter to load",10,muted);
        } else {
            label(400,275,"PRESET NAME",11,muted);
            box(174,301,452,46,6,0x11141b);
            label(400,324,(input+"|").c_str(),13,paper);
            button(400,395,270,"SAVE",true);
            label(400,467,"Choose a unique name, up to 24 characters",11,muted);
        }
        if(!message.empty()) label(400,584,message.c_str(),11,accent);
    }
    bool onMouse(const MouseEvent& e) override {
        if (!e.press) {
            if (active==Count) return false;
            editParameter(active,false);
            active=Count;
            repaint();
            return true;
        }
        double x=e.pos.getX()*800/getWidth(), y=e.pos.getY()*828/getHeight();
        if(active!=Count) return true;
        if(field!=Count) {
            const auto& c=controls[field];
            if(std::abs(x-c.x)<=45 && std::abs(y-c.y-c.r-13)<=11) return true;
            if(input.empty() || e.button==DGL_NAMESPACE::kMouseButtonRight) closeEntry();
            else commitEntry();
            if(field!=Count) { closeEntry(); return true; }
        }
        if(page!=Closed || y>=780) { menuClick(x,y); return true; }
        unsigned id=hit(e.pos);
        const auto now=std::chrono::steady_clock::now();
        bool twice=id==lastClick && now-clickTime<std::chrono::milliseconds(420)
                    && std::hypot(x-clickX,y-clickY)<6;
        lastClick=Count;
        if(id==Count) return false;
        const auto& s=spec[id];
        if(e.button==DGL_NAMESPACE::kMouseButtonRight || (e.mod&DGL_NAMESPACE::kModifierAlt)) {
            apply(id,values[Keys]==OriginalMode ? originalDefault(id) : s.initial);
        } else if(s.stepped()) cycle(id);
        else if(twice || (e.mod&DGL_NAMESPACE::kModifierControl)) startEntry(id);
        else {
            clickX=x; clickY=y; clickTime=now; lastClick=id;
            active=id;
            lastY=e.pos.getY();
            editParameter(id,true);
            repaint();
        }
        return true;
    }
    bool onMotion(const MotionEvent& e) override {
        if(page!=Closed || field!=Count) return true;
        unsigned id=hit(e.pos);
        if (hover!=id) { hover=id; repaint(); }
        if (active==Count) return id!=Count;
        double dy=(lastY-e.pos.getY())*828/getHeight();
        lastY=e.pos.getY();
        if(!available(active)) return true;
        if(std::abs(e.pos.getY()*828/getHeight()-clickY)>2) lastClick=Count;
        adjust(active,dy*(values[Sensitivity]==0?0.12:values[Sensitivity]==1?0.5:1.0)/(active<Pad ? 480 : 180),e.mod & DGL_NAMESPACE::kModifierShift);
        return true;
    }
    bool onScroll(const ScrollEvent& e) override {
        lastClick=Count;
        if(page==Search && e.delta.getY()!=0) moveSelection(e.delta.getY()<0 ? 1 : -1);
        if(page!=Closed || field!=Count) return true;
        unsigned id=hit(e.pos);
        if (id==Count || active!=Count || spec[id].stepped()) return false;
        editParameter(id,true);
        bool fine=e.mod & DGL_NAMESPACE::kModifierShift;
        if(values[Keys]==OriginalMode) {
            double step=fractional(id,values) ? (fine?0.001:0.01) : 1;
            adjust(id,e.delta.getY()*step/127.,false);
        }
        else if (id<Pad || id==Pitch || id==Pitch+1)
            change(id,values[id]+e.delta.getY()*(fine ? 0.01 : 0.1));
        else adjust(id,e.delta.getY()*0.01,fine);
        editParameter(id,false);
        return true;
    }

    static Color rgb(int c,float a=1) { return Color(c>>16,(c>>8)&255,c&255,a); }
    void strokeInk(float w=1.55f,int c=ink) {
        strokeWidth(w); strokeColor(rgb(black() && c==ink ? 0xf2eeec:c)); stroke();
    }
    void box(float x,float y,float w,float h,float r,int c) {
        beginPath(); roundedRect(x,y,w,h,r); fillColor(rgb(c)); fill();
    }
    void frame(float x,float y,float w,float h) {
        beginPath(); roundedRect(x,y,w,h,10); strokeInk(1.7);
    }
    void dot(float x,float y,float r,int c) {
        beginPath(); circle(x,y,r); fillColor(rgb(c)); fill();
    }
    void gloss(float x,float y,float radius,const Paint& material) {
        beginPath(); circle(x,y,radius); fillPaint(material); fill();
    }
    void shadow(float x,float y,float r) {
        float dx=x+0.23f*r, dy=y+0.23f*r;
        gloss(dx,dy,1.58f*r,radialGradient(dx,dy,r*0.55f,r*1.58f,rgb(0x211920,0.34f),rgb(ink,0)));
    }
    void label(float x,float y,const char* s,float size=11.6f,int c=ink,float spacing=0.65f) {
        fontSize(size*1.14f); textLetterSpacing(spacing);
        textAlign(ALIGN_CENTER|ALIGN_MIDDLE);
        fillColor(rgb(black() && c==ink ? 0xf2eeec:c)); text(x,y,s);
        if (size>=10) text(x+0.38f,y,s);
    }
    void segment(float x,float y,float endX,float endY,float w=1.6f,int c=ink) {
        beginPath(); moveTo(x,y); lineTo(endX,endY); strokeInk(w,c);
    }
    void arrow(float x,float y,float angle) {
        save(); translate(x,y); rotate(angle);
        beginPath(); moveTo(0,0); lineTo(-4.4f,-8); lineTo(4.4f,-8);
        closePath(); fillColor(rgb(black()?0xffffff:ink)); fill(); restore();
    }
    void badge(float x,float y,const char* s) {
        box(x-55,y-1,110,21,5,ink);
        label(x,y+9,s,12,0xfffcf8,0.9f);
    }

    // Concentric lathe marks and radial reflections, shared by every metal cap.
    void makeSteel() {
        constexpr unsigned size=192;
        std::array<unsigned char,size*size*4> pixels;
        unsigned seed=41;
        for (unsigned y=0;y<size;++y) for (unsigned x=0;x<size;++x) {
            double u=x-95.5,v=y-95.5,r=std::hypot(u,v),a=std::atan2(v,u);
            seed=1664525u*seed+1013904223u;
            double light=187+35*std::cos(4*a+1.55)+14*std::cos(8*a-1.6)
                          +9*std::sin(2.6*r)+17*(double(seed>>24)/255-0.5)-0.16*v;
            int k=(y*size+x)*4;
            for (int c=0;c<3;++c) pixels[k+c]=std::clamp(int(light)+c,0,255);
            pixels[k+3]=255;
        }
        steel=createImageFromRGBA(size,size,pixels.data(),0);
    }
    void metal(float x,float y,float r) {
        gloss(x,y,r,linearGradient(x-r,y-r,x+r,y+r,rgb(0xffffff),rgb(0x434044)));
        gloss(x,y,r-1,imagePattern(x-r,y-r,2*r,2*r,0,steel,1));
    }
    void lamp(float x,float y,bool on,bool amber) {
        const int tint=amber ? 0xff920f : 0xff2922;
        dot(x,y,7.5f,0x151314);
        metal(x,y,6.6f);
        dot(x,y,5.6f,0x201617);
        if(on) {
            gloss(x,y,17,radialGradient(x,y,2,17,rgb(tint,0.64f),rgb(tint,0)));
            gloss(x,y,4.9f,radialGradient(x,y,0,5,rgb(0xfff7ce),rgb(tint)));
        } else dot(x,y,4.8f,0x661c22);
        dot(x-1.6f,y-2,1.1f,on ? 0xffffff : 0xcb8479);
    }
    void toggle(unsigned id,int direction) {
        auto [x,y,r,name]=controls[id];
        shadow(x,y,10);
        metal(x,y,10); dot(x,y,8,ink); metal(x,y,7); dot(x,y,5,0x110e11);
        float end=y+direction*8;
        segment(x,y,x,end,8,0x332f2e);
        segment(x-1,y,x-1,end,2.7f,0xf1ece7);
        metal(x,end,4.6f); dot(x,end,2.2f,0x6a6464);
        dot(x-1,end-1,1,0xffffff);
    }
    void pointer(float x,float y,float r,float a,int c,float width) {
        segment(x+std::sin(a)*r*0.57f,y-std::cos(a)*r*0.57f,
                x+std::sin(a)*r,y-std::cos(a)*r,width,c);
    }
    void chickenHead(float x,float y,float r,float a) {
        shadow(x,y,r);
        dot(x,y,r,0x100e10);
        gloss(x,y,r-1,linearGradient(x-r,y-r,x+r,y+r,rgb(0x77757b),rgb(0x030304)));
        gloss(x,y,r-2,linearGradient(x,y-r,x,y+r,rgb(0x050405),rgb(0x343338)));
        gloss(x-0.47f*r,y-r*0.41f,r*0.42f,radialGradient(x-r*0.47f,y-r*0.41f,0,r*0.4f,
                                                       rgb(0xffffff,0.65f),rgb(0xffffff,0)));
        save(); translate(x,y); rotate(a);
        box(-r*0.48f,-r,r*0.96f,r*2,5,0x09080a);
        beginPath(); roundedRect(-r*0.44f,-r+1,r*0.88f,2*r-2,4);
        fillPaint(linearGradient(-r*0.44f,0,r*0.44f,0,rgb(0x45454a),rgb(0x050505))); fill();
        box(-r*0.37f,-r+1,r*0.72f,r*2-3,3,0x080709);
        box(-1.5f,-r,3,r*0.8f,0.7f,0xfffefa); restore();
    }
    void dial(float x,float y,float r,float a) {
        for(int i=0;i<7;++i) {
            float t=(i-3)*pi/4;
            dot(x+std::sin(t)*(r+4),y-std::cos(t)*(r+4),2.6f,black()?0xeeeeee:ink);
        }
        shadow(x,y,r);
        dot(x,y,r,0x100f10);
        for(int i=0;i<10;++i) {
            float t=a+i*pi/5;
            float dx=x+std::sin(t)*r*0.79f,dy=y-std::cos(t)*r*0.79f;
            gloss(dx,dy,r*0.24f,linearGradient(dx-3,dy-5,dx+3,dy+5,rgb(0x67636a),rgb(0x060507)));
        }
        dot(x,y,r*0.83f,0x0d0b0e);
        pointer(x,y,r,a,0xffffff,2);
        metal(x,y,r*0.58f);
    }
    void tuner(float x,float y,float r,float a) {
        shadow(x,y,r); metal(x,y,r);
        for(int i=0;i<=50;++i) {
            float angle=(i-25)*pi/30;
            pointer(x,y,r-1,angle,ink,i%5 ? 0.6f : 1.4f);
        }
        metal(x,y,r-4);
        for(int i=0;i<=10;++i) {
            float angle=(i-5)*pi/6;
            char s[4]; std::snprintf(s,sizeof s,"%d",i);
            save(); translate(x,y); rotate(angle);
            label(0,8-r,s,6.6f,0x111111,0); restore();
        }
        dot(x,y,r-11,0x131014);
        for(int i=0;i<48;++i) {
            float t=i*pi/24;
            dot(x+(r-13)*std::sin(t),y-(r-13)*std::cos(t),0.7f,0x777276);
        }
        metal(x,y,r-15);
        dot(x+(r-19)*std::sin(a),y-(r-19)*std::cos(a),2.1f,0x100f10);
    }
    void knob(unsigned id) {
        auto [x,y,r,name]=controls[id];
        if(!available(id)) {
            dot(x,y,r,black()?0x45464c:0x939597);
            dot(x,y,r-3,black()?0x36373c:0xb8babc);
            pointer(x,y,r-4,(position(id)-0.5f)*pi*5/3,black()?0x727379:0x87888a,2);
            label(x,y+r+13,name,11,black()?0x94959b:0x626367);
            return;
        }
        float a=(position(id)-0.5f)*pi*5/3;
        if (id<Pad) tuner(x,y,r,a);
        else if (id>=RateA && id<=Volume) chickenHead(x,y,r,a);
        else dial(x,y,r,a);
        if(field==id) {
            float cy=y+r+13;
            box(x-45,cy-10,90,20,4,invalid?0xff7766:accent);
            box(x-43,cy-8,86,16,3,replaceText?0x455b79:0x11151c);
            const auto text=input+(replaceText?"":"|");
            label(x,cy,text.c_str(),text.size()>8?8:10,paper,0);
            return;
        }
        bool readout=(hover==id && page==Closed && field==Count) || active==id;
        char s[32];
        if(values[Keys]==OriginalMode) std::snprintf(s,sizeof s,fractional(id,values)?"%.3f":"%.0f",double(patchValue(id,values)));
        else if (id<Pad && values[Units]) std::snprintf(s,sizeof s,"%.2f st",note(values,id));
        else if (id<Pad) std::snprintf(s,sizeof s,"%.2f Hz",hz(note(values,id)));
        else std::snprintf(s,sizeof s,"%.2f %s",values[id],spec[id].unit);
        label(x,y+r+13,readout?s:name,readout ? 10.5f : 12.0f);
    }
    void contact(unsigned i) {
        auto [x,y,r,name]=controls[Pad+i];
        if(!available(Pad+i)) {
            box(x-r,y-51,2*r,104,9,black()?0x414248:0x98989a);
            for(float dy : {-12.f,28.f}) dot(x,y+dy,17,black()?0x55565b:0xbebec0);
            char n[]={char('1'+i),0};
            label(x,y-41,n,11,0xdedede);
            return;
        }
        bool on=values[Pad+i]>0.5f;
        box(x-r,y-51,2*r,104,9,on ? 0x833826 : black()?0xeeeeee:ink);
        char s[]={char('1'+i),0};
        label(x,y-41,s,12,black()&&!on?0x111111:0xfaf8f5);
        for(float dy : {-12.f,28.f}) {
            dot(x,y+dy,19,0x080708);
            metal(x,y+dy,17.8f);
        }
        if (on) dot(x+13,y-41,3,0xffbc75);
    }
    void upperPanel() {
        frame(16,14,192,187); frame(208,14,384,187); frame(592,14,192,187);
        badge(71,201,"HYPER LFO"); badge(400,201,"MOD DELAY"); badge(729,201,"DISTORTION");
        lamp(112,68,values[LfoLamp]>0.5f,false); lamp(736,150,true,true);
        label(64,43,"AND"); label(64,94,"OR"); label(160,43,"SYNC");
        toggle(Logic,values[Logic]?1:-1); toggle(Link,values[Link]?-1:1);
        beginPath(); moveTo(153,91); lineTo(122,91); quadTo(115,91,115,98);
        lineTo(115,143); quadTo(115,150,108,150); lineTo(106,150); strokeInk();
        arrow(100,150,pi/2); arrow(160,90,pi); segment(160,95,160,116);
        for(unsigned id : {RateA,RateB,Depth1,Depth2,Time1,Time2,Feedback,DelayMix,Drive,Volume,DistMix})
            knob(id);
        label(448,43,"SELF"); label(448,94,"LFO");
        toggle(DelaySource,int(values[DelaySource])-1);
        toggle(Wave,values[Wave]?-1:1);
        beginPath(); moveTo(536,45); lineTo(536,37); lineTo(544,37); lineTo(544,45);
        lineTo(552,45); lineTo(552,37); strokeInk();
        beginPath(); moveTo(536,98); lineTo(540,91); lineTo(548,98); lineTo(552,91); strokeInk();
        for(float x:{256.f,352.f}) {
            arrow(x,113,0);
            beginPath(); moveTo(x+171,68); lineTo(x+157,68); quadTo(x+148,68,x+148,77);
            lineTo(x+148,85); quadTo(x+148,94,x+139,94); lineTo(x+128,94); strokeInk();
            arrow(x+120,94,pi/2);
        }
    }
    void middlePanel() {
        label(707,248,"LYRA-LGK",19,ink,0.9f);

        label(707,271,"DRONE SYNTH",12,ink,1.8f);
        label(707,288,"wavelogik",10.0f,ink,1.5f);
        knob(Glide);
        save();
        if(!available(Quantize)) globalAlpha(0.35f);
        label(138,241,"SNAP",10); toggle(Quantize,values[Quantize]?-1:1);
        label(138,289,"FREE",10);
        restore();
        for(unsigned j=0;j<2;++j) { knob(Hold+j); knob(Pitch+j); }
        label(352,262,"TOTAL FB"); label(448,262,"VIBRATO");
        toggle(Total,values[Total]?-1:1); toggle(Vibrato,values[Vibrato]?-1:1);
        label(381,320,"34"); label(419,320,"56");
        label(381,335,"78"); label(419,335,"12");
        for (int y:{320,335}) { segment(394,y,401,y); arrow(407,y,-pi/2); }
        toggle(Switch,values[Switch]?-1:1);
        for(unsigned j=0;j<4;++j) {
            float x=controls[Source+j].x;
            float dx=controls[Mod+j].x;
            float sign=dx<x?-1:1;
            beginPath(); moveTo(x,363); lineTo(dx-10*sign,363);
            quadTo(dx,363,dx,373); lineTo(dx,424); strokeInk();
            arrow(dx,432,0);
            unsigned src=values[Switch] ? (j+3)%4 : (j^1);
            char s[]={char('1'+2*src),char('2'+2*src),0};
            label(x,339,s); label(x,390,"LFO"); label(x,406,"FB CV");
            toggle(Source+j,int(values[Source+j])-1);
        }
    }
    void lowerPanel() {
        for(unsigned j=0;j<4;++j) {
            float x=112+192*j;
            frame(x-96,475,192,198);
            knob(Mod+j); knob(Sharp+j);
            toggle(Fast+j,values[Fast+j]?-1:1);
            label(x,665,"FAST");
        }
        for(unsigned i=0;i<8;++i) { knob(Tune+i); contact(i); }
    }
    void onNanoDisplay() override {
        save(); scale(getWidth()/800.f,getHeight()/828.f);
        fontFace("Panel");

        beginPath(); rect(0,0,800,780);
        fillPaint(linearGradient(0,0,760,780,rgb(theme().top),rgb(theme().bottom)));
        fill();
        beginPath(); roundedRect(2,2,796,776,5);
        strokePaint(boxGradient(0,0,800,780,6,9,rgb(0xffffff,0.6f),rgb(ink,0.45f)));
        strokeWidth(4); stroke();
        upperPanel(); middlePanel(); lowerPanel(); menus();
        restore();
    }
public:
    Panel() : Panel(Appearance::read()) {}
    ~Panel() override { storeWidth(getWidth()); }
    explicit Panel(Appearance a) : UI(a.width,a.height()), appearance(a) {
        values[Finish]=float(a.theme);
        static const unsigned char font[]={
#include "build/font.inc"
        };
        createFontFromMemory("Panel",font,sizeof font,false);
        makeSteel();
        setGeometryConstraints(600,621,true);
        controls[Switch]={400,363,15,""};
        controls[Total]={352,289,15,""};
        controls[Vibrato]={448,289,15,""};
        controls[Quantize]={138,264,15,""};
        controls[Glide]={64,259,20,"GLIDE"};
        for (unsigned i=0;i<8;++i) {
            float x=64+i*96;
            controls[Tune+i]={x,574,34,"TUNE"};
            controls[Pad+i]={x,723,24,""};
        }
        for (unsigned j=0;j<4;++j) {
            float x=112+j*192;
            float offset=(j%2)?48:-48;
            controls[Sharp+j]={x-offset,471,26,"SHARP"};
            controls[Mod+j]={x+offset,471,26,"MOD"};
            controls[Fast+j]={x,640,15,""};
            controls[Source+j]={x,363,15,""};
        }
        for (unsigned j=0;j<2;++j) {
            float x=208+j*384;
            controls[Pitch+j]={x,363,26,"PITCH"};
            controls[Hold+j]={x,259,26,"HOLD"};
        }
        controls[RateA]={64,149,28,"FREQ A"};
        controls[RateB]={160,149,28,"FREQ B"};
        controls[Logic]={64,68,15,""};
        controls[Link]={160,68,15,""};
        controls[Time1]={256,149,28,"TIME 1"};
        controls[Time2]={352,149,28,"TIME 2"};
        controls[Feedback]={448,149,28,"FB"};
        controls[DelayMix]={544,149,28,"MIX"};
        controls[Depth1]={256,54,28,"MOD"};
        controls[Depth2]={352,54,28,"MOD"};
        controls[DelaySource]={448,68,15,""};
        controls[Wave]={544,68,15,""};
        controls[Drive]={640,54,28,"DRIVE"};
        controls[DistMix]={640,149,28,"MIX"};
        controls[Volume]={736,54,28,"VOLUME"};
    }
};
UI* createUI() { return new Panel; }
END_NAMESPACE_DISTRHO
