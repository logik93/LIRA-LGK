#include "../Presets.hpp"
#include <cassert>
int main() {
    using namespace lgk;
    assert(Appearance::read().width==800);
    Appearance{700,3}.save();
    auto prefs=Appearance::read();
    assert(prefs.width==700 && prefs.height()==725 && prefs.theme==3);
    std::ofstream(library().parent_path()/"appearance.txt")<<"99999 42";
    assert(Appearance::read().theme==2);
    auto sound=defaults();
    sound[SmoothTuning]=0;
    sound[Tune]=45;
    sound[Pad]=1;
    assert(!savePreset("../invalid",sound));
    assert(savePreset("First test",sound));
    assert(!savePreset("First test",sound));
    auto loaded=defaults();
    loaded[Finish]=1;
    loaded[Keys]=1;
    loaded[SmoothTuning]=1;
    assert(loadPreset("First test",loaded));
    assert(loaded[Tune]==45 && loaded[Pad]==1 && loaded[Finish]==1 && loaded[Keys]==1);
    assert(loaded[SmoothTuning]==0);
    sound[SmoothTuning]=1;
    sound[Tune]=originalControl(Tune,64.125);
    assert(savePreset("Fractional",sound));
    assert(loadPreset("Fractional",loaded));
    assert(loaded[SmoothTuning]==1);
    assert(std::abs(patchValue(Tune,loaded)-64.125)<0.00001);
    assert(loadPreset("First test",loaded));
    std::ofstream(library()/"sound-Broken.lgk")<<"LGK1 12";
    assert(!loadPreset("Broken",loaded) && loaded[Tune]==45);
    assert(!deletePreset("../invalid"));
    assert(deletePreset("First test"));
    assert(!deletePreset("First test"));
    assert(!loadPreset("First test",loaded));
    assert(fs::exists(library()/"sound-Broken.lgk"));
    fs::create_directory(library()/"sound-folder.lgk");
    assert(!deletePreset("folder"));
}
