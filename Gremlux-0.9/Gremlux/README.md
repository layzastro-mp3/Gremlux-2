# Gremlux 0.9

Two-oscillator wavetable / sample / granular synth and 16-pad drum machine.
VST3 for Windows, built by GitHub Actions.

## Updating your repo
Upload all the files in `Source/` into your repo's `Source` folder (there is a new one,
`Browser.h`). Commit, wait for the green check, download the artifact, close your DAW, and
replace `Gremlux.vst3` in `C:\Program Files\Common Files\VST3`.

Export audio of any project you care about first. Old projects should open, but 0.4 has
not been tried against yours.

## Layout
Top: Osc A, Osc B, Noise, two filters. Bottom: Envelope, LFOs, settings.
Click the **GREMLUX** logo for window sizes and "Make this size my default".

## Pitch
Each oscillator has Octave, Semitone, Fine and Coarse screens. Drag up/down on one to change it, double-click to reset.

## Filters
Click FILTER 1 or FILTER 2 at the top right to edit that filter. A, B and N choose which of Osc A, Osc B and Noise go through it.
**Series** (on Filter 2) sends Filter 1's output into Filter 2. **Key Trk** makes the
cutoff follow the note.

## Effects
Each effect is a coloured row with its own picture (curve, meter or echo pattern), a power
button and plenty of settings. The list on the left shows the order: click a name to jump to
it, click its light to switch it on or off, and drag the arrows to reorder.
New: **Filter** effect (25 filter types, drive, key tracking), multiband **OTT** with Classic and
Soft types plus per-band depth and level, compressor attack/release/knee/mix, EQ with
frequency and Q controls plus high-pass and low-pass, delay ping-pong / free time / low and high cut,
reverb pre-delay / cuts / width, chorus voices and feedback, phaser stages, flanger negative feedback,
six distortion types with tone and bias.
FX tab: **+ Add FX**. Drag a card (or use < >) to reorder; X removes it. Sound runs left to
right, top to bottom. You can add the same effect up to 4 times; each copy has its own settings.

## Keyboard
The piano along the bottom plays the synth (or the drum pads in Drums mode). Key lock applies to it.

## Voices and keys
- Poly, Mono or Legato, with Glide.
- Key lock: pick a key and scale and wrong notes move into it. Drums are never changed.
- Note-On Rand and Key are modulation sources, for effects too.

## Presets
56 built-in sounds in 13 categories (Synth, Bass, Lead, Pluck, Pad, Keys, Arp, Vocal, Atmosphere,
Orchestral, Hyperpop, Drums, FX).

**Your own categories and folders:** in the Save window, type any new name into Category and it
becomes a category (and a folder). In the browser, **Folders...** opens your presets folder or lets
you add another folder (for example a friend's pack). A preset with no category uses the name of
the folder it is in.
Click the preset name to browse by category, search, favourite or open a file. **Save** asks
for name, author, category and description. They are stored in
`Documents\Gremlux\Presets\<Category>`. To add someone else's preset, put it in there.
If typing plays notes in FL, turn off "Typing keyboard to piano".

## Sound
- Osc A and B: Wavetable, Sample or Granular. Drop an audio file on an oscillator, or use
  Load audio. Samples play at original pitch on C5 and are saved in your project (10 s max).
- Noise: White, Pink, Crackle, Digital or your own file.
- FM goes into Osc A, from a sine or from Osc B.
- **Pencil** buttons edit the wavetable or filter shape. Drag on the filter graph too.

## LFOs
Click to add a point, drag to move, drag a line to bend, double-click to delete. Choose
Shape, Chaos, or Chaos Notes (for pitch at 17% depth).
Drag an LFO chip onto a knob, or right-click a knob > Modulate with.

## Drums
Set the mode to Drums. Pads are C3 to D#4. Hold C2 Stutter, C#2 Melt, D2 Shred, D#2 Freeze,
E2 Robot, F2 Feedback Monster.

## Licence
JUCE is dual-licensed (AGPLv3 or the JUCE licence). Check https://juce.com before sharing.

## New in 0.8
- **Lossy**, **Resonator** and **Formant** effects. Lossy is a bad-codec effect (drops quiet frequencies, rounds the rest,
  loses whole packets). Resonator is a tuned comb bank that can follow the keys. Formant moves the vowel without moving the pitch.
- Reverb has a Type (Hall, Room, Plate, Spring, Shimmer, Reverse, Gated, Infinite, Cathedral). Distortion has 14 types.
- 10 more filter types (35 in all), 121 more wavetables in 10 folders (built the first time you use them), LFO rates from
  0.01 Hz to 200 Hz with a Fine control, 22 sync divisions and 17 LFO shapes.
- Themes and a custom theme maker, plus glow on every picture: click the logo, then "Themes and glow...".
- Randomize button with locks and a "how far" slider.
- MIDI learn: right-click any knob. Up to 8 copies of each effect (copies 5 to 8 are set up the first time they are used).

## New in 0.9
- Octave, Semitone, Fine and Coarse boxes (both oscillators, synth and pads) can be modulated by any LFO, envelope or macro. Drop a source on the box.
- Drag the coloured modulation ring on a knob, or the coloured bar under a pitch box, to set the amount. Double-click it for 25%.
- LFO play modes: Loop, One-shot (acts like an envelope) and Gated, plus Delay, Fade in and Random phase.
- New modulation sources: Mod Wheel, Aftertouch, Pitch Bend and Envelope 3.
- Right-click a macro name to rename it.
- Unison modes (Stack, Spread, Chord) and an Osc Route section (FM A>B, AM, Ring, XOR).
- Hover tips on every control.
- Samples can be dropped on the oscillators or anywhere on the window; any file type is accepted and a readable message appears if it isn't audio.
