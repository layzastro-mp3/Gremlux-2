# Gremlux 0.2

Wavetable synth and 16-pad drum machine. VST3 for Windows, built by GitHub Actions.

## Updating your repo
Upload all the files in `Source/` into your repo's `Source` folder (they replace the old
ones, and some are new). Commit, wait for the green check, download the artifact, close FL,
and copy `Gremlux.vst3` over the old one in `C:\Program Files\Common Files\VST3`.

## Playing it
- **Mode** (bottom right): Synth, Drums, or Pad on keys (play the selected pad chromatically).
- **Drums** (piano roll): pads are C3 to D#4. Hold C2 Stutter, C#2 Melt, D2 Shred,
  D#2 Freeze, E2 Robot, F2 Feedback Monster.
- Pads are one-shots: **Decay** sets their length.

## Modulation
Drag a **+** chip onto a knob. Right-click the knob to set depth or remove it, or
Ctrl-drag the knob. The MOD tab lists everything. Effects accept LFOs and Macros only.

## Your own sounds
- **Save** writes a `.gremlux` preset (it includes your wavetables, filters and LFOs).
  Presets in `Documents\Gremlux\Presets` show up in the menu under "Yours".
  Send the file to a friend and they can use **Load file**.
- **Wavetables:** WAVE + FILTER tab. Draw, edit harmonics, import or save WAV.
- **Filters:** draw a shape, save as `.gfilter`, or import a short impulse WAV.
  Choose "User 1" or "User 2" as the filter.

## Licence
JUCE is dual-licensed (AGPLv3 or the JUCE licence). Check https://juce.com before sharing.
