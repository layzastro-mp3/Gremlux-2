# Gremlux 0.3

Two-oscillator wavetable / sample / granular synth and 16-pad drum machine.
VST3 for Windows, built by GitHub Actions.

## Updating your repo
Upload all the files in `Source/` into your repo's `Source` folder. Commit, wait for the
green check, download the artifact, close FL, and replace `Gremlux.vst3` in
`C:\Program Files\Common Files\VST3`.

## Window
Click the **GREMLUX** logo for sizes (50% to 150%) and "Make this size my default".
The size is also remembered with each project.

## Sound
- Osc A and B: Wavetable, Sample or Granular. Drop an audio file on an oscillator, or use
  Load audio. Samples play at original pitch on C5 and are saved in your project (10 s max).
- Noise: White, Pink, Crackle, Digital or your own file.
- FM goes into Osc A, from a sine or from Osc B.
- **Pencil** buttons edit the wavetable or filter shape. Drag on the filter graph too.

## LFOs
Edit them right in the display: click to add a point, drag to move, drag a line to bend,
double-click to delete. Choose Shape, Chaos, or Chaos Notes (for Tune at 17% depth).
Drag an LFO chip onto a knob, or right-click a knob > Modulate with.

## Drums
Set Mode to Drums. Pads are C3 to D#4. Hold C2 Stutter, C#2 Melt, D2 Shred, D#2 Freeze,
E2 Robot, F2 Feedback Monster.

## Licence
JUCE is dual-licensed (AGPLv3 or the JUCE licence). Check https://juce.com before sharing.
