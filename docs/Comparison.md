# LYRA-LGK 2.0.0 tuning measurements

New instances open in LIRA-8, Smooth, Free. The following test settings apply only to the measurement. The startup sound is unchanged apart from the engine and tuning selection.

## One oscillator at 110 Hz

The test triggered voice 1 alone at 48 kHz with left PITCH set to 64, quantization off, vibrato off and dry effects. The original patch multiplies the oscillator frequency by `0.01 + 1.99 × 64 / 127`. Compensating for that multiplier gives TUNE 1 = 70.81615084 for a 110 Hz target. Frequency was measured between interpolated positive zero crossings after the attack and tuning ramp.

| Mode | Effective TUNE 1 | Measured frequency | Offset from 110 Hz |
| --- | ---: | ---: | ---: |
| Smooth | 70.81615 | 110.00003 Hz | +0.0005 cents |
| Classic | 71 | 111.00715 Hz | +15.779 cents |

These values come from the direct engine test. The Linux x64 VST3 test at 48 kHz measured 109.99997 Hz in Smooth and 111.00714 Hz in Classic. The difference is caused by rounding at this particular control position. Changing the bank pitch or using Snap changes the result.

## Reference patch

Both modes were compared against the independent patch at the five rates and block sizes below. Smooth received fractional controls and Classic received rounded values. Maximum absolute sample error was zero in each matching pair.

## Original engine introduced in 1.5.0

The LIRA-8 mode runs the [original patch and abstractions](https://github.com/MikeMorenoDSP/LIRA-8/tree/6a6b6cbc3359a20d7741c9270c7690ab6b21c92a/LIRA-8_Plugin/LIRA-8). The embedded copy adds a receiver to clear the delay lines and filters on preset loads. The other modes run the C++ engine documented below.

## Output comparison

On Linux x64, the [test host](../tests/reference.cpp) loaded the on-disk patch into its own static libpd runtime and the packaged CLAP into the same process with a second copy of libpd. Both received the same 47 parameter values and MIDI triggers. The patch used FM, vibrato, delay and distortion. Each run started fresh and lasted approximately four seconds. The test compared every output value directly, without gain correction, resampling or time alignment.

| Sample rate | Host block | Samples across both channels | Maximum absolute error |
| ---: | ---: | ---: | ---: |
| 44,100 Hz | 64 | 352,768 | 0 |
| 48,000 Hz | 128 | 384,000 | 0 |
| 48,000 Hz | 257 | 383,958 | 0 |
| 96,000 Hz | 511 | 767,522 | 0 |
| 192,000 Hz | 512 | 1,536,000 | 0 |

These results cover the specified inputs and libpd version. A different host, runtime, random state, event timing or floating-point implementation can change the output. The tests do not compare a historical Camomile binary or the physical SOMA synthesizer.

## LGK engine measurements from 1.4.0

## Oscillator comparison

Reference source: [Mike Moreno DSP, LIRA-8 plug-in](https://github.com/MikeMorenoDSP/LIRA-8/tree/master/LIRA-8_Plugin/LIRA-8). The test ran the original `abs/os.triangle~.pd` in Pure Data 0.55.2 at 48 kHz with 440 Hz input and 0.53125 pulse width. Both C++ builds used a constant MIDI 69, gate level 1, unity frequency multiplier and the two SHARP endpoints. Each run lasted one second. Measurements below are standard deviations of the final 24,000 samples before mixing, with no phase alignment or level matching.

| Signal | LIRA-8 | LGK 1.3.1 | LGK 1.4.0 |
| --- | ---: | ---: | ---: |
| Pulse | 0.583767 | 0.773298 | 0.583767 |
| Triangle | 0.580766 | 0.577158 | 0.580765 |

Mean absolute sample error relative to the reference was 0.000031 for pulse and 0.000050 for triangle in 1.4.0. These measurements cover one sustained pitch. They do not establish full plug-in equivalence.

## Tuning

The original `prm.tune.pd` sends a 23.22 ms frequency ramp to Pure Data's `line~`. We tested this object with a 220 to 440 Hz step and the same duration, using 64-sample blocks. The LGK engine received MIDI 57 to 69 with GLIDE set to 23.22 ms for this test. Production defaults remain at 16 ms. The LGK time constant applies to the semitone distance.

| Elapsed samples at 48 kHz | Pure Data line~ | LGK 1.4.0 |
| --- | ---: | ---: |
| 480 | 317.06 Hz | 280.39 Hz |
| 1115 | 440.00 Hz | 341.00 Hz |
| 3344 | 440.00 Hz | 425.08 Hz |

## Signal path

The pulse uses PolyBLEP edge correction. A one-pole filter at the greater of 100 Hz and one quarter of oscillator frequency produces the triangle path. SHARP blends the two using a squared control. Hyper LFO uses bipolar multiplication or averaging for voice modulation and independent averaged pulse and triangle outputs for delay. LINK changes B's rate by up to 50% in either direction.

The pair feedback path has a 3 Hz high-pass. Delay processing uses 1 Hz high-pass, 4 kHz low-pass, level-dependent gain and 689 Hz modulation filtering. Saturation uses a 20 Hz high-pass on the driven branch and 10 Hz after blending.

The four vibrato rates are repeatable selections from the reference range of 0.5–3.5 Hz. The original randomizes them. LGK retains stereo routing, independent delay taps, its own envelope and dynamics models, per-sample FM feedback, MIDI modes and smooth tuning. The full effects chain has not been null-tested.
