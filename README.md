# Entropy Piano Tuner (Qt 6 — Linux Enhanced Fork)

An enhanced Linux / Qt 6 fork of [smcoppola/Entropy-Piano-Tuner-Qt6](https://github.com/smcoppola/Entropy-Piano-Tuner-Qt6) (originally created by **Haye Hinrichsen** & **Christoph Wick** at the University of Würzburg, GPLv3).  
Built for modern Ubuntu / PipeWire Linux systems with improved DSP accuracy, a low-glare Dark Mode UI, enlarged cents HUD, hands-free Auto-Advance, live MQTT humidity telemetry, 88-key CSV diagnostic reporting, and zero external Qwt dependency.

📖 **User Guide (English, PDF with screenshots):** [docs/Entropy_Piano_Tuner_User_Guide.pdf](docs/Entropy_Piano_Tuner_User_Guide.pdf)  
📖 **Korisničke upute (Hrvatski, PDF sa snimkama zaslona):** [docs/Entropy_Piano_Tuner_Upute.pdf](docs/Entropy_Piano_Tuner_Upute.pdf)

---

## Screenshots

| Dark Mode — Railsback Curve (`Pitch Raise`) | Enlarged Cents HUD & Auto-Advance |
| :---: | :---: |
| ![Pitch Raise Curve](docs/screenshots/pitch_raise_curve.png) | ![Enlarged HUD](docs/screenshots/hud_signal_analyzer.png) |

| Native Qt6 Plot (Zero Qwt) | MQTT Humidity Settings | CSV Report Export |
| :---: | :---: | :---: |
| ![Native Qt6 Plot](docs/screenshots/native_qt6_plot.png) | ![MQTT Settings](docs/screenshots/mqtt_settings.png) | ![CSV Export](docs/screenshots/csv_export_dialog.png) |

---

## What's New & Changed in This Fork

### 1. Audio & DSP Upgrades
- **High-Resolution Native Audio (48 kHz / 96 kHz, 24-bit / Float):** `AudioInterfaceForQt` and `QtPCMDevice` automatically negotiate the native PipeWire/PulseAudio sample rate (up to 96 kHz) and highest precision sample format (`Float` → `Int32` → `Int16`), with automatic mono downmixing for multi-channel USB microphones.
- **Adaptive Noise Gate & Improved AGC:** `AudioRecorder` continuously estimates the ambient room noise floor (RMS) and applies a hysteresis noise gate so room noise never falsely triggers recording, paired with clamped smooth AGC (`0.25x–16x`).
- **Enhanced Deep Bass Detection (`A0–C2`):** `FFTAnalyzer` fuses partials 2–5 in the lowest bass octaves for stable pitch tracking even when the fundamental is weak.
- **Sympathetic Resonance Filtering:** Peak-picking filters out weak, low-prominence secondary resonances (neighboring octaves/fifths) while preserving the original minimal-entropy tuning core.

### 2. User Interface & Ergonomics (UX)
- **Dark Mode & High-Contrast Graphs:** Fusion dark palette + custom QSS stylesheet (`app/main.cpp`) and dark-mode color mapping in `GraphicsViewAdapterForQt` for zero glare on a piano music stand.
- **Enlarged Color-Coded Cents HUD:** High-visibility note name (38 pt) and numerical cents deviation (28 pt) readable from 60–70 cm:
  - **Green:** within `±1.5 c`
  - **Yellow:** `±1.5 c` to `±5.0 c`
  - **Red:** outside `±5.0 c`
- **Auto-Advance (2s):** Optional checkbox in *Signal analyzer* that automatically advances focus to the next semitone after 2 seconds of a stable tone — enabling hands-free measurement/tuning across the keyboard.
- **Native Qt 6 Plot Widget (Qwt Removed):** Replaced Qwt in `app/dialogs/plotsdialog/` with a lightweight native Qt 6 `QPainter` plot widget supporting linear & log Y-axis, rectangle zoom, scroll-wheel zoom, `Ctrl+drag` panning, and zoom history.

### 3. Diagnostics, MQTT Telemetry & CSV Export
- **MQTT Air Humidity Telemetry (`libmosquitto`):** Non-blocking background client (`app/mqtt/mqtthumidityclient.*`) subscribing to a configurable local MQTT broker/topic. Supports both plain numeric payloads (e.g. `50` or `35.4`) and JSON payloads (e.g. `{"humidity": 35.4, "temperature": 21.2}` via `json_key`). Displays `RH: XX.X% [MQTT]` (or `RH: N/A` when offline) in the status bar and provides an in-app **MQTT** settings dialog (`~/.config/entropy-piano-tuner/mqtt.conf`).
- **88-Key Diagnostic CSV Report:** Dedicated **Izvezi CSV izvještaj** toolbar button & File menu action (`app/dialogs/csvreportdialog.*`) with a pre-export dialog (timestamp, editable MQTT humidity, and note) exporting all 88 keys: key index, note name, measured Hz, target Hz, cents deviation, and inharmonicity factor $B$.

### 4. Linux Build & Self-Contained Packaging
- **Static Core & Algorithms on Linux:** `core`, `entropyminimizer`, `pitchraise`, and `resettorecording` are statically linked on Linux so the resulting binary runs standalone from `~/.local/bin/entropy-piano-tuner` without extra `.so` files.
- **Complete Out-of-the-Box Build:** Added missing `app/dialogs/log/logviewer.{h,cpp}`, a clean Qt 6 `QtMidi` stub header set, and fixed `.gitignore` / `thirdparty/thirdparty.pro` (`tp3log` library-only build).

---

## Installation & Launch Guide (Ubuntu Linux)

### Step 1: Install System Prerequisites
```bash
sudo apt update && sudo apt install -y \
  build-essential git qmake6 cmake \
  qt6-base-dev qt6-multimedia-dev qt6-svg-dev \
  libfftw3-dev libmosquitto-dev libasound2-dev libpulse-dev
```

### Step 2: Clone & Build (Release)
```bash
git clone --recurse-submodules https://github.com/lovrosverko/Entropy-Piano-Tuner-Qt6.git
cd Entropy-Piano-Tuner-Qt6
mkdir -p build && cd build
qmake6 CONFIG+=release ../entropypianotuner.pro
make -j$(nproc)
```
The compiled self-contained binary is created at `build/bin/entropypianotuner`.

### Step 3: User-Space Installation (No `sudo` Required)
```bash
mkdir -p ~/.local/bin ~/.local/share/icons ~/.local/share/applications ~/.config/entropy-piano-tuner

cp build/bin/entropypianotuner ~/.local/bin/entropy-piano-tuner
chmod +x ~/.local/bin/entropy-piano-tuner
cp appstore/icons/entropypianotuner.png ~/.local/share/icons/entropy-piano-tuner.png
```

Create the desktop launcher `~/.local/share/applications/entropy-piano-tuner.desktop`:
```ini
[Desktop Entry]
Type=Application
Name=Entropy Piano Tuner
Comment=Piano tuning, spectral analysis, and diagnostics
Exec=/home/YOUR_USERNAME/.local/bin/entropy-piano-tuner
Icon=/home/YOUR_USERNAME/.local/share/icons/entropy-piano-tuner.png
Terminal=false
Categories=AudioVideo;Music;
```

### Step 4: Configure MQTT Humidity Telemetry (Optional)
Create `~/.config/entropy-piano-tuner/mqtt.conf` (or configure directly via the **MQTT** button inside the app):
```ini
[MQTT]
enabled=true
host=192.168.1.100
port=1883
username=
password=
topic=kuca/boravak/vlaga
json_key=
```
*(Leave `json_key` empty for plain numeric payloads, or set it e.g. `json_key=humidity` for JSON payloads.)*

### Step 5: Launch the Application
- From your desktop application menu: search for **Entropy Piano Tuner**
- Or from a terminal:
  ```bash
  ~/.local/bin/entropy-piano-tuner
  ```

---

## Acknowledgments & License

A huge thank you to the original authors and maintainers who made this project possible:
- **Haye Hinrichsen** and **Christoph Wick** *(Institute for Physics and Astronomy, University of Würzburg)* — creators of the original **Entropy Piano Tuner** and its remarkable entropy-minimization tuning engine.
- **[smcoppola](https://github.com/smcoppola/Entropy-Piano-Tuner-Qt6)** — for migrating the codebase to **Qt 6** and keeping the project alive on modern systems.

Licensed under the **GNU General Public License v3.0 (GPLv3)** — see [gpl_v3.md](gpl_v3.md).
