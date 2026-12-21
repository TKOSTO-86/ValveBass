# AGENTS.md - ValveBass Bass

Context for any AI coding assistant (Codex, Cursor, Copilot, Claude Code, ChatGPT, Gemini...) continuing this project.

## Goal
A bass amp + pedalboard + cab/mic simulator as a JUCE plugin: VST3 and AU (macOS) plus a standalone app.
Delivered to the user as a macOS `.dmg` built by GitHub Actions.

## About the user (important for how you communicate)
- Not a developer. Works on a Mac and edits the project through the GitHub website (uploads files in the browser).
- Cannot run CMake or Xcode locally without step-by-step help. Give click-by-click instructions, no assumed knowledge.
- Build errors reach you as pasted text from the failing step in GitHub > Actions. Fix the code and tell them which files to re-upload.
- Prefers to see changes delivered as updated files/zip, not as diffs.

## Tech
- JUCE 8.0.4 (fetched by CMake FetchContent), C++17, CMake 3.22+.
- Formats: VST3 + Standalone (+ AU on Apple). Bundle id com.valvebassaudio.valvebass.
- CI: `.github/workflows/build-mac.yml` runs `bash scripts/build_mac.sh` on `macos-15` (universal arm64 + x86_64), then
  `scripts/make_dmg.sh` makes `ValveBass-macOS.dmg` (ad-hoc signed, NOT notarized). Upload artifact `ValveBass-macOS-dmg`.
  Note: GitHub retires runner images over time; if the job is cancelled with a "configuration not supported" error, update `runs-on`.
- No sample/IR files: all sound is generic DSP.

## File map (Source/)
- `DspCommon.h`  primitives: Biquad (RBJ, double precision, has `magnitude()`), SVF, DCBlock, OnePoleLP, EnvFollower, DelayLine, fastTanh, triode().
- `Models.h`     data for amp front panels: `AmpSpec` / `ControlSpec` lists per model (labels, control kinds, colours). UI is built from this.
                 Amps with `skin` 1-3 (M-Pulse, Big Block, M9 Carbine) are drawn as faceplates: each control has x / y (fractions of the faceplate) and d (pixels).
                 `presets` = the "Reference settings" menu (PresetSpec: k/f/s/w/sel + cab, mic, mic position / distance).
- `Amp.h`        bass amp engine: input pad/mute, bright, 4x-oversampled preamp, tone stack, shape filters, graphic/semi-parametric EQ,
                 compressor, volume, DI tap, 4x-oversampled power stage. Per-model `Voice` table + `updateFilters()` switch. Latency reported to host.
                 Amp slots: 0 M-Pulse, 1 Big Block (has an overdrive channel: k2 drive, k9 O.D. master, w2 on), 2 M9 Carbine, 3 LH500, 4 HA3500, 5 Shuttle, 6 Streamliner.
- `Cab.h`        procedural cabinet + mic curves (16 cabs, 8 mics, position/distance/tweeter); auto level normalisation.
- `Room.h`       room/ambience mic (pre-delay, early reflections, small reverb tail), 3 room types.
- `Tuner.h`      chromatic tuner: audio thread only pushes samples to a ring buffer; YIN pitch detection runs on the UI thread.
- `Effects.h`    pedals (36 types incl. "empty"). Base class `Fx`: `tick()` mono (pre-amp slots), `tickStereo()` (post-cab slots),
                 `setAll(const float* p)` with up to `kMaxKnobs` = 8 knobs normalised 0..1. Catalogue: `fxInfo()` (name, colour, knob labels) and `createFx()`.
- `PluginProcessor.*`  APVTS parameters, signal flow, DI/tuner/room/cab routing.
- `PluginEditor.*`     UI (FaceLnF = knob / fader / switch look for the faceplates): signal-chain strip (Input/Tuner, 4 pre pedals, Amp, Cab, 4 post pedals, Output/DI) + one panel per block.

## Signal flow
input channel select -> tuner feed -> pre-amp pedals (slots 1-4) -> [DI pre-EQ tap] -> Amp -> [DI post-EQ tap] ->
cab + mic -> room mic -> post effects (slots 5-8, stereo) -> DI blend/split -> output gain.

## Conventions you must keep
- Amp controls use ONE shared parameter pool so models can be added without new parameters:
  knobs `k1..k10` (0..10), frequency knobs `f1..f5`, sliders `s1..s10` (-15..+15 dB), switches `w1..w6`, selector `sel`; plus global `amp`, `input`, `output`.
  What each id means depends on the model (see `Models.h` labels and the switch in `Amp::updateFilters`).
- Pedal slots: params `s<N>type`, `s<N>on`, `s<N>p1..p8` (0..10). Slots 1-4 are before the amp, 5-8 after the cab.
- Parameter IDs are saved in user sessions: do not rename or reorder existing ones.
- Audio thread: no allocation, no locks, no file I/O in `processBlock` or anything it calls. Effects are all pre-created in `prepareToPlay`.
- Biquad coefficients are retuned in place (no reset), state is double precision.
- Keep `Amp::Params` all-float (it is compared with memcmp).

## How to add things
- New amp model: add an `AmpSpec` in `Models.h` (bump `kNumAmps`), a row in the `Voice` table and a `case` in `Amp::updateFilters` in `Amp.h`, then calibrate output level.
- New pedal: write an `Fx` subclass in `Effects.h`, add a row to `fxInfo()` and a `case` in `createFx()`, bump `kNumFx`.
- New cab/mic: add a row at the END of the list in `Cab.h` (saved sessions store the index) and bump `kNumCabs` / `kNumMics`.
- New faceplate amp: give it a `skin` and an `aspect` in `Models.h`, add a case to `paintFaceplate` in `PluginEditor.cpp`.

## Status
- DSP was unit-tested in a Linux sandbox with small harnesses (all effects, amps, cabs/mics, room mic, tuner: stable, finite, sensible levels).
- The full plugin and the UI have only been syntax-checked, never run in a host. Expect layout and runtime polish needed.
- Output levels of the amp models were calibrated numerically, not by ear.
- The "Reference settings" presets were fitted offline: a harness ran the real Amp / Cab code on a synthetic bass signal and a Nelder-Mead search matched the band levels of the reference clips. The synthetic bass differs from the real basses, so errors of 1.4 - 4 dB remain.
- Faceplate panels were checked by rendering them offscreen (Linux), not in a host.
- The old WalkAbout model was replaced by the Big Block in slot 1 (WalkAbout is now a preset of the M-Pulse). Sessions saved with the WalkAbout will load as Big Block.

## Known limits
- Sounds are "-style" voicings built from each product's published controls/specs and general knowledge, not measured captures. The user's reference
  videos could not be accessed. Cab/mic curves and Boss GEB-7 band frequencies are approximations.
- Pedals are outside the amp's 4x oversampling (fuzz/distortion can alias at extreme settings).
- Keys Sim and Octaver track pitch monophonically.
- Product names in the UI refer to the gear modelled; rename if distributing publicly (trademarks).

## Ideas not yet done
Plugin-level preset browser (the per-amp reference menu exists), IR loader (juce::dsp::Convolution) for real cab IRs, oversampling inside drive pedals, drag-to-reorder pedals,
more amp models, spectrum/level meters, MIDI program change for presets.
