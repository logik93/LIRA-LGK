"""Measure the first LIRA-8 oscillator in a fresh VST3 at 48 kHz."""
import numpy as np
from pedalboard import load_plugin

synth = load_plugin("bin/LYRA-LGK.vst3")
param = synth._get_parameter
assert param("MIDI mode").raw_value == 1
assert param("LIRA-8 tuning").raw_value == 1
assert param("Quantize").raw_value == 0
print("Startup: LIRA-8, Smooth, Free")
param("Pitch 1234").raw_value = 64 / 127
param("Dist Mix").raw_value = 0
# The original bank pitch is a frequency multiplier.
ratio = 0.01 + 1.99 * 64 / 127
note = 45 - 12 * np.log2(ratio)
raw = (note + 16) * 127 / 109
param("Tune 1").raw_value = raw / 127
print("TUNE 1", raw)
for mode in ("Smooth", "Classic"):
    if mode == "Classic":
        param("LIRA-8 tuning").raw_value = 0
    events = [(bytes([144, 36, 127]), 0.05), (bytes([128, 36, 0]), 2.8)]
    audio = synth(events, duration=3, sample_rate=48000, num_channels=2, buffer_size=257)
    assert np.isfinite(audio).all()
    x = audio[0, 36000:132000].astype(float)
    i = np.where((x[:-1] < 0) & (x[1:] >= 0))[0]
    t = i - x[i] / (x[i+1] - x[i])
    hz = 48000 * (len(t)-1) / (t[-1]-t[0])
    print(mode, hz, "Hz", 1200 * np.log2(hz/110), "cents")
    target = 110 if mode == "Smooth" else 110 * 2**((round(raw)-raw)*109/127/12)
    assert abs(hz - target) < 0.002
