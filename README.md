# AetherVerb

An 8-line feedback-delay-network reverb for ambient music (VST3 / AU), in the spirit of
the Lexicon-style "vintage" algorithms: dense, slowly modulated, dark tails.

Parameters: Mix, Decay (0.2–30 s), Pre-Delay, Size, Diffusion, High Damp, Low Cut,
Mod Depth, Mod Rate, Width, Freeze (holds the current tail indefinitely).

Ambient starting point: Mix 100% on a Return track, Decay 12 s, Pre-Delay 40 ms,
Size 1.4, High Damp 4000 Hz, Low Cut 150 Hz, Mod Depth 50%, Mod Rate 0.3 Hz.

## Easiest: build in the cloud (no compiler needed)
1. Create a free GitHub account and a new repository; upload this whole folder to it.
2. Open the repo's **Actions** tab. The "Build plugin" job runs on every push (~10 min).
3. Download `AetherVerb-Windows` or `AetherVerb-macOS` from the finished run.

## Or build locally
Needs CMake 3.22+ and a C++ compiler (Visual Studio 2022 or Xcode command line tools):

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

Output lands in `build/AetherVerb_artefacts/Release/`.

## Install in Ableton Live
- **Windows:** copy `AetherVerb.vst3` to `C:\Program Files\Common Files\VST3`.
  Live: Preferences > Plug-ins > enable "Use VST3 Plug-in System Folders", then Rescan.
- **macOS:** copy `AetherVerb.vst3` to `/Library/Audio/Plug-Ins/VST3` (or the AU to
  `/Library/Audio/Plug-Ins/Components`). The build is unsigned, so run once in Terminal:
  `xattr -cr /Library/Audio/Plug-Ins/VST3/AetherVerb.vst3`, then Rescan in Live.
