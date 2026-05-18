# Crypto Lunaticos — OBS Native Plugin

Native OBS Studio plugin with a dock panel for **multi-streaming** to YouTube, Facebook, Twitch, TikTok, Kick, Instagram, X (Twitter), and LinkedIn simultaneously.

## Features

- **Multi-stream RTMP** — Stream to 8+ platforms at once with individual encoders per platform
- **Persistent settings** — RTMP URLs, stream keys, bitrate, and metadata saved automatically to `%APPDATA%\obs-studio\plugin_config\crypto-lunaticos\multistream.json`
- **Scheduled streaming** — Set a date/time for automatic stream start with live countdown
- **Individual platform control** — Enable/disable, RTMP/RTMPS toggle, bitrate per platform
- **Metadata fields** — Title, category, and description inputs per platform
- **Real-time status** — LIVE indicators with error reporting in dock log
- **OBS logging** — All operations logged with `[crypto-lunaticos]` tag in OBS log viewer
- **Thread-safe** — OBS callbacks properly dispatched to Qt main thread via `QMetaObject::invokeMethod`

## Installation

### Option A: Download DLL
1. Download `crypto-lunaticos-obs.dll` from [Releases](https://github.com/gaitaonline1981/crypto-lunaticos-obs/releases)
2. Close OBS Studio
3. Copy to: `C:\Program Files\obs-studio\obs-plugins\64bit\`
4. Open OBS Studio

### Option B: Build from source

**Requirements:**
- OBS Studio 32.1.2
- Qt 6.8.3 MSVC 2022
- CMake 3.24+
- Visual Studio 2022 Build Tools

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DOBS_SDK_DIR="path/to/.obs-sdk" -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/msvc2022_64"
cmake --build build --config RelWithDebInfo
Copy-Item build/RelWithDebInfo/crypto-lunaticos-obs.dll "C:\Program Files\obs-studio\obs-plugins\64bit\"
```

## Usage

### Open the dock
| Español | English |
|---------|---------|
| Menú **Acoplamientos** → **Crypto Lunaticos** | Menu **Docks** → **Crypto Lunaticos** |

### Platform setup
For each platform:
1. **Enable** the checkbox
2. Enter **RTMP URL** (pre-filled with defaults)
3. Enter **Stream Key** from the platform's dashboard
4. Set **Bitrate** (default per platform)
5. Toggle **RTMPS** if available

See stream key locations in the platform dashboards (documented inline in the plugin).

### Controls
| Button | Description |
|--------|-------------|
| **Start All** | Start enabled platforms simultaneously |
| **Stop All** | Stop all active streams |
| **Schedule** | Set date/time for automatic start |
| **Cancel** | Cancel scheduled start |

When scheduled, a live countdown shows remaining time. At the scheduled moment, Start All fires automatically.

## For Developers

### Project structure
```
crypto-lunaticos-obs/
├── CMakeLists.txt
├── README.md
├── .gitignore
├── cmake/
│   ├── Findlibobs.cmake
│   └── Findobs-frontend-api.cmake
├── include/
│   └── crypto-lunaticos/
│       └── plugin-config.hpp
├── src/
│   ├── plugin-main.cpp          # OBS module entry point
│   ├── plugin-dock.hpp / .cpp   # Qt6 dock widget (UI)
│   ├── bridge-client.hpp / .cpp # HTTP bridge to companion app
│   └── multistream-manager.hpp / .cpp # Core multi-stream engine
├── contracts/
│   └── native-bridge.v1.json    # Bridge API contract
└── data/
    ├── manifest.json            # OBS plugin manifest
    └── locale/                  # i18n
        ├── en-US.ini
        └── es-ES.ini
```

### Architecture

The `MultistreamManager` creates per-platform OBS objects:
- 1 `obs_service_t` (rtmp_custom) per platform
- 1 `obs_output_t` (rtmp_output) per platform
- 1 `obs_encoder_t` (obs_x264) per platform
- 1 `obs_encoder_t` (ffmpeg_aac) per platform

All encoders are independent (not shared), following the obs-multi-rtmp pattern. Each output connects its own signal handlers for start/stop/reconnect events.

Settings persist as JSON in the OBS plugin config directory.

### Bridge API
The plugin can serve as a local HTTP bridge for the companion web app:

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/native/health` | GET | Health check |

## Roadmap

- [x] OBS native dock panel (Qt6)
- [x] Multi-stream RTMP (independent encoders)
- [x] Persistent settings (JSON)
- [x] Scheduled auto-start
- [x] Thread-safe OBS callbacks
- [x] Per-platform metadata (title, category, description)
- [ ] Platform API integration (thumbnails, scheduling via API)
- [ ] Encrypted credential storage
- [ ] Per-platform reconnect strategy
- [ ] Auto-retry on connection failure
- [ ] Scene switching via bridge
- [ ] Cryptocurrency ticker overlay
- [ ] Audio alerts
- [ ] Animated overlay control

## License

Proprietary — Crypto Lunaticos Stream Suite
