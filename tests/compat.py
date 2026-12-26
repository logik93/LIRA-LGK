"""Run from the root with the path to the released 1.5.0 VST3 bundle."""
import sys

import numpy as np
from pedalboard import load_plugin


def render(plugin):
    events = [(bytes([144, 36, 127]), 0.1), (bytes([128, 36, 0]), 0.8)]
    audio = plugin(events, duration=1.5, sample_rate=48000, num_channels=2, buffer_size=257)
    assert np.isfinite(audio).all() and np.max(np.abs(audio)) > 0.01
    return audio


old = load_plugin(sys.argv[1])
old._get_parameter("MIDI mode").raw_value = 1
old._get_parameter("Tune 1").raw_value = 0.612
# Process the host's pending edits before capturing processor state.
expected = render(old)
state = old.raw_state
new = load_plugin("bin/LYRA-LGK.vst3")
new.raw_state = state
assert new._get_parameter("MIDI mode").raw_value == 1
assert new._get_parameter("LIRA-8 tuning").raw_value == 0
actual = render(new)
print("VST3 maximum absolute difference", np.max(np.abs(actual - expected)))
assert np.array_equal(expected, actual)
