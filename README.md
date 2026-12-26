# LYRA-LGK

**An eight-voice drone synthesizer by wavelogik** · VST3 & CLAP · MIT

Tune each oscillator independently, couple pairs through FM and shape the result with a dual modulated delay and soft saturation. Pitch changes are smoothed at audio rate. The oscillators keep running through gate changes, edits and automation.

[Build from source](BUILD.md)

<img src="docs/black.png" width="70%" alt="Black finish">
<p>
<img src="docs/white.png" width="49%" alt="LYRA-LGK in white">
<img src="docs/rose.png" width="49%" alt="LYRA-LGK in rose">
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

## Playing

**MIDI KEYS** plays the incoming DAW pitches directly with eight-voice polyphony. The ninth note replaces a voice in round-robin order. In this mode TUNE, PITCH, HOLD and latches do not control the sounding notes. Switch back to **MIDI PADS** for manual tuning.

**SAVE AS** stores a new sound under a unique name. Use up to 24 ASCII letters, numbers, spaces, underscores or hyphens. **PRESETS** filters names as you type. Click a result or press Enter to load it. Files are shared between formats in the user home folder under `.lyra-lgk/presets`. Sounds include latches but leave MIDI mode, display, sensitivity and color unchanged.

**SETTINGS** selects MIDI mode, Hz or semitone display, quantization, mouse sensitivity and a white, rose or black panel. Right-click or Ctrl-click a knob to enter a value. Press Enter to apply or Escape to cancel. Semitone values use MIDI numbering (69 = 440 Hz). TUNE includes bank transposition and SNAP rounds the resulting pitch. The host must forward keyboard events to the editor.

### Pad mode

Click either metal contact in a numbered strip to latch the voice. Click again to release. MIDI notes **36–43** trigger voices **1–8** with velocity. TUNE sets the pitch independently of the trigger note. A voice stays audible while its latch, MIDI gate or bank HOLD is active.

| Control | Function |
| --- | --- |
| TUNE | Continuous pitch per oscillator. Hover for the target in Hz before modulation. |
| FREE / SNAP | Continuous tuning or nearest semitone after bank transposition. |
| GLIDE | Pitch smoothing time constant, 1–250 ms. Default 16 ms. |
| PITCH / HOLD | Transpose a four-voice bank by up to two octaves and set its minimum level. |
| SHARP | Morph each pair from a triangle to a square wave. |
| FAST | Select short or long attack and release for a pair. |
| MOD | Set FM depth for a pair. The switch above selects the numbered pair, off or LFO/feedback. |
| Center arrows | Switch between paired and ring modulation routing. |
| TOTAL FB | Replace the LFO source for voice modulation with output feedback. |
| VIBRATO | Apply slow pitch movement to all voices. |
| HYPER LFO | Combine two oscillators with AND or OR. SYNC lets A modulate the rate of B. |
| MOD DELAY | Independent times and modulation depths for left and right. Select self-modulation, off or LFO, and triangle or square modulation. FB controls feedback. MIX sets the wet level. |
| DISTORTION | DRIVE sets saturation. MIX blends the processed signal. VOLUME sets the output level. |
| Three-color switch | Select white, rose or black under GLIDE. |

Drag vertically to adjust a knob. Hold **Shift** for fine adjustment. On TUNE and PITCH the wheel moves 10 cents per step, or **one cent** with Shift. Click switches to cycle positions. Alt-click a parameter to reset it.

## Credits and licensing

LYRA-LGK is an independent C++ instrument by **wavelogik**, released under the [MIT license](LICENSE). The functional reference and tuning ranges come from [LIRA-8 by Mike Moreno DSP](https://github.com/MikeMorenoDSP/LIRA-8). The front panel draws inspiration from the SOMA LYRA-8. This project is independent of SOMA Laboratory and Mike Moreno DSP.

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
- **11 — VIBRATO.** The hardware uses eight independent vibrato rates. This build uses one shared rate.

MIDI KEYS, numeric entry, GLIDE, SNAP, preset search and the panel settings are software features.
