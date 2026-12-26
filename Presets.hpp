#pragma once
#include "Parameters.hpp"
#include <filesystem>
#include <fstream>
#include <vector>
#include <iomanip>
#include <cstdlib>
namespace lgk {
namespace fs=std::filesystem;
inline fs::path library() {
#ifdef _WIN32
    auto home=std::getenv("USERPROFILE");
#else
    auto home=std::getenv("HOME");
#endif
    if(!home) throw std::runtime_error("Missing home");
    return fs::path(home)/".lyra-lgk"/"presets";
}
inline bool validName(const std::string& name) {
    return name.size()<=24 && name.find_first_not_of(' ')!=std::string::npos &&
        name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_")==std::string::npos;
}
inline bool deletePreset(const std::string& name) {
    if(!validName(name)) return false;
    const auto path=library()/("sound-"+name+".lgk");
    if(!fs::is_regular_file(fs::symlink_status(path))) return false;
    return fs::remove(path);
}
inline bool savePreset(const std::string& name,const Values& v) {
    if(!validName(name)) return false;
    fs::create_directories(library());
    auto file=library()/("sound-"+name+".lgk");
    if(fs::exists(file)) return false;
    std::ofstream out(file);
    out.imbue(std::locale::classic());
    out<<"LGK1\n"<<std::setprecision(9);
    for(unsigned i=0;i<Finish;++i) out<<v[i]<<'\n';
    // Older readers ignore trailing fields. Classic files stay byte-compatible.
    if(v[SmoothTuning]) out<<"SmoothTuning 1\n";
    out.close();
    return bool(out);
}
inline bool loadPreset(const std::string& name,Values& v) {
    if(!validName(name)) return false;
    std::ifstream in(library()/("sound-"+name+".lgk"));
    in.imbue(std::locale::classic());
    std::string magic;
    if(!(in>>magic) || magic!="LGK1") return false;
    auto copy=v;
    for(unsigned i=0;i<Finish;++i)
        if(!(in>>copy[i]) || spec[i].limit(copy[i])!=copy[i]) return false;
    copy[SmoothTuning]=0;
    std::string option;
    if(in>>option) {
        if(option!="SmoothTuning" || !(in>>copy[SmoothTuning]) || copy[SmoothTuning]!=1) return false;
    }
    v=copy;
    return true;
}
}

namespace lgk {
struct Appearance {
    unsigned width=800;
    int theme=2;
    unsigned height() const { return (width*207+100)/200; }

    static Appearance read() noexcept {
        try {
            std::ifstream file(library().parent_path()/"appearance.txt");
            Appearance a;
            if(file>>a.width>>a.theme && a.width>=600 && a.width<=4096 &&
               a.theme>=0 && a.theme<=spec[Finish].high) return a;
        } catch(...) {}
        return {};
    }
    void save() const noexcept {
        try {
            auto dir=library().parent_path();
            fs::create_directories(dir);
            std::ofstream(dir/"appearance.txt")<<width<<' '<<theme<<'\n';
        } catch(...) {} // Keep the editor usable on read-only home directories.
    }
};
}
