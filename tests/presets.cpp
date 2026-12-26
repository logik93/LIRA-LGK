#include "../Presets.hpp"
#include <cassert>
int main() {
    using namespace lgk;
    auto sound=defaults();
    sound[Tune]=45;
    sound[Pad]=1;
    assert(!savePreset("../invalid",sound));
    assert(savePreset("First test",sound));
    assert(!savePreset("First test",sound));
    auto loaded=defaults();
    loaded[Finish]=1;
    loaded[Keys]=1;
    assert(loadPreset("First test",loaded));
    assert(loaded[Tune]==45 && loaded[Pad]==1 && loaded[Finish]==1 && loaded[Keys]==1);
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
