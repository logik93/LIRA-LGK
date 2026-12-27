"""Run from the repository root with pedalboard, mido and numpy installed."""
import numpy as np
from pedalboard import load_plugin

synth = load_plugin("bin/LYRA-LGK.vst3")
rate = 48000
assert synth.is_instrument
synth._get_parameter("MIDI mode").raw_value = 0  # Test the LGK Pads engine.
print("Loaded", synth.name)
events = [(bytes([144, 36, 127]), 0.1), (bytes([128, 36, 0]), 1.1)]
audio = synth(events, duration=1.6, sample_rate=rate, num_channels=2, buffer_size=256)
assert audio.shape == (2, 76800) and np.isfinite(audio).all()
assert np.max(np.abs(audio[:, :4800])) == 0
assert np.max(np.abs(audio[:, -4800:])) < 1e-5
segment = audio[0, 14400:48000]
assert np.max(segment) > 0.05
crossings = np.where((segment[:-1] < 0) & (segment[1:] >= 0))[0]
pitch = rate / np.mean(np.diff(crossings))
print("Voice 1:", pitch, "Hz")
assert abs(pitch - 55) < 0.05
print("VST3 OK")

# One cent is much smaller than a step of a 7-bit knob over this range.
tune = next(param for name, param in synth.parameters.items() if name.startswith("tune_1"))
tune.raw_value = (33.01 + 16) / 109
assert abs(tune.raw_value * 109 - 16 - 33.01) < 0.0001
audio = synth(events, duration=1.6, sample_rate=rate, num_channels=2, buffer_size=511, reset=False)
segment = audio[0, 14400:48000]
crossings = np.where((segment[:-1] < 0) & (segment[1:] >= 0))[0]
pitch = rate / np.mean(np.diff(crossings))
print("One cent up:", pitch, "Hz")
assert abs(pitch - 55 * 2**(1/1200)) < 0.005
