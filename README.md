# KeyStudio

**USB MIDI-Verified Digital Keyboard Audio Recorder for Windows**

![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%2F%2011%20(x64)-0078D6?style=flat-square)
![Language](https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square)
![Framework](https://img.shields.io/badge/JUCE-7.0.12-4CAF50?style=flat-square)
![Encoder](https://img.shields.io/badge/MP3-LAME%203.100-7B68EE?style=flat-square)
![Build](https://img.shields.io/badge/Build-CMake%20%2B%20MSVC-informational?style=flat-square)
<img width="1593" height="843" alt="image" src="https://github.com/user-attachments/assets/8c548fae-9ffe-42b6-a661-3f738b36504f" />


**KeyStudio** is a dedicated, lightweight Windows desktop application built with **Modern C++17**, **JUCE**, and **LAME** to record the **actual digital stereo audio** produced by an external electronic keyboard (designed and tested for the **Yamaha PSR-I500** over `USB TO HOST`).

Unlike MIDI sequencers or general-purpose recorders, KeyStudio:
- **Never** replaces your keyboard's hardware voices with software-generated piano sounds.
- **Never** falls back to your laptop microphone, webcam mic, or Windows desktop/loopback audio.
- **Independently verifies** both USB MIDI and USB Audio connections before enabling recording.
- **Preserves** your keyboard's original tones, reverb, chorus, DSP effects, and built-in sustain tail.

---

## Features

- **Independent USB MIDI & Audio Verification**
  - Dedicated dual-rack device panel displaying MIDI and USB Audio status independently.
  - Built-in microphones and loopback devices are automatically blocked (`[Blocked: Built-in Mic]`) so room noise is never captured by mistake.
  - A MIDI-only connection never reports `READY TO RECORD`.
  - Real-time USB disconnection detection safely finalizes and preserves any active recording.
- **Low-Latency Digital Stereo Engine**
  - Real-time `AudioIODeviceCallback` pushes unmodified stereo samples into a lock-free SPSC ring buffer (`juce::AbstractFifo`, 16-second headroom) drained by a dedicated background writer thread.
  - Lossless 32-bit float internal session capture with buffer overflow detection and disk space checks.
  - Automatic crash recovery for unfinished `.ksession` recordings on startup.
- **Studio Transport & Pre-Save Renaming**
  - `RECORD`, `PAUSE`, `RESUME`, and `STOP` controls — paused intervals are excluded cleanly with zero artificial silence inserted.
  - Inline **Recording Name** field in the transport deck lets you name or rename your take before saving, carried directly into the Export dialog with a live output filename preview.
- **Real-Time Audio Monitoring**
  - Anti-aliased dual-channel stereo waveform display (`LEFT CH` & `RIGHT CH`) with dBFS peak readouts and recessed LCD timecode (`00:00:00.0`).
  - 20-segment stereo LED level meters (`L` / `R`) with dB scale (`0` to `-48 dB`) and clickable `CLIP!` warning indicator.
- **Studio Export (WAV & MP3)**
  - **WAV**: Uncompressed Stereo PCM (`16-bit` or `24-bit`, `44.1 kHz` or `48 kHz`).
  - **MP3**: Constant-bitrate Stereo via `libmp3lame.dll` (`192`, `256`, or `320 kbps`) for universal compatibility with Adobe Premiere Pro, DaVinci Resolve, CapCut, and Audacity.
  - Export **WAV**, **MP3**, or **Both** simultaneously with overwrite confirmation.

---

## Yamaha PSR-I500 Setup Guide

1. **Install the Official Driver (Required for USB Audio)**
   - Download and install the **Yamaha Steinberg USB Driver** for Windows 10/11 from Yamaha's official support page.
   - *(Without this driver, Windows may detect only USB MIDI while the USB Audio interface fails with Code 10.)*
2. **Connect via USB TO HOST**
   - Connect a USB cable directly from the keyboard's **USB TO HOST** port to your Windows PC (avoid unpowered hubs) and power on the keyboard.
3. **Verify in KeyStudio**
   - Launch `KeyStudio.exe` and click **Refresh Devices**.
   - Confirm **MIDI INPUT** shows `CONNECTED` (playing a key flashes the cyan MIDI activity LED) and **USB AUDIO INPUT** shows `CONNECTED` (`2 Ch Stereo`).
   - The header status pill will turn green: **`READY TO RECORD`**.
4. **Recording with Built-In Sustain**
   - Enable the **SUSTAIN** button on your Yamaha PSR-I500 panel and record normally. KeyStudio captures the exact digital audio output, including the natural sustain decay tail after keys are released.

---

## Project Structure

```text
KeyStudio/
├── CMakeLists.txt
├── cmake/
│   └── BuildLame.cmake           # Builds libmp3lame.dll (LGPL v2) from source
├── Source/
│   ├── Main.cpp                  # Application entry & quit protection
│   ├── MainComponent.cpp/.h      # Main window orchestration & crash recovery
│   ├── Audio/                    # AudioEngine, AudioRecorder, AudioWriter, AudioMonitor
│   ├── Devices/                  # DeviceManager, DeviceStatus (no-fallback rules)
│   ├── MIDI/                     # MidiDeviceManager (verification & activity LED)
│   ├── Export/                   # WavExporter, Mp3Exporter, ExportManager
│   ├── UI/                       # LookAndFeel, Header, DevicePanel, Waveform, Transport, Dialogs
│   └── Utilities/                # Logger, SettingsManager
├── Tests/
│   ├── TestMain.cpp
│   ├── DeviceTests.cpp
│   ├── AudioEngineTests.cpp
│   ├── RecordingTests.cpp
│   └── ExportTests.cpp
└── scripts/
    ├── setup.ps1                 # Fetches JUCE 7.0.12 & LAME 3.100
    ├── build.ps1                 # Configures & builds Release/Debug with MSVC + Ninja
    ├── run.ps1                   # Launches KeyStudio.exe
    └── package.ps1               # Creates portable dist/KeyStudio-1.0.0-win64.zip
```

---

## Building from Source

### Prerequisites
- Windows 10 or Windows 11 (64-bit)
- Visual Studio 2019 or 2022 (Desktop development with C++ / MSVC)
- CMake 3.22+ and Git

### Build, Test & Package

```powershell
# 1. Acquire JUCE 7.0.12 and LAME 3.100 into ThirdParty/
powershell -ExecutionPolicy Bypass -File scripts/setup.ps1

# 2. Configure and build Release (KeyStudio.exe, KeyStudioTests.exe, libmp3lame.dll)
powershell -ExecutionPolicy Bypass -File scripts/build.ps1 -Config Release

# 3. Run the automated test suite
.\build\KeyStudioTests.exe

# 4. Launch KeyStudio
powershell -ExecutionPolicy Bypass -File scripts/run.ps1

# 5. Package portable Windows release
powershell -ExecutionPolicy Bypass -File scripts/package.ps1
```

*Optional ASIO support:* Pass `-DKEYSTUDIO_ASIO_SDK_DIR="C:\path\to\asiosdk"` to CMake if you have the Steinberg ASIO SDK.

---

## Automated Test Results

Verified with `build\KeyStudioTests.exe` (**72/72 assertions passed, 0 failures**):

| Suite | Coverage | Result |
| --- | --- | --- |
| `DeviceTests` | Built-in mic blocking, Yamaha device detection, MIDI-only readiness guard | 15/15 passed |
| `AudioEngineTests` | Stereo peak/RMS/clipping meters, waveform ring buffer, sustain tail capture | 11/11 passed |
| `RecordingTests` | Record/Pause/Resume/Stop (no silence), 5-minute stress test (0 dropped samples) | 23/23 passed |
| `ExportTests` | 16/24-bit WAV export, 192/256/320 kbps LAME MP3 export, overwrite protection | 23/23 passed |

---

## Troubleshooting

- **`MIDI ONLY - USB AUDIO MISSING`**: Your PC sees the keyboard's MIDI port, but not its USB Audio interface. Install the **Yamaha Steinberg USB Driver**, reconnect the USB cable, and click **Refresh Devices**.
- **Built-in microphone shows `[Blocked: Built-in Mic]`**: Intentional safeguard to prevent recording room or laptop mic audio.
- **`CLIP!` indicator turns red**: Lower the keyboard's Master Volume / USB Audio output slightly, then click **`CLIP! (Reset)`**.
- **Unexpected shutdown during recording**: Re-open KeyStudio to automatically recover and export the unfinished `.ksession` recording.

---

## Licensing

See [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt) for full details:
- **JUCE 7.0.12**: GPLv3 / JUCE Commercial License
- **LAME 3.100 (`libmp3lame.dll`)**: LGPL v2.0 or later (dynamically linked alongside `KeyStudio.exe`)
