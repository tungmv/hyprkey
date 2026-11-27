# HyprKey trên Linux

HyprKey cho Linux là addon Fcitx5 beta, hiện phát hành binary cho **x86_64**.
Trình cài đặt thêm HyprKey vào profile hiện có và không xoá Bamboo hoặc input
method khác.

## Cài đặt

```bash
curl -fsSL https://raw.githubusercontent.com/tungmv/hyprkey/main/scripts/setup/linux.sh | bash
```

Sau khi cài:

1. Đăng xuất rồi đăng nhập lại để desktop nạp Fcitx5.
2. Chạy `source ~/.profile` để dùng lệnh `hk` ngay trong terminal hiện tại.
3. Chạy `hk on` để chọn HyprKey.

Có thể tải archive thủ công tại
[`hyprkey-linux.tar.gz`](https://github.com/tungmv/hyprkey/releases/latest/download/hyprkey-linux.tar.gz),
giải nén và chạy `hyprkey-linux/install.sh`.

## Sử dụng

| Lệnh | Chức năng |
|------|-----------|
| `hk` hoặc `hk toggle` | Bật/tắt riêng HyprKey |
| `hk on` | Chọn và bật HyprKey |
| `hk off` | Tắt HyprKey nếu đang được chọn |
| `hk vni` | Chuyển sang VNI, tải lại Fcitx5 và bật HyprKey |
| `hk telex` | Chuyển sang Telex, tải lại Fcitx5 và bật HyprKey |
| `hk status` | Xem trạng thái riêng của HyprKey và input method hiện tại |
| `hk update` | Cài bản Linux mới nhất |
| `hk uninstall` | Gỡ HyprKey, giữ nguyên input method khác |
| `hk version` | Xem phiên bản |
| `hk help` | Hiển thị trợ giúp |

Phím chuyển input method mặc định của Fcitx5 thường là `Ctrl + Space`; cấu hình
thực tế phụ thuộc desktop.

## Gỡ cài đặt

```bash
hk uninstall
```

Trình gỡ cài đặt chỉ xoá file và profile item của HyprKey. Bản sao profile trước
lần chỉnh đầu tiên được giữ tại `~/.config/fcitx5/profile.hyprkey.bak`.

## Xử lý sự cố

### Không tìm thấy `hk`

```bash
source ~/.profile
```

Hoặc mở terminal mới sau khi đăng nhập lại.

### HyprKey chưa xuất hiện

```bash
fcitx5 -r
fcitx5-configtool
```

Kiểm tra các file:

```bash
ls ~/.local/lib/fcitx5/hyprkey.so
ls ~/.local/share/fcitx5/inputmethod/hyprkey.conf
```

### Addon không tải được

```bash
ldd ~/.local/lib/fcitx5/hyprkey.so
fcitx5 --verbose=*:4
```

### Kiến trúc ARM64 hoặc distro khác

Binary phát hành hiện chỉ hỗ trợ x86_64. Xem hướng dẫn build trong
[`platforms/linux/README.md`](../platforms/linux/README.md).

## Cài Fcitx5 thủ công

```bash
# Ubuntu/Debian
sudo apt install fcitx5 fcitx5-config-qt

# Fedora
sudo dnf install fcitx5 fcitx5-configtool

# Arch Linux
sudo pacman -S fcitx5 fcitx5-configtool
```
