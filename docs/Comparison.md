# LIRA-8 tuning in LYRA-LGK 1.6.0

Classic remains the default. The tuning selector and read-only LED output follow the existing parameter list. Parameter identifiers and the original Pure Data files are unchanged.

On Linux x64, the CLAP test host saved state from the published 1.5.0 binary, loaded it into 1.6.0, and checked playback against the independent patch. All five configurations below returned zero maximum sample error for both versions. In Smooth mode the test also automated fractional TUNE and PITCH and compared the result with identical controls sent to the reference patch. Maximum error was zero in each configuration. The LED switched on and off in every Smooth run.

On Linux x64 the VST3 test host rendered a 1.5.0 note at 48 kHz with 257-frame buffers, saved processor state after the first render, and restored it into 1.6.0. The mode and output matched with zero sample difference. A snapshot taken before processing had captured the initial mode because the host had not delivered pending edits yet.

A separate 48 kHz single-voice test measured the effect of moving TUNE 1 from 90 to 90.125 with quantization off and bank pitch at 64. Classic stayed at 284.73 Hz. Smooth moved from 284.73 Hz to 286.50 Hz. The original 23.22 ms ramp remains active in both cases.

## Original engine introduced in 1.5.0

The LIRA-8 mode runs the [original patch and abstractions](https://github.com/MikeMorenoDSP/LIRA-8/tree/6a6b6cbc3359a20d7741c9270c7690ab6b21c92a/LIRA-8_Plugin/LIRA-8) unchanged. The other modes run the C++ engine documented below.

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
