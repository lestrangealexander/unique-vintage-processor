# Unique Vintage Processor

**Sound Aquarium Recording.** This is a top-end processor modelled on what a vinyl cut does to high frequencies. It has three stages:

1. A dynamic resonance suppressor that runs from broad lathe-limiter dips (BROAD) to surgical notches (NARROW).
2. Analog harmonics: EVEN (valve), ODD (transformer) or HECTIC (valve, then transformer, then clipper).
3. Optional MORE COLOUR tape machines: SILK, SOLID, HOME, GARAGE and CASSETTE.

The Mac build is AU and VST3, universal for Apple Silicon and Intel, and needs macOS 11 or later. The Windows build is a 64-bit VST3 for Windows 10 or 11. It is for personal use, so builds are not notarised or code-signed.

## Installing on a Mac

1. Download `UniqueVintageProcessor-mac.zip` from the latest build. You can get it from the repository's **Releases** page or from the chat. Double-click the zip to unzip it.
2. Copy the plugin files:
   - `Unique Vintage Processor.component` goes in `~/Library/Audio/Plug-Ins/Components/`.
   - `Unique Vintage Processor.vst3` goes in `~/Library/Audio/Plug-Ins/VST3/`.

   In Finder, use **Go › Go to Folder…** and paste the path. `~` is your home folder.
3. The plugins aren't notarised, so clear the download quarantine once. Paste this into Terminal:

   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"Unique Vintage Processor.component" ~/Library/Audio/Plug-Ins/VST3/"Unique Vintage Processor.vst3"
   ```

4. Restart your DAW and rescan plugins. In Logic, AU plugins are validated automatically at launch. Your Pro Tools wrapper loads the VST3 or AU as usual.

When you update to a newer build, replace both files, run the same `xattr` line again and restart the DAW.

## Installing on Windows

1. Download `UniqueVintageProcessor-win64.zip`. Before unzipping, right-click it, choose **Properties**, tick **Unblock** if it's shown, then click **OK**.
2. Unzip it and copy the whole `Unique Vintage Processor.vst3` folder into `C:\Program Files\Common Files\VST3\`. Windows will ask for administrator permission; that's normal.
3. Restart your DAW and rescan plugins.

To update, replace the `.vst3` folder and rescan. Presets are stored in `%APPDATA%\Sound Aquarium\Unique Vintage Processor\Presets`.

## Controls

| Control | What it does |
|---|---|
| **AMOUNT** (0–11) | 0 is transparent. Up to 8 is heavy but musical: suppression, harmonics and RIAA emphasis all scale together. Above 8 it becomes an overt special effect. |
| **EVEN / ODD / HECTIC** | Harmonic character: 12AX7 triode stage, transformer core hysteresis, or both followed by a diode clipper. The active one is solid white. |
| **MC** (MORE COLOUR) | Turns tape on and opens the machine list. Pressing MC again turns tape off and remembers the machine. **DRIVE** trims the level into the tape (±12 dB, compensated). |
| **Q** | BROAD makes the whole band dip together, like a cutting-lathe HF limiter. NARROW makes surgical notches. The value shows while you adjust it. |
| **FILTER** | Sets the band that gets processed; the signal outside it passes through dry. The left handle is the high-pass edge (20 Hz–15 kHz, default 4 kHz). The right handle is the low-pass edge: it starts at the very top, where it is off, and engages as soon as you slide it down. The white stretch between the handles is the processed band. Both edges are 24 dB/oct linear-phase splits, and the low-pass adds no extra latency. The FILTER button turns both edges off, so the full band is processed. |
| **INPUT / OUTPUT** | ±18 dB. Both work on the processed signal only, so MIX at 0 % ignores them. |
| **AG** | Auto gain: a calibrated loudness match with no level follower, so pumping can't happen. It is on by default. |
| **MIX** | Blends the fully processed signal (vintage section, MORE COLOUR tape and OUTPUT) with your untouched input. At 0 % you hear the input exactly, the same as BYPASS. |
| **DELTA** | Lets you hear only what the vintage section changes. |
| **BYPASS** | Smooth in/out switch with matched latency. |
| **OS** | Oversampling for the harmonics: 1X, 2X, 4X (default), 8X or 16X. Tape runs at up to 8X. EVEN is clean from 2X up; ODD and HECTIC at high AMOUNT with a bright source are cleanest at 8X or 16X. |
| **MENU / SAVE** | User presets. SAVE opens your computer's own Save window, already in the presets folder: type a name and press Save. The top bar then shows the preset's name. MENU lists your presets, including any in subfolders. It also has Load preset file… for presets kept elsewhere, and the interface size setting. Presets are kept in `~/Library/Audio/Presets/Sound Aquarium/Unique Vintage Processor` on a Mac (Windows: see above). If that folder can't be written, they go to `~/Library/Application Support/Sound Aquarium/Unique Vintage Processor/Presets` instead (Windows: `Documents\Sound Aquarium\Unique Vintage Processor Presets`). |
| **EXPAND** | Shows the analyser: input (yellow), output (line) and suppression (salmon). |
| **ADV** | Advanced settings, in a panel over the VU. **SUPPRESSION** and **HARMONICS** start at the AMOUNT value. Set them apart and AMOUNT then moves both in that proportion, and neither goes past 11. Auto gain follows each one. **EQ** is off until you switch it on. It then boosts or cuts the processed band (the stretch between the FILTER handles) by up to 6 dB, as a final tweak: it doesn't follow AMOUNT and auto gain leaves it alone. **TAPE PHASE** chooses how MORE COLOUR behaves. NATURAL is the classic tape sound. LINEAR keeps the tape's tone and saturation but makes its EQ linear phase and holds the transport steady (no wow, flutter, dropouts or azimuth drift), so a track stays phase-locked to other mics. LINEAR adds about 85 ms of latency and a little CPU. Switching TAPE PHASE mutes the output for a moment (under 0.2 s) while the latency changes, and in LINEAR a change of tape model plays the clean signal for about 0.2 s while the new response loads. The round-arrow button resets only the ADV settings. |

Double-click any knob or slider to type a value, then press Enter. Esc cancels. Units are optional: `4k` or `4` gives 4 kHz on the filter, and `off` turns the low-pass off. Option-click (Alt-click on Windows) resets a control to its default.

### Phase and latency

The suppressor and harmonics are linear phase, so the processed band stays aligned with the rest of the signal and with your other tracks. MORE COLOUR in NATURAL behaves like real tape and shifts phase at the frequency extremes, mostly in the low end; switch ADV › TAPE PHASE to LINEAR when that matters, for example on drum overheads that are blended with close mics.

Latency is about 79 ms at 48 kHz, or about 164 ms with TAPE PHASE on LINEAR. Your DAW compensates for it automatically. It only changes when you switch TAPE PHASE. If your DAW doesn't pick up the new latency straight away, stop and restart playback.

## Building

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target UniqueVintageProcessor_AU UniqueVintageProcessor_VST3
```

The build fetches JUCE 9.0.6 automatically. Every push builds the Mac and Windows versions on GitHub Actions (`.github/workflows/build.yml`) and publishes both in one release. Add `-DUVP_BUILD_HARNESS=ON` to build the offline test harness in `Tests/`.

JUCE is licensed under the AGPLv3 or the JUCE commercial licence. The DM Sans font is used under the SIL Open Font License; see `Resources/DMSans-OFL.txt`.
