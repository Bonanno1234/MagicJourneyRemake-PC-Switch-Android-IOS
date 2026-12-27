# Magic Journey — Tiên Đào Diễn Nghĩa (仙桃演義) Remake (PC, Switch, Android & iOS)

**Remastered by Bonano** • [Tiếng Việt (Vietnamese Guide)](README_VI.md)
<img width="1280" height="720" alt="2026122709565400" src="https://github.com/user-attachments/assets/01875751-48c5-4eb5-ad42-5758d9ecc4af" />
Complete multi-platform remake, localization, and source repository for **Magic Journey** (*仙桃演義 / Tiên Đào Diễn Nghĩa*, I.A.M. BIG 2), cleanly separated into pure **English** and pure **Vietnamese** editions across **4 platforms**:

| Platform | Edition | Location / Output | Details |
|---|---|---|---|
| **Windows PC** | **English & Vietnamese v1.9** | `releases/English_v1.9/`, `releases/Vietnamese_v1.9/` | Prebuilt native DirectDraw 7 fullscreen, Arcade Cabinet Bezel, Alt+Tab recovery, crack-free 320ms DirectSound audio |
| **Nintendo Switch** | **English & Vietnamese v1.9.1** | `releases/NintendoSwitch_v1.9/` (`MagicJourney_EN.nro`, `TienDaoDienNghia_VI.nro`) | Prebuilt pure `libnx` `.nro` (RomFS + Icon + NACP bundled, exact OKI 1MHz/132 & 165 audio, instant boot) |
| **Android** | **English & Vietnamese v1.9.1** | `android/` → `MagicJourney_EN.apk`, `TienDaoDienNghia_VI.apk` | Native Android NDK + Kotlin + AudioTrack 44.1kHz + multi-touch cabinet UI (auto-built via GitHub Actions) |
| **iPhone / iPad (iOS)** | **English & Vietnamese v1.9.1** | `ios/` → `MagicJourney_EN.ipa`, `TienDaoDienNghia_VI.ipa` | Native Swift + ObjC++ + AVAudioEngine 44.1kHz + multi-touch cabinet UI (auto-built via GitHub Actions) |

<img width="1280" height="720" alt="2026122709563600" src="https://github.com/user-attachments/assets/8cd5c721-4143-42bc-b5ed-b2718e577df6" />

---

## 1. Android & iPhone (iOS) Native Apps (`android/`, `ios/`)

Both mobile apps share the exact same C++ Z80 + OKI MSM6295 emulator core (`switch/src/peach_core.cpp`, `z80.c`) with exact `1MHz / 132 & 165` audio speed, silent instant boot, multi-touch Arcade Cabinet Bezel (16 bet doors, 4 big buttons, 6 side buttons), automatic `PEACH.DAT` save persistence, and strict pure-Vietnamese / pure-English builds.

### Getting Ready-to-Install `.apk` and `.ipa` Files (Zero Local Setup)
1. Push this repository to GitHub.
2. Open the **Actions** tab on your GitHub repository:
   - **Build Android APKs (VI & EN)** automatically compiles and signs:
     - `TienDaoDienNghia_VI.apk` & `MagicJourney_EN.apk` — download and install directly on any Android 7.0+ phone/tablet.
   - **Build iOS IPAs (VI & EN)** automatically compiles on macOS:
     - `TienDaoDienNghia_VI.ipa` & `MagicJourney_EN.ipa` — install on iPhone/iPad (iOS 14+) via **TrollStore**, **AltStore**, **SideStore**, or **Sideloadly**.

### Building Locally
- **Android** (requires Android Studio / NDK + JDK 17):
  ```bash
  cd android
  ./gradlew assembleViRelease assembleEnRelease
  ```
- **iOS** (requires macOS + Xcode + `brew install xcodegen`):
  ```bash
  cd ios
  xcodegen generate
  open MagicJourneyIOS.xcodeproj
  ```

---

## 2. Nintendo Switch Edition (v1.9.1 — Pure `libnx`)

Prebuilt `.nro` binaries are already included in `releases/NintendoSwitch_v1.9/`:
- **English**: `sdmc:/switch/MagicJourney/MagicJourney_EN.nro` (saves to `sdmc:/switch/MagicJourney/PEACH.DAT`)
- **Vietnamese**: `sdmc:/switch/TienDaoDienNghia/TienDaoDienNghia_VI.nro` (saves to `sdmc:/switch/TienDaoDienNghia/PEACH.DAT`)

### Switch Controls (Joy-Con / Pro Controller & Touchscreen)
| Input | Function |
|---|---|
| **D-Pad / Left Stick** | Select bet door (A–R) |
| **A** / **B** | Place bet (hold for rapid bet) / Cancel bet |
| **X** or **`+` (Plus)** | Start / Stop spin |
| **L** / **R** | Left / Right |
| **ZL** / **ZR** / **R3** | Insert Coin / Key In / Key Out |
| **Y** / **L3** | Settings (TEST) / Mute Audio |
| **Touchscreen** | Tap any bet door (A–R) or button directly |
| **L + R + `-` + `+`** | Exit to Homebrew Menu |

### Building Switch `.nro` From Source (Pure `libnx` — Zero Portlibs)
```bash
cd switch
make LANG=vi -j$(nproc)   # -> TienDaoDienNghia_VI.nro
make LANG=en -j$(nproc)   # -> MagicJourney_EN.nro
```

---

## 3. Windows PC Edition (v1.9 — Native DirectDraw 7)

Copy `releases/English_v1.9/` or `releases/Vietnamese_v1.9/` anywhere and run **`PEACH.EXE`** directly.
- **Controls**: `Left Click` (bet/buttons), `9`/`Num9` (Coin), `F8+F9` (Key In), `F8+F12` (Key Out), `Enter`/`Space` (Start/Stop), `←`/`→` (Left/Right), `Backspace` (Cancel), `F1` (Settings/TEST), `ESC` (Exit).

---

*Remastered by Bonano — 2026*
