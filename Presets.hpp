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
    v=copy;
    return true;
}
}
