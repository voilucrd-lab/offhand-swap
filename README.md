# OffhandSwap – nút đổi tay chính ⇄ tay phụ (LeviLauncher Android)

Nút nổi nằm ngang trên màn hình, bấm để đổi vật phẩm đang cầm sang tay trái (offhand) và ngược lại.

- Công tắc "Đổi tay Offhand (thử nghiệm)" trong Mod Menu của LeviLauncher, mặc định TẮT; bật thì nút mới hiện.
- Chỉnh kích thước (0.6–2.0), độ mờ (20–100%) và mã phím ngay trong Mod Menu.
  Vị trí / kích thước / độ mờ cũng chỉnh được trong HUD editor của LeviLauncher.
- Không hook hàm nào của game: nút chỉ gửi phím mà game gán cho "Swap Offhand" (mặc định **F**, Android keycode 34).
  Nếu game của bạn gán phím khác, đổi "Mã phím gửi đi" hoặc đặt lại phím trong
  Cài đặt game > Bàn phím & chuột.

## Build (cần làm 1 lần, trên GitHub, không cần cài gì)

Repo này chỉ có mã nguồn; file `.so` phải được biên dịch bằng Android NDK.

1. Tạo repo GitHub mới, đưa các file này lên đúng tên:
   `CMakeLists.txt`, `main.cpp`, `package.py`, `VERSION`, và `.github/workflows/build.yml`
   (trên điện thoại: Add file > Create new file, gõ đường dẫn `.github/workflows/build.yml` rồi dán nội dung).
2. Vào tab **Actions** > **Build OffhandSwap** > **Run workflow**.
3. Xong thì mở lần chạy đó, tải artifact **OffhandSwap**. Bên trong có 2 file:
   - `OffhandSwap-1.0.0-android-arm64.lip.zip`: gói có `lip.toml` ở gốc, dùng cho trình cài gói của LeviLauncher
     (đây là file thay cho `offhand-swap-mod.zip` bị lỗi "the archive has no lip.toml").
   - `OffhandSwap-1.0.0-arm64-v8a.levipack`: cách dự phòng, dùng nút nhập mod của LeviLauncher.

## Cài và dùng

1. LeviLauncher > cài gói `.lip.zip` (hoặc nhập `.levipack`) vào đúng phiên bản Minecraft đang chạy.
2. Vào game > nút MOD của LeviLauncher > bật **Đổi tay Offhand (thử nghiệm)**.
3. Nút ⇄ hiện ra; kéo / chỉnh to nhỏ / độ mờ theo ý.

## Ghi chú

- SDK ghim ở commit `cc08b40` của `LiteLDev/preloader-android` (bản mới nhất lúc viết). Nếu LeviLauncher cập nhật
  và mod không nạp được, đổi `GIT_TAG` trong `CMakeLists.txt` theo bản preloader mà launcher đang dùng rồi build lại.
- `minecraft_versions` trong manifest là `1.26.*` và `26.*`; sửa trong `package.py` nếu launcher báo không khớp phiên bản.
