# Gremlux 0.1

Wavetable + FM + noise synth with a seeded Chaos knob. VST3 for Windows.

## Build (Windows)

1. Install Visual Studio Community with the "Desktop development with C++" workload
   (it includes CMake), and install Git.
2. Open "x64 Native Tools Command Prompt for VS" in this folder and run:

       cmake -B build
       cmake --build build --config Release

   The first run downloads JUCE, so it takes a while.
3. Copy the whole folder `build\Gremlin_artefacts\Release\VST3\Gremlux.vst3` to
   `C:\Program Files\Common Files\VST3\` (needs admin).
4. In FL Studio: Options > Manage plugins > Find installed plugins, then add Gremlux
   from the Channel rack.

## Try this first

Hold a long note with the song playing, turn Chaos to about 0.6, rate 1/16, then
click "New seed" until something good happens. Turn on "Pitch" for glitch melodies.
The seed is saved with your project.

## Licence note

JUCE is dual-licensed (AGPLv3 or the JUCE licence). Read https://juce.com before
sending the plugin to friends and pick the option that fits.

## Next

Drum mode (16 pads from the piano roll), Stutter, Feedback Monster, reverb, OTT.
