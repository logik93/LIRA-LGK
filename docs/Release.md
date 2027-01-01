## LYRA-LGK 2.0.2 by wavelogik

An open-source eight-voice drone synthesizer for VST3 and CLAP. Choose the embedded LIRA-8 patch or the LGK engine with Pads, Keys and Unison. All 64 factory presets are included. No separate Pure Data installation is required.

### Changes

- Updated About, the English manual and [project links](https://github.com/logik93/LYRA-LGK).
- Corrected the manual macOS workflow artifact name and isolated cross-build outputs.
- Added Linux test, packaging and release verification scripts. DSP, preset switching and delay clearing are unchanged.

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

Use a matching 64-bit VST3 or CLAP host. Windows ARM64 requires a native ARM64 host. Allow temporary files for embedded patch initialization. The English manual is included under docs.

### Verification and licenses

Host tests ran on Linux x64. Pedalboard reported DPF activation and component lifetime warnings. Windows, Linux ARM64 and macOS were cross-compiled without native DAW tests.

Project code is MIT. The original [LIRA-8](https://github.com/MikeMorenoDSP/LIRA-8) by Mike Moreno DSP, libpd and Pure Data retain their BSD licenses. See LICENSE and licenses in each archive for all third-party notices.
