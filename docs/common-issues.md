# Các lỗi thường gặp khi gõ tiếng Việt trên Linux

Tài liệu này tổng hợp các lỗi phổ biến khi dùng HyprKey và các bộ gõ Fcitx5
khác, kèm cách khắc phục. Lỗi thuộc về ứng dụng thì ghi rõ là của ứng dụng,
không phải của bộ gõ.

---

## 1. Bộ gõ không hoạt động

### 1.1. Không thấy HyprKey trong `fcitx5-configtool`

- **Hiện tượng**: Đã cài nhưng danh sách input method không có mục `HyprKey`.
- **Nguyên nhân**: Fcitx5 chỉ đọc addon từ những thư mục trong `FCITX_ADDON_DIRS`
  và `<XDG_DATA_DIRS>/fcitx5/addon`. Cài user-local thì phải có biến môi trường
  trỏ tới `~/.local/lib/fcitx5`.
- **Cách khắc phục**:

  ```bash
  # Kiểm tra biến môi trường
  echo "$FCITX_ADDON_DIRS"
  ls ~/.local/lib/fcitx5/hyprkey.so
  ls ~/.local/share/fcitx5/addon/hyprkey.conf

  # Cài lại rồi đăng nhập lại (biến môi trường chỉ có tác dụng ở phiên mới)
  ./platforms/linux/scripts/install.sh
  ```

  Nếu desktop khởi động Fcitx5 qua systemd (Omarchy dùng
  `omarchy-fcitx5.service`), installer đã ghi drop-in
  `~/.config/systemd/user/omarchy-fcitx5.service.d/50-hyprkey-addon-dir.conf`.
  Với session dùng UWSM, installer ghi thêm
  `~/.config/uwsm/env.d/20-hyprkey-fcitx`.

### 1.2. Đã cài nhưng gõ vẫn ra tiếng Anh

- **Hiện tượng**: Gõ `vieejt` ra `vieejt` thay vì `việt`.
- **Nguyên nhân**: Input method hiện tại chưa phải HyprKey, hoặc engine đang tắt.
- **Cách khắc phục**:

  ```bash
  hk status   # xem input method hiện tại
  hk on       # chọn và bật HyprKey
  ```

  Trong nhiều desktop, `Ctrl+Space` chỉ chuyển giữa các input method trong group;
  hãy chắc chắn `HyprKey` nằm trong group đó.

### 1.3. Chỉ một ứng dụng không gõ được tiếng Việt

- **Hiện tượng**: Chrome gõ được, nhưng một app Electron/Qt lại không.
- **Nguyên nhân**: App không nạp module IM của Fcitx5.
- **Cách khắc phục**:
  - Kiểm tra app có đọc `GTK_IM_MODULE` / `QT_IM_MODULE` không.
  - Với app chạy qua Flatpak, cần cấp quyền truy cập Fcitx5
    (`flatpak override --talk-name=org.fcitx.Fcitx5`).
  - Khởi động lại app sau khi đổi biến môi trường.

---

## 2. Chữ bị sai hoặc bị lặp

### 2.1. Lặp ký tự khi gõ nhanh

- **Hiện tượng**: `trường` → `TTrường`, hoặc mất dấu giữa chừng.
- **Nguyên nhân**: Client tự xử lý văn bản (autocomplete, canvas editor) và
  không đồng bộ kịp với thao tác xoá + chèn của bộ gõ.
- **Cách khắc phục**:
  - Với app có preedit tốt (GTK, Qt), HyprKey đã dùng preedit.
  - Với app không hỗ trợ preedit, engine dùng `deleteSurroundingText` +
    `commitString`; nếu app vẫn lỗi, thử tắt tính năng autocomplete/ghép từ
    của app đó.
  - Ghi lại tên app và cách gõ để mở issue.

### 2.2. Gõ tiếng Anh bị thành tiếng Việt

- **Hiện tượng**: `text` → `têt`, `with` → `ưith`.
- **Cách khắc phục**:
  - Auto-restore bật mặc định: nhấn **Space** sau từ, engine sẽ khôi phục từ
    tiếng Anh.
  - Với từ vừa hợp lệ tiếng Việt vừa là tiếng Anh (`mix`, `box`, `six`), nhấn
    **ESC** để khôi phục.
  - Tắt tạm bộ gõ bằng `Ctrl+Space` khi gõ nhiều tiếng Anh liên tục.

### 2.3. Dấu đặt sai chỗ

- **Hiện tượng**: `hoà` thay vì `hòa` (hoặc ngược lại).
- **Nguyên nhân**: Kiểu đặt dấu kiểu cũ (truyền thống) so với kiểu mới.
- **Cách khắc phục**: bật/tắt `modern tone` trong cấu hình addon; mặc định
  HyprKey dùng kiểu mới (`hoà`, `khoẻ`, `thuỷ`).

---

## 3. Lỗi do môi trường desktop

### 3.1. Không có tiếng Việt sau khi đăng nhập

- **Nguyên nhân**: Fcitx5 chưa chạy, hoặc biến môi trường IM chưa được nạp.
- **Cách khắc phục**:

  ```bash
  # Kiểm tra Fcitx5 có chạy không
  pgrep -a fcitx5

  # Nạp lại biến môi trường trong shell hiện tại
  source ~/.profile

  # Khởi động lại Fcitx5
  fcitx5 -d -r --replace
  ```

### 3.2. Wayland: cửa sổ XWayland không nhận chữ

- **Hiện tượng**: App chạy qua XWayland gõ được tiếng Việt nhưng vị trí
  preedit/candidate hiển thị sai chỗ.
- **Nguyên nhân**: Hạn chế của XWayland, không phải của engine.
- **Cách khắc phục**: ưu tiên bản Wayland native của app nếu có.

### 3.3. Terminal và Vim

- **Hiện tượng**: Preedit che mất nội dung, hoặc phím tắt xung đột.
- **Cách khắc phục**:
  - Tắt bộ gõ (`Ctrl+Space`) khi gõ lệnh hoặc dùng chế độ normal của Vim.
  - Với terminal hỗ trợ tốt input method (foot, kitty, ghostty), preedit hiển
    thị đúng; các terminal khác có thể chỉ thấy chữ sau khi commit.

---

## 4. Gỡ cài đặt và cài lại

```bash
hk uninstall                 # gỡ bản user-local, giữ input method khác
./platforms/linux/scripts/install.sh   # cài lại từ source
```

Installer giữ nguyên `~/.config/fcitx5/profile` của bạn (chỉ thêm mục HyprKey),
sao lưu profile/config trước khi sửa, và gỡ đúng những gì nó đã thêm.

---

> **Lời khuyên chung**:
>
> - Chỉ bật **một** bộ gõ tiếng Việt trong một group Fcitx5 để tránh xung đột.
> - Cập nhật HyprKey trước khi báo lỗi: `hk update`.
> - Khi báo lỗi, kèm tên app, kiểu gõ (Telex/VNI), và chuỗi gõ → kết quả mong đợi.
