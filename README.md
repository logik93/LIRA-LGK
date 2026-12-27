# LYRA-LGK

**An eight-voice drone synthesizer by wavelogik** · VST3 & CLAP · MIT

Tune each oscillator independently, couple pairs through FM and shape the result with a dual modulated delay and soft saturation. Pitch changes are smoothed at audio rate. The oscillators keep running through gate changes, edits and automation.

[Download 2.0.1](https://github.com/logik93/LIRA-LGK/releases/tag/v2.0.1) · [English manual (PDF)](docs/LYRA-LGK-Manual.pdf) · [Build from source](BUILD.md)

<p align="center">
  <img src="docs/black.png" width="72%" alt="LYRA-LGK with the preset selector in the bottom bar">
</p>

## Installation

Download the ZIP for your host architecture. Windows and Linux have separate x64 and ARM64 packages. The macOS Universal package includes Intel and Apple Silicon. Each ZIP contains both formats.

1. Extract the archive.
2. Copy the entire `LYRA-LGK.vst3` bundle or `LYRA-LGK.clap` file or bundle into the matching directory below.
3. Rescan plug-ins in your DAW and load **wavelogik → LYRA-LGK** on an instrument track.

| System | VST3 | CLAP |
| --- | --- | --- |
| Windows | `C:\Program Files\Common Files\VST3\` | `C:\Program Files\Common Files\CLAP\` |
| Linux | `~/.vst3/` | `~/.clap/` |
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `~/Library/Audio/Plug-Ins/CLAP/` |

The editor requires OpenGL. Linux builds target glibc 2.38 or newer with X11 or XWayland. macOS builds target macOS 11 or later. They are ad hoc signed and lack Apple notarization. Gatekeeper may block loading.

## Original LIRA-8 engine

New instances start in **LIRA-8** with **Smooth** tuning and **Free** pitch selected. This mode runs [Mike Moreno DSP’s original plug-in patch](https://github.com/MikeMorenoDSP/LIRA-8/tree/6a6b6cbc3359a20d7741c9270c7690ab6b21c92a/LIRA-8_Plugin/LIRA-8) through embedded libpd. Both VST3 and CLAP include the patch and runtime. The host must allow temporary files during initialization.

- **Defaults** restores the 47 Camomile parameter defaults, selects Smooth and clears pad latches. It sets Volume to 127. Selecting the mode alone keeps your knob positions.
- **Play** with pads or MIDI notes 36–43. The original gates are on/off. The patch controls its own envelopes, FM, vibrato, delay, saturation and output.
- **Classic** rounds TUNE and PITCH to integer steps.
- **Smooth** under **Settings → LIRA-8 Tuning** sends fractional TUNE and PITCH values into the original patch. Select **Free** for continuous pitch. **Snap** still rounds to semitones. Double-click to enter a value such as 64.125. The wheel changes the value by 0.01, or 0.001 with Shift. User presets store the tuning choice. Defaults returns to Smooth.
- **Edit** knobs in original units from 0 to 127. Double-click to enter a value. Right-click restores the original control default. The DAW parameter range remains in LGK units. The panel converts each continuous control linearly to the original range.
- **Timing** follows Pure Data’s 64-sample ticks and the original 23.22 ms tuning ramp. GLIDE and the Hz/semitone selector are inactive. Select Pads, Keys or Unison for continuous LGK tuning.

<p align="center"><img src="docs/settings.png" width="60%" alt="Original LIRA-8 mode and default patch controls"></p>

[See the sample comparison and test conditions](docs/Comparison.md).

### Tuning voice 1 to 110 Hz

With Free selected, set the left PITCH knob to 64 and TUNE 1 to 70.81615. Trigger MIDI note 36. Smooth reaches approximately 110 Hz. Classic rounds TUNE 1 to 71 and produces 111.007 Hz at this bank setting. The panel values use the original 0–127 scale. The 110 Hz setting is a test example.

## Playing from the DAW

Click **MIDI** at the bottom left to cycle modes, or choose one in **Settings**. Unavailable controls turn gray and ignore edits. Changing mode clears held MIDI notes.

| Mode | Voice behavior | Active tuning controls |
| --- | --- | --- |
| **Pads** | MIDI notes **36–43** trigger voices **1–8** with velocity. Click either contact in a strip to latch or release that voice. HOLD sets a minimum level for each bank. | TUNE, PITCH, FREE / SNAP |
| **Keys** | Each note plays its incoming pitch. Eight voices share the keyboard. A ninth held note takes over a voice in round-robin order. | The DAW supplies pitch. TUNE, PITCH, HOLD, tuning units, quantization and pads are disabled. |
| **Unison** | One note drives all eight oscillators. MIDI **60** plays the preset as tuned. **67** raises every voice by seven semitones. The newest note takes priority. Release it to return to the previous held note. | TUNE, PITCH and FREE / SNAP retain the intervals of the patch. HOLD and pads are disabled. |

The three modes above use the LGK engine. The following knob and routing descriptions apply to that engine.

## Knobs and settings

| Gesture | Result |
| --- | --- |
| Drag up or down | Increase or decrease a value. Hold **Shift** for fine adjustment. |
| Scroll over TUNE or PITCH | Move by 10 cents per step, or one cent with **Shift**. |
| Double-click or Ctrl-click a knob | Type a number in the field directly below the knob. **Enter** applies it and **Esc** cancels. The DAW must forward keyboard events. |
| Right-click or Alt-click | Reset the parameter to its initial value. |
| Click a switch | Cycle its positions. |

**Settings** offers Fine, Smooth and Fast mouse response. Choose **Hz** or **Semitones** for TUNE display and entry. Semitones use MIDI numbering, where 69 equals 440 Hz. The readout includes bank PITCH before Unison transposition or modulation. FREE allows fractional notes. SNAP rounds to the nearest semitone.

Select **White**, **Rose**, **Black**, **Mint**, **Indigo** or **Amber** in **Settings → Panel Theme**.

**Settings → Scale** selects 75% through 200% in 25% steps. **About** lists the author, license and sources. [Read the DSP comparison](docs/Comparison.md).

VST3 and CLAP share the last panel color and window size across sessions. Resize the editor by dragging its edge in a supported host. The plug-in keeps the panel proportions and stores the width and color in `.lyra-lgk/appearance.txt` under your home folder. A DAW can override the requested window size.

<p align="center">
  <img src="docs/volume.png" width="48%" alt="Entering 42.5 below the volume knob">
  <img src="docs/settings.png" width="48%" alt="MIDI, tuning, mouse and panel settings">
</p>

## Preset library

Loading a factory or user preset clears both delay lines, including when using the arrows. Editing individual controls preserves the echoes.

The bottom bar shows the current preset name. Click the left or right arrow to load the previous or next sound in the selected bank. The arrows wrap at both ends.

- **Open and search** — Click the name or **Presets**, choose **All**, **Factory** or **User**, and type part of a name. Browse with the wheel, arrow keys or page buttons. Click a row or press **Enter** to load.
- **Save As** — Type a unique name and press **Enter**. Use up to 24 ASCII letters, digits, spaces, underscores or hyphens. The plug-in stores sound parameters and pad latches. MIDI mode, display units, mouse response and theme stay unchanged when loading.
- **Delete** — Click **Delete** beside a user preset and confirm its name. **Cancel** or **Esc** keeps the file. Factory presets are read-only.

VST3 and CLAP share the same preset directory, `~/.lyra-lgk/presets` on Linux and macOS or `%USERPROFILE%\.lyra-lgk\presets` on Windows.

### Factory sounds

All 64 sounds load with HOLD and latches off. Trigger a pad or send a MIDI note to hear them.

| Preset | Sound |
| --- | --- |
| Velvet Unison | Eight voices within 11 cents of middle C, with a soft stereo delay. |
| Tidal Glass | Slow attack, circular FM routing and long echoes. |
| Carbon Bass | Detuned low octaves and strong saturation. |
| Polar Choir | A wide chord with slow pitch movement. |
| Copper Bells | Bright FM transients with short glide and repeating tails. |
| Fault Line | Rough low tones with output feedback and distortion. |
| Solar Pulse | Rhythmic modulation from two LFOs at 2 and 3 Hz. |
| Night Ferry | Slow glides and long, drifting stereo echoes. |
| Sub Current | Detuned sub bass |
| Reed Organ | Open organ chord |
| Ash Cloud | Slow saturated drone |
| Thin Ice | High glass harmonics |
| Slow Orbit | Long glides and stereo echoes |
| Wire Choir | Bright doubled voices |
| Dry Circuit | Dry distorted FM |
| Rain Tank | Metallic repeats |
| Brass Arc | Slow brass swell |
| Twin Suns | Detuned octave stack |
| Low Tide | Low pulsing fifths |
| Glass Steps | Short rhythmic echoes |
| Iron Gate | Dense bass FM |
| Open Fifths | Soft stacked fifths |
| Dust Radio | Grainy modulated delay |
| Soft Focus | Gentle extended chord |
| Neon Relay | Fast LFO pulses |
| Deep Chime | Deep metallic resonance |
| Moon Drift | Long drifting chord |
| White Heat | Bright saturated octaves |
| Sub Anchor | Dry octave bass |
| Basalt | Distorted minor bass |
| Dune Bass | Sliding fifths |
| Sinkhole | Low beating cluster |
| Rubber Wire | Fast octave pulse |
| Coal Seam | Dark low feedback |
| Cloud Atlas | Slow major ninth pad |
| Linen | Soft close harmony |
| Sun Room | Wide major sixth |
| After Snow | Suspended fourths |
| Violet Hour | Detuned minor seventh |
| Paper Wings | High airy fifths |
| Jade Bowls | Inharmonic bell pairs |
| Silver Rain | High cascading FM |
| Clock Tower | Deep detuned bells |
| Tin Garden | Short bright strikes |
| Kiln Glass | Long resonant FM |
| Wind Chimes | Pentatonic echoes |
| Metro Grid | Locked pulse pairs |
| Triplet Train | Three against two |
| Signal Flags | Five against four |
| Relay Race | Fast stuttering LFO |
| Slow Beacon | Half-speed pulse |
| Pinwheel | Seven against three |
| Salt Flat | Wide beating octaves |
| Black Ice | Cold tritone drone |
| Fog Horn | Low drifting seconds |
| Tape Orchard | Wavering major thirds |
| North Window | Open suspended ninth |
| Orbital Dust | Slow microtonal drift |
| Rust Engine | Grinding low FM |
| Arc Furnace | Clipped octave stack |
| Broken Antenna | Rapid feedback chatter |
| Oil Drum | Metallic short repeats |
| Plasma Wire | High abrasive fifths |
| Slow Collapse | Saturated feedback drone |

<p align="center">
  <img src="docs/library.png" width="60%" alt="Preset library showing the Factory bank">
</p>

## Front panel

All six themes show a red Hyper LFO light and an amber panel power light. In LIRA-8 mode the red light follows the original patch’s LED events. In LGK modes it flashes when the combined LFO reaches either polarity. Amber stays on while the panel is open. This is a software convention. The SOMA 2.1 manual does not specify a function for the right light.

| Control | Function |
| --- | --- |
| TUNE | Continuous pitch per oscillator. Hover for the target in the selected units. |
| FREE / SNAP | Continuous tuning or nearest semitone after bank transposition. |
| GLIDE | Pitch smoothing time constant, 1–250 ms. Default 16 ms. |
| PITCH / HOLD | Transpose a four-voice bank by up to two octaves and set its minimum level. |
| SHARP | Morph each pair from a triangle to a square wave. |
| FAST | Select short or long attack and release for a pair. |
| MOD | Set FM depth for a pair. The switch above selects the numbered pair, off or LFO/feedback. |
| Center arrows | Switch between paired and ring modulation routing. |
| TOTAL FB | Replace the LFO source for voice modulation with output feedback. |
| VIBRATO | Modulate pitch and pulse width per pair. |
| HYPER LFO | Multiply or average two pulses. SYNC modulates B from A. |
| MOD DELAY | Independent times and modulation depths for left and right. Select self-modulation, off or LFO, and triangle or square modulation. FB controls feedback. MIX sets the wet level. |
| DISTORTION | DRIVE sets saturation. MIX blends the processed signal. VOLUME sets the output level. |

<p align="center">
  <img src="docs/white.png" width="48%" alt="White panel">
  <img src="docs/rose.png" width="48%" alt="Rose panel">
</p>

## Credits and licensing

LYRA-LGK is an independent C++ instrument by **wavelogik**, released under the [MIT license](LICENSE). The included original patch is copyrighted by Miguel Moreno and distributed under its [BSD license](licenses/LIRA-8.txt). [libpd](licenses/libpd.txt) and [Pure Data](licenses/PureData.txt) retain their own licenses. The tuning ranges come from [LIRA-8 by Mike Moreno DSP](https://github.com/MikeMorenoDSP/LIRA-8). The front panel draws inspiration from the SOMA LYRA-8. This project is independent of SOMA Laboratory and Mike Moreno DSP.

Built with [DPF by Filipe Coelho](https://github.com/DISTRHO/DPF), Pugl, NanoVG, FontStash, CLAP headers and Orbitron. Third-party notices and licenses are included in [licenses](licenses/).

## Reading the hardware manual alongside LYRA-LGK

The control numbers below refer to the SOMA LYRA-8 English manual, version 2.1. They describe the panel in MIDI PADS mode.

- **3, 7 — TUNE and PITCH.** For continuous tuning select FREE. In LYRA-LGK the neutral PITCH position is the center (0 semitones). Each bank moves up or down by two octaves.
- **2, 8 — FAST and HOLD.** FAST selects envelope times. The plug-in uses the same HOLD floor for both speeds. The hardware also changes HOLD sensitivity with FAST.
- **6, 9 — FM sources and routing.** Each column below names a receiving pair. The cell names its modulation source when that pair's source switch is up. Center disables modulation. Down selects the LFO or total feedback. There is no physical CV input.

| Center switch | Pair 12 | Pair 34 | Pair 56 | Pair 78 |
| --- | --- | --- | --- | --- |
| Down | 34 | 12 | 78 | 56 |
| Up | 78 | 12 | 34 | 56 |

- **10 — TOTAL FB.** The post-distortion signal replaces the LFO for pairs whose source switch is down. The main output volume is outside this feedback path.
- **11 — VIBRATO.** The hardware uses eight independent vibrato rates. This build uses four rates, one per pair, following the LIRA-8 plug-in.

MIDI KEYS, MIDI UNISON, numeric entry, GLIDE, SNAP, preset search and the panel settings are software features.
