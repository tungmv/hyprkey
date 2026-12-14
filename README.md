<h1 align="center">
  <img src="assets/logo.png" alt="HyprKey Logo" width="128" height="128"><br>
  HyprKey
</h1>

<p align="center">
  <img src="https://img.shields.io/badge/License-BSD--3--Clause-blue.svg" alt="License: BSD-3-Clause">
  <img src="https://img.shields.io/badge/Platform-Linux-FCC624?logo=linux&logoColor=black" />
</p>

<p align="center">
  <strong>Bộ gõ tiếng Việt miễn phí, nhanh, ổn định cho Linux.</strong><br>
  Cài là dùng. Không quảng cáo. Không thu thập dữ liệu.
</p>

---

## ✨ Tính năng

- ⚡ **Siêu nhanh** — xử lý mỗi phím dưới 1ms, engine lõi Rust, ~20MB RAM
- ⌨️ **Telex & VNI** — chọn kiểu gõ quen thuộc, đổi bằng `hk telex` / `hk vni`
- 🎯 **Đặt dấu chuẩn** — tự động theo [quy tắc mới](https://vi.wikipedia.org/wiki/Quy_t%E1%BA%AFc_%C4%91%E1%BA%B7t_d%E1%BA%A5u_thanh_c%E1%BB%A7a_ch%E1%BB%AF_Qu%E1%BB%91c_ng%E1%BB%AF): `hoà`, `khoẻ`, `thuỷ`
- 🔤 **Auto-restore tiếng Anh** — gõ `text`, `expect`, `user`, `push`, `sort` → tự khôi phục khi nhấn space
- ⎋ **Gõ ESC tự khôi phục** — gõ `user` → `úẻ` → nhấn **ESC** → `user`
- 🔠 **Tự viết hoa đầu câu** — gõ `ok.` Space `b` → `B` hoa
- ✂️ **Gõ tắt** — `vn` → `Việt Nam`, `ko` → `không`
- 🔌 **Mọi app** — Chrome, VS Code, Zed, Notion, Telegram, Ghostty, Kitty, foot
- 🛡️ **Không gọi mạng** — offline hoàn toàn, không telemetry, không tài khoản

### 🧩 Vì sao là Fcitx5 addon

HyprKey là addon cho Fcitx5, không phải app chặn phím riêng. Nghĩa là:

- Chạy trên cả Wayland và X11 mà không cần quyền đặc biệt
- Không có preedit gạch chân: chữ được commit thẳng vào ô nhập
- Sống chung được với bàn phím Nhật, Hàn, Trung trong cùng một profile Fcitx5
- Cài/gỡ bằng script, giữ nguyên các input method khác đang có

---

## 📥 Cài đặt

```bash
curl -fsSL https://raw.githubusercontent.com/tony/hyprkey/main/scripts/setup/linux.sh | bash
```

Sau khi cài:

1. Đăng xuất rồi đăng nhập lại để desktop nạp Fcitx5 (nếu Fcitx5 chưa chạy).
2. `source ~/.profile` để dùng lệnh `hk` ngay trong terminal hiện tại.
3. `hk on` để chọn HyprKey.

Hoặc build từ source:

```bash
git clone https://github.com/tony/hyprkey
cd hyprkey
./platforms/linux/scripts/build.sh
./platforms/linux/scripts/install.sh
```

Chi tiết: [docs/install-linux.md](docs/install-linux.md)

## 🎛️ Dùng hằng ngày

| Lệnh | Chức năng |
|------|-----------|
| `hk` hoặc `hk toggle` | Bật/tắt riêng HyprKey |
| `hk on` | Chọn và bật HyprKey |
| `hk off` | Tắt HyprKey nếu đang được chọn |
| `hk telex` / `hk vni` | Đổi kiểu gõ |
| `hk status` | Xem trạng thái HyprKey và input method hiện tại |
| `hk update` | Cài bản mới nhất |
| `hk uninstall` | Gỡ HyprKey, giữ nguyên input method khác |
| `hk version` | Xem phiên bản |

Phím chuyển input method mặc định của Fcitx5 là `Ctrl + Space`.

---

## 🔤 Auto-restore tiếng Anh

Khi gõ tiếng Anh bằng Telex, một số chữ cái bị nhận nhầm thành dấu tiếng Việt (`s` → sắc, `w` → ư...). **HyprKey tự động khôi phục** khi nhấn **Space**.

| Gõ         | Telex thuần | HyprKey       |
| :--------- | :---------- | :------------ |
| `text `    | `têt ` ❌   | `text ` ✅    |
| `expect `  | `ễpct ` ❌  | `expect ` ✅ |
| `with `    | `ưith ` ❌  | `with ` ✅    |
| `tesla `   | `téla ` ❌  | `tesla ` ✅   |
| `luxury `  | `lủuy ` ❌  | `luxury ` ✅  |
| `case `    | `cáe ` ❌   | `case ` ✅    |

### ⚠️ Giới hạn

Một số từ tiếng Anh tạo ra cấu trúc **hợp lệ tiếng Việt** nên không thể tự nhận diện: `mix` → `mĩ`, `box` → `bõ`, `six` → `sĩ`.

**Giải pháp:** Nhấn **ESC** sau khi gõ để khôi phục.

---

## 🔧 Kiến trúc

```
Bàn phím
   ↓
Fcitx5 (addon C++)
   ↓
HyprKey engine (Rust core, FFI)
   ↓
Commit chữ vào ô nhập
```

- `core/` — FFI adapter over the [Funput](https://github.com/Funput/Funput) engine (`core/vendor/funput-{core,engine}`, MIT, vendored nguyên vẹn từ upstream): keycode → char, giữ nguyên bề mặt `ime_*` cho addon C++
- `platforms/linux/` — addon Fcitx5: keycode map, cầu FFI, cài đặt, CLI, test
- `docs/` — thuật toán xử lý, kiểm tra âm tiết, kiến trúc hệ thống

Tài liệu kỹ thuật:

- [Hướng dẫn phát triển](docs/development.md)
- [Kiến trúc hệ thống](docs/system-architecture.md)
- [Thuật toán xử lý](docs/core-engine-algorithm.md)
- [Quy tắc kiểm tra âm tiết](docs/validation-algorithm.md)
- [Hệ thống chữ viết tiếng Việt & phương pháp gõ](docs/vietnamese-language-system.md)

---

## 📄 License

Copyright © 2025 HyprKey Contributors. [BSD-3-Clause](LICENSE). Engine từ Funput theo [MIT](core/vendor/LICENSE.funput).
