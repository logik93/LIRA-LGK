#include "DistrhoUI.hpp"
#include "Parameters.hpp"
#include <cstdio>
#include "Presets.hpp"
#include <sstream>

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
    Values values = defaults();
    unsigned active=Count, hover=Count;
    double lastY=0;

    static bool logScale(unsigned id) { return id==RateA || id==RateB || id==Glide; }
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
        for (unsigned i=0; i<=Finish; ++i) {
            const auto& c=controls[i];
            bool pad = i>=Pad && i<Fast;
            if (std::abs(x-c.x)<=c.r+3 && std::abs(y-c.y)<=(pad ? 50 : c.r+4))
                return i;
        }
        return Count;
    }
    void parameterChanged(uint32_t id, float value) override {
        if (id<Count) { values[id]=spec[id].limit(value); repaint(); }
    }
    enum Page { Closed, Settings, Search, Save, Number };
    Page page=Closed;
    unsigned field=0, offset=0;
    std::string input, message;
    std::vector<std::string> names, matches;
    bool black() const { return values[Finish]==2; }
    void apply(unsigned i,float v) {
        editParameter(i,true); change(i,v); editParameter(i,false);
    }
    void filterNames() {
        matches.clear(); offset=0;
        auto lower=[](std::string s){
            for(char& c:s) if(c>='A'&&c<='Z') c+='a'-'A';
            return s;
        };
        for(auto& n:names) if(lower(n).find(lower(input))!=std::string::npos) matches.push_back(n);
    }
    void openPage(Page next) {
        page=next; input.clear(); message.clear(); repaint();
        if(next!=Search) return;
        names.clear();
        try {
            if(fs::exists(library())) for(auto& entry:fs::directory_iterator(library())) {
                auto p=entry.path();
                auto s=p.stem().string();
                if(p.extension()==".lgk" && s.find("sound-")==0 && validName(s.substr(6)))
                    names.push_back(s.substr(6));
            }
        } catch(...) { message="Cannot read presets"; }
        std::sort(names.begin(),names.end());
        filterNames();
    }
    void submit(unsigned row=0) {
        try {
            if(page==Save) {
                if(!savePreset(input,values)) { message="Choose a new name or check folder access"; return; }
            } else if(page==Search) {
                if(offset+row>=matches.size()) return;
                auto v=values;
                if(!loadPreset(matches[offset+row],v)) { message="Invalid preset"; return; }
                for(unsigned i=0;i<Finish;++i) apply(i,v[i]);
            } else if(page==Number) {
                std::istringstream parser(input);
                parser.imbue(std::locale::classic());
                double v;
                message="Invalid or out of range";
                if(!(parser>>v) || !parser.eof()) return;
                if(field<Pad) {
                    if(!values[Units]) {
                        if(v<=0) return;
                        v=69+12*std::log2(v/440);
                    }
                    v-=values[Pitch+field/4];
                }
                if(!(v>=spec[field].low && v<=spec[field].high)) return;
                apply(field,v);
            }
            openPage(Closed);
        } catch(...) { message="File access failed"; }
    }
    bool onKeyboard(const KeyboardEvent& e) override {
        if(page==Closed) return false;
        if(!e.press) return true;
        repaint();
        if(e.key==27) openPage(Closed);
        else if(e.key==13 || e.key==DGL_NAMESPACE::kKeyPadEnter) submit();
        else if(page!=Settings) {
            message.clear();
            if(e.key==8 && !input.empty()) input.pop_back();
            else if(e.key>=32 && e.key<127 && input.size()<24) {
                char c=char(e.key);
                if(c==',') c='.';
                if(page==Number ? std::string("0123456789.-").find(c)!=std::string::npos
                                : validName(input+c)) input+=c;
            }
            if(page==Search) filterNames();
        }
        return true;
    }
    const unsigned options[5]={Keys,Units,Quantize,Sensitivity,Finish};
    void cycle(unsigned id) { apply(id,values[id]>=spec[id].high?0:values[id]+1); }
    void menuClick(double x,double y) {
        repaint();
        if(y>=780) {
            if(x<200) { openPage(Closed); cycle(Keys); }
            else openPage(x<400?Search:x<600?Save:Settings);
        } else if(x<165 || x>635 || y<184 || y>596 || (x>578 && y<240)) openPage(Closed);
        else if(page==Settings) {
            for(unsigned j=0;j<5;++j) if(std::abs(y-273-60*j)<23) cycle(options[j]);
        } else if(page==Search) {
            for(unsigned j=0;j<5;++j) if(std::abs(y-327-40*j)<19) submit(j);
            if(y>509 && y<550) {
                if(x<400 && offset>=5) offset-=5;
                if(x>=400 && offset+5<matches.size()) offset+=5;
            }
        } else if(y>=315 && y<=370) submit();
    }
    void menus() {
        box(0,780,800,48,0,0x141519);
        const char* tabs[]={values[Keys]?"MIDI   KEYS":"MIDI   PADS","PRESETS","SAVE AS","SETTINGS"};
        for(unsigned j=0;j<4;++j)
            label(100+j*200,804,tabs[j],12,j==0?0xffba70:0xffffff);
        if(page==Closed) return;
        box(165,184,470,412,14,0x222329);
        const char* titles[]={"","SETTINGS","SEARCH PRESETS","SAVE AS",spec[field].name};
        label(400,218,titles[page],16,0xffffff);
        label(603,216,"X",15,0xffffff);
        auto button=[&](float x,float y,float width,const char* s){
            box(x-width/2,y-17,width,34,6,0x393a42);
            label(x,y,s,11,0xffffff);
        };
        if(page==Settings) {
            const char* captions[]={"MIDI","TUNE DISPLAY","QUANTIZE","MOUSE","PANEL"};
            for(unsigned j=0;j<5;++j) {
                unsigned i=options[j];
                label(284,273+j*60,captions[j],11,0xffffff);
                button(501,273+j*60,195,spec[i].choices[int(values[i])]);
            }
        } else {
            button(400,271,402,(input+"|").c_str());
            if(page==Search) {
                for(unsigned j=0;j<5 && offset+j<matches.size();++j)
                    button(400,327+j*40,402,matches[offset+j].c_str());
                if(matches.empty()) label(400,381,"No matches",12,0xffffff);
                button(295,530,188,"PREVIOUS"); button(505,530,188,"NEXT");
            } else {
                button(400,342,216,page==Save?"SAVE":"APPLY");
                label(400,410,page==Save?"Enter a new preset name":field<Pad?
                      (values[Units]?"Semitones (MIDI 69 = A4)":"Frequency in Hz"):spec[field].unit,12,0xffffff);
            }
        }
        if(!message.empty()) label(400,570,message.c_str(),11,0xffbd78);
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
        if(page!=Closed || y>=780) { menuClick(x,y); return true; }
        unsigned id=hit(e.pos);
        if(id<Count && !spec[id].stepped() && (e.button==2 || (e.mod&DGL_NAMESPACE::kModifierControl))) {
            field=id; openPage(Number); return true;
        }
        if (id==Count || active!=Count) return false;
        editParameter(id,true);
        const auto& s=spec[id];
        if (e.mod&DGL_NAMESPACE::kModifierAlt) change(id,s.initial);
        else if (s.stepped()) change(id,values[id]>=s.high ? 0 : values[id]+1);
        else {
            active=id;
            lastY=e.pos.getY();
            repaint();
            return true;
        }
        editParameter(id,false);
        return true;
    }
    bool onMotion(const MotionEvent& e) override {
        unsigned id=hit(e.pos);
        if (hover!=id) { hover=id; repaint(); }
        if (active==Count) return id!=Count;
        double dy=(lastY-e.pos.getY())*828/getHeight();
        lastY=e.pos.getY();
        adjust(active,dy*(values[Sensitivity]==0?0.12:values[Sensitivity]==1?0.5:1.0)/(active<Pad ? 480 : 180),e.mod & DGL_NAMESPACE::kModifierShift);
        return true;
    }
    bool onScroll(const ScrollEvent& e) override {
        if(page!=Closed) return true;
        unsigned id=hit(e.pos);
        if (id==Count || active!=Count || spec[id].stepped()) return false;
        editParameter(id,true);
        bool fine=e.mod & DGL_NAMESPACE::kModifierShift;
        if (id<Pad || id==Pitch || id==Pitch+1)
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
    void screw(float x,float y) {
        dot(x,y,7,0x766f6f); metal(x,y,6);
        segment(x-3,y,x+3,y,1.6f); segment(x,y-3,x,y+3,1.6f);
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
        float a=(position(id)-0.5f)*pi*5/3;
        if (id<Pad) tuner(x,y,r,a);
        else if (id>=RateA && id<=Volume) chickenHead(x,y,r,a);
        else dial(x,y,r,a);
        bool readout=hover==id || active==id;
        char s[32];
        if (id<Pad && values[Units]) std::snprintf(s,sizeof s,"%.2f st",note(values,id));
        else if (id<Pad) std::snprintf(s,sizeof s,"%.2f Hz",hz(note(values,id)));
        else std::snprintf(s,sizeof s,"%.2f %s",values[id],spec[id].unit);
        label(x,y+r+13,readout?s:name,readout ? 10.5f : 12.0f);
    }
    void contact(unsigned i) {
        auto [x,y,r,name]=controls[Pad+i];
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
        screw(112,68); screw(736,150);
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
        // Two additional controls occupy the free space on the left.
        knob(Glide);
        label(138,241,"SNAP",10); toggle(Quantize,values[Quantize]?-1:1);
        label(138,289,"FREE",10);
        box(70,305,62,20,10,0x535356);
        dot(81,315,7,0xf7f8f6); dot(121,315,7,0xe29aa3);
        dot(101,315,7,0x111111); dot(values[Finish]==2?101:values[Finish]?121:81,315,3,black()?0xffffff:ink);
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
        bool rose=values[Finish]==1;
        beginPath(); rect(0,0,800,780);
        fillPaint(linearGradient(0,0,760,780,rgb(black()?0x222327:rose?0xf0b1b8:0xffffff),rgb(black()?0x222327:rose?0xd5939b:0xe6e9e9)));
        fill();
        beginPath(); roundedRect(2,2,796,776,5);
        strokePaint(boxGradient(0,0,800,780,6,9,rgb(0xffffff,0.6f),rgb(ink,0.45f)));
        strokeWidth(4); stroke();
        upperPanel(); middlePanel(); lowerPanel(); menus();
        restore();
    }
public:
    Panel() : UI(800,828) {
        static const unsigned char font[]={
#include "build/font.inc"
        };
        createFontFromMemory("Panel",font,sizeof font,false);
        makeSteel();
        setGeometryConstraints(600,621,true);
        controls[Finish]={101,315,30,""};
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
