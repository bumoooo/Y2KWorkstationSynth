# Y2K Workstation Synth

16-voice polyphonic **VST3** workstation synthesizer for Windows (x64), inspired by the digital sound of late-90s /
early-2000s workstations (Korg Triton, Roland JV): crystalline, bright, punchy and mix-ready. Built with C++ and
[JUCE 8](https://juce.com), downloaded automatically by CMake `FetchContent`. **100 % synthesized - no samples.**

## Sound engine

- **Dual wavetable oscillators** with 4-point cubic interpolation. Eight banks are generated mathematically at
  start-up (inverse FFT, band-limited mip-maps per octave to avoid aliasing), each with 16 morphable frames:
  Analog (saw / square / pulse / triangle), Glass Bell, Vox Formant (A-E-I-O-U), Digi Organ, Synth Strings,
  FM Tines, PWM Pulse and Digital Pad.
- **Cross FM** (Osc B -> Osc A) with its own envelope depth for metallic, bell-like electric pianos and plucks.
- **Attack Snap**: a 5-30 ms burst of filtered noise plus a pitch-dropping micro-oscillator for the percussive
  "key-strike" of workstation keyboards (bypasses the filters so it is always audible).
- **Stereo unison** up to 4 voices with Detune and Spread.
- **16 voices with click-free voice stealing**, Mono/Legato mode with Glide, sustain pedal and pitch bend.

## Filters, modulation, arpeggiator

- Two `juce::dsp::StateVariableTPTFilter` in series: resonant **low-pass** + **high-pass** (bass clean-up).
- **3 ADSR envelopes**: Amp, Filter, Mod/FM (also scans the wavetable position).
- **2 LFOs** (sine, triangle, saw, square, S&H) free-running or **synced to the DAW tempo / timeline**; destinations:
  pitch, cutoff, wavetable position, FM amount, amplitude.
- **Arpeggiator**: Up, Down, Up/Down, Random; 1-4 octaves, tempo-synced rate (1 bar ... 1/32, dotted and triplets), gate.

## Master FX

Stereo **Ensemble**, tempo-synced **Ping-Pong Delay**, **Bright Reverb**, harmonic **Exciter** and an "Air" high-shelf EQ.

## Presets

18 factory presets built into the code (`Source/Presets.cpp`): Y2K Glass Lead, Neptunes Brass Synth, 2000s R&B EP,
Crystal Pad, Cyber Pluck, Sub 808 Glide, Vox Choir Pad, Digital Gospel Organ, Swag Strings, Bell Tower,
Pluggnb Dream Lead, Arp Neon, Glass Harp Arp, Transistor Bass, Hyper Saw Stack, Frozen Digital Pad, Aqua Keys,
Chrome Whistle. A preset lists only the parameters that differ from the defaults, so adding one is a few lines.

## Interface

Liquid-chrome rack with electric-blue bevels, neon cyan and translucent orange accents. The central back-lit LCD
(scan-lines + neon glow, pixel lettering) shows the preset name, the wavetable shapes of Osc A/B, a live
oscilloscope and spectrum analyser, and the three ADSR curves. Knobs have chrome highlights and a luminous progress ring.

## Download

Every push builds the plugin with GitHub Actions: open the **Actions** tab, pick the latest run and download the
`Y2KWorkstationSynth-VST3-Windows-x64` artifact. Copy the `Y2KWorkstationSynth.vst3` folder to
`C:\Program Files\Common Files\VST3\`. Pushing a tag such as `v1.0.0` also attaches a zip to a GitHub Release.

## Build locally (Windows)

Requirements: Visual Studio 2022 (Desktop C++ workload) and CMake 3.22+.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
# -> build/Y2KWorkstationSynth_artefacts/Release/VST3/Y2KWorkstationSynth.vst3
```

## Source layout

| File | Purpose |
| --- | --- |
| `Wavetables.*` | Procedural bank generation (spectra -> IFFT -> mip-maps) and cubic table read |
| `SynthEngine.h` | Voice (osc A/B, cross FM, unison, snap, filters, envelopes), allocation, stealing, LFOs |
| `Arpeggiator.h` | Sample-accurate, tempo-synced arpeggiator in front of the engine |
| `Effects.h` | Ensemble, ping-pong delay, bright reverb, exciter + air shelf |
| `Parameters.h`, `Presets.*` | Parameter layout and factory presets |
| `PluginProcessor.*`, `PluginEditor.*`, `LcdScreen.*`, `Y2KLookAndFeel.h` | Plugin glue and GUI |
