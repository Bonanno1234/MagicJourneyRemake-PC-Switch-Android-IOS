# Tiên Đào Diễn Nghĩa — Magic Journey (仙桃演義) Remake (PC, Switch, Android & iOS)

**Bản làm lại bởi Bonano** • [English Guide](README.md)

Kho lưu trữ đầy đủ mã nguồn và bản dựng hoàn chỉnh cho **Tiên Đào Diễn Nghĩa / Magic Journey** (*仙桃演義*, I.A.M. BIG 2), tách riêng hoàn toàn bản **Thuần Tiếng Việt** và **Thuần Tiếng Anh** trên cả **4 nền tảng**:

| Nền tảng | Phiên bản | Vị trí / File cài | Chi tiết |
|---|---|---|---|
| **Windows PC** | **Tiếng Việt & Tiếng Anh v1.9** | `releases/Vietnamese_v1.9/`, `releases/English_v1.9/` | Chơi ngay, toàn màn hình DirectDraw 7 gốc, khung Arcade, sửa Alt+Tab, âm thanh DirectSound 320ms mượt |
| **Nintendo Switch** | **Tiếng Việt & Tiếng Anh v1.9.1** | `releases/NintendoSwitch_v1.9/` (`TienDaoDienNghia_VI.nro`, `MagicJourney_EN.nro`) | File `.nro` thuần `libnx` đã build sẵn (âm thanh chuẩn OKI `1MHz/132 & 165`, vào game tức thì) |
| **Android** | **Tiếng Việt & Tiếng Anh v1.9.1** | `android/` → `TienDaoDienNghia_VI.apk`, `MagicJourney_EN.apk` | App cài trực tiếp Android NDK + Kotlin + AudioTrack 44.1kHz + cảm ứng đa điểm (tự build qua GitHub Actions) |
| **iPhone / iPad (iOS)** | **Tiếng Việt & Tiếng Anh v1.9.1** | `ios/` → `TienDaoDienNghia_VI.ipa`, `MagicJourney_EN.ipa` | App cài trực tiếp Swift + ObjC++ + AVAudioEngine 44.1kHz + cảm ứng đa điểm (tự build qua GitHub Actions) |

![Ảnh khung tủ máy Arcade](docs/preview_arcade_bezel_en.png)

---

## 1. App cài trực tiếp cho Android (`.apk`) & iPhone (`.ipa`)

Cả 2 bản di động dùng chung lõi giả lập C++ Z80 + OKI MSM6295 chuẩn xác (`switch/src/peach_core.cpp`, `z80.c`), giao diện tủ máy Arcade ngang cảm ứng đa điểm (16 cửa cược, 4 nút lớn, các nút chức năng bên cạnh), tự lưu `PEACH.DAT` vĩnh viễn và tách riêng hoàn toàn bản Việt / Anh.

### Cách tải file `.apk` và `.ipa` tự động (không cần cài công cụ trên máy tính)
1. Đẩy toàn bộ thư mục dự án lên kho **GitHub** của bạn.
2. Vào tab **Actions** trên GitHub:
   - **Build Android APKs (VI & EN)** tự động biên dịch và ký sẵn:
     - `TienDaoDienNghia_VI.apk` & `MagicJourney_EN.apk` → tải về điện thoại Android (7.0 trở lên) bấm cài trực tiếp.
   - **Build iOS IPAs (VI & EN)** tự động biên dịch trên máy macOS của GitHub:
     - `TienDaoDienNghia_VI.ipa` & `MagicJourney_EN.ipa` → cài lên iPhone/iPad (iOS 14 trở lên) qua **TrollStore**, **AltStore**, **SideStore** hoặc **Sideloadly**.

### Tự biên dịch trên máy cá nhân
- **Android** (cần Android Studio / NDK + JDK 17):
  ```bash
  cd android
  ./gradlew assembleViRelease assembleEnRelease
  ```
- **iOS** (cần máy Mac + Xcode + `brew install xcodegen`):
  ```bash
  cd ios
  xcodegen generate
  open MagicJourneyIOS.xcodeproj
  ```

---

## 2. Phiên bản Nintendo Switch (v1.9.1 — Thuần `libnx`)

Hai file `.nro` đã biên dịch sẵn nằm trong `releases/NintendoSwitch_v1.9/`:
- **Bản Tiếng Việt**: Chép vào `sdmc:/switch/TienDaoDienNghia/TienDaoDienNghia_VI.nro` (lưu dữ liệu tại `PEACH.DAT` cùng thư mục)
- **Bản Tiếng Anh**: Chép vào `sdmc:/switch/MagicJourney/MagicJourney_EN.nro` (lưu dữ liệu tại `PEACH.DAT` cùng thư mục)

### Phím điều khiển trên Switch (Joy-Con / Pro Controller & Cảm ứng)
| Thao tác | Chức năng |
|---|---|
| **D-Pad / Analog trái** | Chọn cửa cược (A–R) |
| **A** / **B** | Đặt cược (giữ để đặt nhanh) / Hủy cược |
| **X** hoặc **`+` (Plus)** | Bắt đầu / Dừng quay |
| **L** / **R** | Trái / Phải |
| **ZL** / **ZR** / **R3** | Thả xu / Nạp điểm (Key In) / Xả điểm (Key Out) |
| **Y** / **L3** | Cài đặt (Menu TEST) / Tắt mở âm thanh |
| **Cảm ứng màn hình** | Chạm trực tiếp mọi cửa cược & nút bấm |
| **L + R + `-` + `+`** | Thoát về Homebrew Menu |

---

## 3. Phiên bản Windows PC (v1.9 — DirectDraw 7 gốc)

Giải nén `releases/Vietnamese_v1.9/` hoặc `releases/English_v1.9/` và chạy trực tiếp **`PEACH.EXE`**.
- **Phím tắt**: `Chuột trái` (cược/bấm nút), `9`/`Num9` (Thả xu), `F8+F9` (Nạp điểm), `F8+F12` (Xả điểm), `Enter`/`Space` (Bắt đầu/Dừng), `←`/`→` (Trái/Phải), `Backspace` (Hủy cược), `F1` (Cài đặt/TEST), `ESC` (Thoát).

---

*Bản làm lại bởi Bonano — 2026*
