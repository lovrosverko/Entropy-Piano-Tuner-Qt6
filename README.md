# Entropy Piano Tuner (Qt 6 — Linux Enhanced Fork)

This is an enhanced Linux/Qt 6 fork of [smcoppola/Entropy-Piano-Tuner-Qt6](https://github.com/smcoppola/Entropy-Piano-Tuner-Qt6) (originally created by Haye Hinrichsen & Christoph Wick, GPLv3), upgraded for modern Ubuntu/PipeWire systems, low-glare piano-stand usability, MQTT humidity telemetry, and 88-key diagnostic CSV reporting.

📖 **User Guide (English, PDF):** [docs/Entropy_Piano_Tuner_User_Guide.pdf](docs/Entropy_Piano_Tuner_User_Guide.pdf)  
📖 **Korisničke upute (Hrvatski, PDF):** [docs/Entropy_Piano_Tuner_Upute.pdf](docs/Entropy_Piano_Tuner_Upute.pdf)

---

## Key Enhancements in This Fork

### Audio & DSP
- **Modern Audio Formats (48 kHz / 96 kHz, 24-bit / Float):** Automatically adopts the native sample rate and highest precision format (`Float` / `Int32` / `Int16`) of the input device via PipeWire/PulseAudio, with automatic mono downmix when hardware requires multi-channel capture.
- **Adaptive Noise Gate & AGC:** Tracks ambient room noise RMS with hysteresis to prevent false triggers in silence, while applying smooth clamped AGC.
- **Extreme Bass Boost (A0–C2):** Multi-harmonic fusion (partials 2–5) for stable frequency detection on quiet, deep bass strings.
- **Sympathetic Resonance Filtering:** Peak-picking prominence/SNR filtering suppresses weak sympathetic resonances from neighboring strings (octaves/fifths) while preserving the original minimal-entropy physics core.

### User Interface & Ergonomics (UX)
- **Dark Mode & High Contrast:** Fusion dark palette + QSS stylesheet and dark-adapted spectrum/tuning-curve graphs to eliminate glare on a piano music stand.
- **Enlarged HUD Cents Display:** Large high-contrast note name and numerical cents deviation readable from 60–70 cm, color-coded:
  - **Green:** within ±1.5 c
  - **Yellow:** ±1.5 c to ±5.0 c
  - **Red:** outside ±5.0 c
- **Auto-Advance (2s):** Optional checkbox that automatically advances focus to the next semitone after 2 seconds of a stable tone.
- **Zero Qwt Dependency:** Replaced Qwt in `PlotsDialog` with a lightweight native Qt 6 `QPainter` plot widget (linear/log Y-axis, mouse zoom, Ctrl+drag pan, zoom history).

### Telemetry & Diagnostics
- **MQTT Air Humidity Telemetry (`libmosquitto`):** Non-blocking background MQTT client subscribing to a user-configured topic (supports both plain numeric payloads like `50` and JSON payloads like `{"humidity": 35.4}`). Displays `RH: XX.X% [MQTT]` (or `RH: N/A`) in the status bar and stores config in `~/.config/entropy-piano-tuner/mqtt.conf`.
- **88-Key CSV Report Export:** Dedicated *Izvezi CSV izvještaj* action exporting all 88 keys (key number, note name, measured Hz, target Hz, cents deviation, inharmonicity $B$) with timestamp, MQTT humidity (editable), and user notes in the header.

---

## Building on Ubuntu Linux (Qt 6)

### Prerequisites
```bash
sudo apt install -y build-essential git qmake6 cmake \
  qt6-base-dev qt6-multimedia-dev qt6-svg-dev \
  libfftw3-dev libmosquitto-dev libasound2-dev libpulse-dev
```

### Clone & Build (Release, self-contained binary)
```bash
git clone --recurse-submodules https://github.com/lovrosverko/Entropy-Piano-Tuner-Qt6.git
cd Entropy-Piano-Tuner-Qt6
mkdir -p build && cd build
qmake6 CONFIG+=release ../entropypianotuner.pro
make -j$(nproc)
```

*(On Linux, `core` and all tuning algorithms — `entropyminimizer`, `pitchraise`, `resettorecording` — are linked statically into a single self-contained binary at `build/bin/entropypianotuner`.)*

### User-Space Installation (No `sudo` Required)
```bash
mkdir -p ~/.local/bin ~/.local/share/icons ~/.local/share/applications ~/.config/entropy-piano-tuner
cp build/bin/entropypianotuner ~/.local/bin/entropy-piano-tuner
chmod +x ~/.local/bin/entropy-piano-tuner
cp appstore/icons/entropypianotuner.png ~/.local/share/icons/entropy-piano-tuner.png
```

### MQTT Configuration (`~/.config/entropy-piano-tuner/mqtt.conf`)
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
*(Can also be edited directly from the **MQTT** button in the application toolbar.)*

---

## Acknowledgments & License

A huge thank you to the original authors and maintainers who made this project possible:
- **Haye Hinrichsen** and **Christoph Wick** *(Institute for Physics and Astronomy, University of Würzburg)* — creators of the original **Entropy Piano Tuner** and its remarkable entropy-minimization tuning engine.
- **[smcoppola](https://github.com/smcoppola/Entropy-Piano-Tuner-Qt6)** — for migrating the codebase to **Qt 6** and keeping the project alive on modern systems.

Licensed under the **GNU General Public License v3.0 (GPLv3)** — see [gpl_v3.md](gpl_v3.md).
