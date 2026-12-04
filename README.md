# Tape Stop

A **tape stop effect** audio plugin (VST3 / AU / AAX) built with [JUCE](https://juce.com).

When you engage the **Stop** toggle, the audio winds down in speed and pitch to
silence — like powering off a tape machine or a turntable. Release it and the
tape spins back up to full speed. It's a classic transition / build effect for
electronic and hip-hop production, and works in Ableton Live or any VST3/AU host, and in Pro Tools
(AAX; see [Pro Tools](#pro-tools)).

The user manual is [`docs/manual/index.html`](docs/manual/index.html): open it
in a browser. It covers installing, every control with its range and default,
the lights and the wind-down meter, the two return modes, presets and
troubleshooting. When you change a control or a default, update the manual in
the same pull request.

## Parameters

| Control      | What it does                                                        |
|--------------|---------------------------------------------------------------------|
| **Stop**     | Automatable on/off toggle. On = wind down, Off = spin back up. Draw it as automation in Ableton to trigger the effect. |
| **Stop Time**  | How long the spin-**down** takes (1–5000 ms). Used while Sync is off. |
| **Start Time** | How long the spin-**up** takes (1–5000 ms). Used while Sync is off. |
| **Curve**    | Slowdown shape: `0` = linear, `1` = heavy exponential (fast drop, long linger). |
| **Return**   | How the tape rejoins the live signal on release: **Snap** (instant rejoin from silence, faded in over 5 ms so it doesn't click) or **Spin Up** (turntable-style acceleration from the live signal that eases onto full speed, then a short equal-power crossfade that catches up with the live signal). |
| **Sync**     | Off (default) = Stop and Start in ms. On = Stop and Start are note values at the host's tempo, so a stop lands on the beat at any tempo. |
| **Stop Note**  | The spin-down as a note value, used while Sync is on: 1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/4T, 1/8D, **1/4** (default), 1/2T, 1/4D, 1/2, 1/2D, 1 Bar, 2 Bars. |
| **Start Note** | The spin-up as a note value, used while Sync is on (same steps; default **1/8**). |

### Tempo sync

With **Sync** on, Tape Stop reads the host's tempo and time signature every
block and turns the note value into milliseconds: 1/4 is one beat (500 ms at
120 bpm), D is dotted (× 1.5), T is a triplet (× 2/3), and a bar is as long as
the time signature makes it (four beats in 4/4, three in 3/4 or 6/8). A tempo
change part-way through a stop changes its rate from the next block. A host
that reports no tempo counts as **120 bpm, 4/4**.

A synced time is held to **5 s**, the most the ring buffer is sized for (as for
the ms faders): two bars fit from 96 bpm up in 4/4, one bar from 48 bpm. The
**BRK** and **RET** lights show the time each note comes to, so a held one
reads 5.00 s. Raising the limit instead would have doubled the buffer (to about
8 MB per instance at 48 kHz stereo, 32 MB at 192 kHz) for tempos few songs use.

Sync, Stop Note and Start Note are separate parameters rather than a second
meaning for the ms faders, so a host's automation lane always reads in its own
unit, presets keep both settings, and switching Sync off brings the ms times
back as they were. Presets and projects from before Sync load with it off and
sound the same.

## User interface

The editor uses the **Zanders Plugins Designs** rack look shared by every Zanders
plugin: a brushed-aluminium faceplate (black anodised in dark mode) with corner
screws and engraved legends. Top to bottom: the wordmark, the preset window and the
**Light / Dark / Auto** theme switch; a reel-to-reel transport window (a full supply reel, a part-filled take-up reel, the tape running over two guides and the head) whose reels spin and slow with the
tape; an LED strip (**SPD** green = tape speed, **BRK** red = stopping, **RET** blue =
spinning back up); the latching **STOP** key; the **Return** keys (Spin Up / Snap);
the **wind-down** curve as a segmented LED meter lit up to where the tape is; the
**Time** keys (MS / Sync); and **Stop / Start / Curve** faders. With Sync on, the Stop
and Start faders snap to note values and read "1/4", "1 BAR" and so on. Auto follows the computer's dark-mode setting; the
choice is saved once per user and shared by every Zanders plugin.

Everything is drawn with native JUCE (`paint()` + a custom `LookAndFeel`). The
design-system parts live in the plugin-neutral [`Source/Zanders/`](Source/Zanders/)
module (shared with PreDrop); a 60 Hz timer reads the engine's live `speed` /
`phase` to drive the reels, LEDs and meter. The two UI fonts (Barlow Condensed +
IBM Plex Mono, both OFL) are embedded as `BinaryData`: see [`Fonts/`](Fonts/). The
window is 360 × 540 and scales proportionally up to 2×.

## Presets

The black window in the header shows the preset in use. Its **‹ ›** arrows step
through the presets (Init, then A–Z, wrapping round); clicking the name opens the
**presets panel**: the library (a click loads a preset and keeps the panel open so
you can audition; a double-click loads it and closes the panel; **↑ / ↓** step), plus
**SAVE AS · UPDATE · DELETE** for the preset in use and **IMPORT · EXPORT · FOLDER**
for files.

A preset holds the sound: **Stop Time, Start Time, Curve, Return, Sync, Stop Note**
and **Start Note** (one from before Sync loads with it off). The STOP
key is the performance, so loading a preset never engages or releases it. Presets
are `.tapestop` files in `~/Library/Audio/Presets/Zanders/TapeStop` on macOS
(`%APPDATA%\Zanders\TapeStop\Presets` on Windows); the name of the one in use is
saved with the DAW project. **Init** returns every setting to its default.

Tape Stop comes with eight factory presets, written into the folder the first time
the presets are opened. Each is offered once: one you delete stays deleted, and one
added in a later version (Beat Stop and Bar Drop, for anyone who had Tape Stop
before tempo sync) arrives the first time the new version opens its presets. A
hidden `.factory-presets` file in the folder lists the ones offered.

| Preset | Stop | Start | Curve | Return | For |
|---|---|---|---|---|---|
| **Vinyl Brake** | 220 ms | 160 ms | 0.15 | Spin Up | A platter braked by hand: quick, almost straight |
| **Tape Halt** | 650 ms | 450 ms | 0.45 | Spin Up | The classic tape-machine stop and restart |
| **Power Down** | 1.80 s | — | 0.80 | Snap | A long sag that drops off at the end, then straight back |
| **Long Wind-Down** | 4.00 s | 2.00 s | 0.30 | Spin Up | Breakdowns and endings |
| **Stutter Stop** | 60 ms | 40 ms | 0.00 | Snap | Rhythmic stutters and glitches |
| **Lazy Restart** | 350 ms | 1.50 s | 0.60 | Spin Up | A normal stop, then a slow climb back to speed |
| **Beat Stop** | 1/4 (synced) | 1/8 (synced) | 0.45 | Spin Up | A beat to stop, half a beat back, in time at any tempo |
| **Bar Drop** | 1 bar (synced) | — | 0.70 | Snap | Pressed on a downbeat, lands on the next one |

The preset code (`PresetManager`, `PresetWindow`, `PresetsPanel`) lives in the
shared [`Source/Zanders/`](Source/Zanders/) module; Tape Stop's factory set and
file type are in `TapeStopAudioProcessor::presetConfig()`.

## How it works

A variable-rate resampler. Incoming audio is written to a ring buffer at a
constant rate while a read pointer advances at a varying `speed`. At `speed = 1`
the read keeps pace with the write (transparent); as `speed` falls the read lags
behind, dropping pitch and tempo; at `speed = 0` the tape is stopped. The `Stop`
toggle ramps `speed` between 1 and 0 over the configured times, shaped by the
`Curve` knob. The ramp is continuous, so there are no clicks, and the DSP makes
no allocations on the audio thread. See `Source/TapeStopEngine.h`.

## Building

Requires **CMake ≥ 3.22** and a C++17 compiler. JUCE is pulled automatically via
CMake `FetchContent` (no manual download). The first configure clones JUCE, so it
needs network access to GitHub.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Build products land under `build/TapeStop_artefacts/Release/`:

- **Windows:** `VST3/Tape Stop.vst3` and `AAX/Tape Stop.aaxplugin`
- **macOS:** `VST3/Tape Stop.vst3`, `AU/Tape Stop.component` and `AAX/Tape Stop.aaxplugin`
- **Linux:** `VST3/Tape Stop.vst3` (Avid has no AAX for Linux)
- A **Standalone** app is also built for quick testing without a host.

### Offline / locked-down builds

If GitHub egress is blocked, point CMake at a local JUCE checkout instead of
FetchContent:

```sh
cmake -B build -DJUCE_PATH=/path/to/JUCE -DCMAKE_BUILD_TYPE=Release
```

### macOS universal binary

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

The plug-ins run on macOS 10.13 or later: `CMakeLists.txt` sets
`CMAKE_OSX_DEPLOYMENT_TARGET`, because left unset it follows the SDK (macOS 26 with
Xcode 26) and the binaries refuse to load on anything older.

### macOS installer (.pkg)

After a Release build, package the plug-ins into a double-clickable installer
that drops each format in its standard system folder automatically — VST3 into
`/Library/Audio/Plug-Ins/VST3`, the Audio Unit into
`/Library/Audio/Plug-Ins/Components`, the AAX into
`/Library/Application Support/Avid/Audio/Plug-Ins`, and the Standalone app into
`/Applications`:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release
packaging/build_installer.sh
```

The installer lands at `build/installer/TapeStop-macOS-v<version>-Installer.pkg`.
It offers a **Customize** screen so users can deselect formats, and the version
is read from `CMakeLists.txt`. Every bundle is non-relocatable, so it always lands
in those folders rather than on another copy of Tape Stop that Installer finds on
the disk. To sign it for distribution, set a Developer ID:

```sh
SIGN_IDENTITY="Developer ID Installer: Your Name (TEAMID)" packaging/build_installer.sh
```

Without a signing identity the `.pkg` is unsigned, so Gatekeeper blocks it on first
open: allow it under **System Settings → Privacy & Security** (**Open Anyway**).

### macOS uninstaller (.pkg)

macOS Installer has no uninstall mode, so Tape Stop ships a second package that
installs nothing and runs `packaging/uninstall.sh`:

```sh
packaging/build_uninstaller.sh
```

It lands at `build/installer/TapeStop-macOS-v<version>-Uninstaller.pkg` (signed the
same way, with `SIGN_IDENTITY`). It removes the VST3, AU, AAX and app, any copies of the
plug-ins in a user's own `~/Library/Audio/Plug-Ins`, and the installer's receipts,
keeping settings and presets. `sudo packaging/uninstall.sh` does the same without
the package. Attach it to a release next to the installer.

### Windows installer (.exe)

On Windows, with [Inno Setup](https://jrsoftware.org/isinfo.php) 6.3 or later
installed, `packaging/windows/build-installer.ps1` builds
`dist/TapeStop-Windows-v<version>-Setup.exe` after a Release build. It installs
the VST3 in `C:\Program Files\Common Files\VST3`, the AAX in
`C:\Program Files\Common Files\Avid\Audio\Plug-Ins` and the standalone app in
`C:\Program Files\ZandersAudio\Tape Stop`, each one optional. Settings → Apps,
or **Uninstall Tape Stop** in the Start menu, removes them. The Build workflow builds
and tests it (see [CI](#ci)); attach its `TapeStop-Windows-Installer` artifact to a
release.

### Linux build dependencies

```sh
sudo apt install libasound2-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
  libxinerama-dev libxrandr-dev libxrender-dev libglu1-mesa-dev mesa-common-dev
```

(webkit and curl are intentionally disabled in `CMakeLists.txt`, so those
packages are not needed.)

## Pro Tools

The AAX is built on macOS and Windows with the AAX SDK that JUCE includes, and the
installers put it in Pro Tools' plug-in folder. It isn't signed with PACE's
`wraptool` yet, so it loads in **Pro Tools Developer** only. The retail Pro Tools
skips unsigned plug-ins; signing needs a PACE developer account and Avid's AAX
approval (Pre-Drop's [release workflow](https://github.com/ZandersAudio/pre-drop/blob/main/.github/workflows/release.yml)
shows the steps).

In Pro Tools, Tape Stop is under **Modulation** in an insert's plug-in menu, as a
real-time insert (not AudioSuite).

## Installing in Ableton (Windows)

1. Run `TapeStop-Windows-v<version>-Setup.exe`, or copy `Tape Stop.vst3` into your
   VST3 folder, e.g. `C:\Program Files\Common Files\VST3`.
2. In Ableton: **Options → Preferences → Plug-Ins**, enable **VST3** and rescan.
3. Drop **Tape Stop** onto an audio track and automate the **Stop** parameter.

## CI

`.github/workflows/build.yml` builds the **Windows** VST3 on pushes to `dev` /
`main` (not on pull requests: it rarely fails and takes the longest), runs the DSP
and preset tests (`ctest`), validates the plugin with **pluginval**, and uploads
the binary as a downloadable artifact. It also builds the Windows installer and
tries it out (a silent install with every part where hosts and Windows look for it,
a clean uninstall, then the VST3 alone), uploading it as `TapeStop-Windows-Installer`. The AAX is built and installed
there too, but nothing loads it: pluginval doesn't test AAX. To build a PR on Windows before it merges,
start it by hand from the Actions tab (Build > Run workflow).

The test and performance workflows still run on every pull request as well as on
pushes: `.github/workflows/quality.yml` runs the audio thread under clang's
**RealtimeSanitizer** and a strict in-process pluginval on Linux,
`.github/workflows/perf.yml` times `processBlock` with **nanobench**, and the
SonarQube workflow below runs every unit test. The benchmark also builds the
commit before (a pull request's base, or the branch's previous tip on a push) and
times both on the same runner, failing at 1.5× the earlier commit; shared runners
differ too much between machines to compare against a stored result. Pushes to
`dev` / `main` also add to the long-term trend on `gh-pages`, which comments on a
jump but doesn't fail the run.

The Windows build matrix is Windows-only to conserve private-repo Actions minutes (macOS bills
at 10× per minute, Linux at 1×); cross-platform compilation and the DSP tests on
Linux are still covered by the SonarQube workflow below. macOS builds are
produced locally — see [Building](#building), which also packages the `.pkg`
installer attached to releases. Re-add the Linux/macOS legs to the matrix if the
repo goes public (unlimited free Actions).

`.github/workflows/sonarqube.yml` runs **SonarQube Cloud** static analysis over
the C++ in `Source/` and `Tests/` on pushes to `dev` and on pull requests. C/C++
can't use SonarQube's Automatic Analysis, so the job builds with a CMake
compilation database (`CMAKE_EXPORT_COMPILE_COMMANDS`) and feeds that to the
scanner. It also runs the unit tests under coverage instrumentation
(`-DTAPESTOP_ENABLE_COVERAGE=ON`) and converts the result with `gcovr --sonarqube`,
so SonarQube reports real line coverage for the DSP core. The project key and
organization live in `sonar-project.properties`; the
`SONAR_TOKEN` secret authenticates the upload. Following SonarQube's "Clean as
You Code" model, the Quality Gate is enforced on **pull requests**
(`sonar.qualitygate.wait=true`, so a red gate fails the check and can block the
merge), while pushes to `dev` publish analysis without failing CI — the first
branch analysis scores the whole existing codebase as "new code", which would
otherwise red-flag already-merged code.
