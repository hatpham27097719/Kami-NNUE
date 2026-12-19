# kami-engine-v24 – engine Cờ Tướng Kami (C++ thuần) + NNUE + công cụ chỉnh trọng số

**Hướng dẫn đầy đủ (GitHub, build, API, huấn luyện NNUE, ván Book Tool): xem `HUONG_DAN.md`.**

App Kami **v22** chỉ dùng engine C++ (`libkamiengine.so` + `kami/engine/KamiEngine.java`), **không còn engine JS dự phòng**.
Nếu `.so` không nạp được, app báo "chưa nạp engine C++" và chỉ đi nước ăn quân đơn giản, nên luôn kiểm tra `.so` có trong app.

## Mới ở v23: engine nhanh hơn, kết quả giữ nguyên
- `engine.cpp` viết lại các vòng quét: bảng tia liên tục (`RSQ/RLN`) thay chuỗi `NXT[]` cho sinh nước, đếm nước đi Xe/Pháo, kiểm tra chiếu; đếm Tốt theo cột (`PCOL`) thay quét cột khi chấm Xe; chỉ gọi `inChk` đầy đủ khi nước đi có thể đổi tình trạng chiếu (`ownChk/givesChk`, bảng `REL`).
- Kiểm chứng: 58 thế cờ, độ sâu 10, 13.055.564 nút: số nút, điểm, nước đi **giống hệt v22** (mã băm kết quả trùng). Số lệnh giảm ~12%, thời gian đo trên x86 giảm 6–12%.
- Trận thử 40 ván 100 ms (v23 đấu v22): +35 ±46 Elo, phù hợp với việc chỉ nhanh hơn.
- Đã thử PGO (gcc, x86): không nhanh thêm nên không đưa vào.
- Lưu ý khi tự biên dịch hai bản vào một file chạy (tune/): bảng tia phải khởi tạo trong `init()`, không dùng khởi tạo tĩnh (đã làm).

## Mới ở v22: Book khai cuộc chạy trong C++
- `book.cpp` / `book.h`: giải mã và tra cứu 4 file `ct_book1..4.js` ngay trong `.so` (cùng định dạng cũ). Engine tìm nước **không đổi** (`engine.cpp` giữ nguyên v21).
- Đo trên 1,5 triệu vị trí của book hiện tại: nạp 50 ms (JS: ~2,2 giây, giật máy ở nước 9, 19, 29), RAM ~37 MB (JS: ~100 MB+), mỗi lần tra ~0,7 µs. So khớp 119.500 truy vấn (kể cả khoá đối xứng gương và khoá không có) với hàm `bkGet` JS: 0 khác biệt.
- Java: `KamiEngine.bkLoad / bkReady / bkGet`. App v22c nạp 4 file asset ở luồng nền lúc khởi động; chưa nạp xong (hoặc lỗi) thì tự dùng đường JS cũ, nên không có rủi ro mất book.
- Kiểm tra lại sau khi đổi book: `build/host/kami_book <thư mục>` (cần `shard1..4.txt` + `expect.txt` tạo bằng `tools/book_check.js`).

## Thư mục
| Đường dẫn | Việc |
|---|---|
| `engine.cpp`, `engine.h`, `tables.inc` | **Engine** (tìm kiếm, đánh giá). Nâng cấp engine sửa ở đây |
| `jni_bridge.cpp` | Cầu JNI cho lớp `kami.engine.KamiEngine` (đừng đổi tên hàm `Java_kami_engine_KamiEngine_*`) |
| `java/kami/engine/KamiEngine.java` | Lớp Java dùng trong Sketchware (đúng tên file `KamiEngine.java`, package `kami.engine`) |
| `tuned_params.h` | (tuỳ chọn) trọng số đã tune. **Có file này cạnh `engine.cpp` là engine tự dùng**; xoá = về trọng số gốc |
| `tune/` | Công cụ tune (`tune.py`, `apply_params.py`, `tgame.cpp`) – dùng chung `engine.cpp` ở thư mục cha |
| `.github/workflows/` | `build-so.yml` (build `.so`), `tune.yml` (chỉnh trọng số), `validate.yml` (kiểm chứng) |
| `tools/` | Dữ liệu so khớp với engine JS cũ (chỉ chạy được khi chưa có `tuned_params.h`) |

## Dùng trên GitHub (upload toàn bộ nội dung gói vào gốc repo)
1. **Build `.so`:** Actions → `build-so` → Run workflow → tải artifact `kamiengine-so` (`arm64-v8a/`, `armeabi-v7a/`).
   Có `tuned_params.h` ở gốc repo thì `.so` mang trọng số đã tune; log bước đầu in nội dung file để xác nhận.
2. **Tune:** Actions → `Chinh trong so Kami` → Run workflow (mặc định 4 giờ, 200 ms/nước, kiểm chứng 400 ván).
   - Chạy lần đầu: để trống `start` hoặc không có file `params_start.json`, đặt `a0=0.03`, `c0=0.10`.
   - Chạy tiếp: tải `params_best.json` của lần trước, đổi tên `params_start.json`, upload vào thư mục `tune/`; `a0=0.01–0.015`, `c0=0.04–0.06`.
   - Kết quả: artifact `ket-qua-chinh` gồm `params_best.json`, `tuned_params.h`, `validate_result.txt` (dòng Elo và sai số).
3. **Đưa vào app:** upload `tuned_params.h` vào **gốc repo** (cạnh `engine.cpp`) → `build-so` tự chạy lại → thay 2 file `.so` trong Native Library Manager.
4. **Kiểm chứng riêng:** `validate.yml` đấu trọng số gốc với một file trọng số (đổi `params`, `games`, `ms`).
   Chỉ tin kết quả dương rõ (lớn hơn sai số ~2 lần). Elo tự đấu thường lớn hơn mức tăng thật.

Nếu thư mục dự án nằm trong thư mục con của repo, workflow phải nằm ở `.github/workflows/` của **gốc repo** và đổi `working-directory` (`.` trong `build-so.yml`, `tune` trong `tune.yml`/`validate.yml`) thành `thu-muc-con` / `thu-muc-con/tune`.

## Tune trên máy tính / Termux
```
cd tune
python3 tune.py run --hours 1 --ms 100 --a0 0.03 --c0 0.10    # chỉnh, lưu params_best.json sau mỗi vòng
python3 tune.py validate --games 100 --ms 200 --params params_best.json
python3 apply_params.py params_best.json                       # ghi tuned_params.h (tune/ và thư mục engine)
```
Cần `g++` và Python 3. 21 hệ số (tên trong `tune.py`, biến `NAMES`), mỗi hệ số nhân với giá trị gốc (1.0), giới hạn 0.5–1.8.

## Build `.so` tại máy (tuỳ chọn)
`ANDROID_NDK_HOME=/duong/dan/ndk ./build_ndk.sh` (nếu có) hoặc dùng lệnh `cmake` như trong `build-so.yml`. Đừng đổi `-ffp-contract=off` trong `CMakeLists.txt`.

## Gắn vào Sketchware Pro
1. Native Library Manager: thêm `libkamiengine.so` (`arm64-v8a`, nên thêm cả `armeabi-v7a`).
2. Thêm `KamiEngine.java` (package `kami.engine`). File Java của app (MAIN / TACH_BOOK v21) đã gọi sẵn `KamiEngine`, không cần sửa thêm.
3. Mẹo kiểm tra: nhấn giữ vùng nhật ký nước đi để mở bảng đo tốc độ; dòng "Engine C++ (.so): DANG DUNG" xác nhận `.so` đã nạp.

## Ghi chú
- `KamiEngine.VERSION = "v21"`; API Java không đổi so với 9.17 (đã có `evalRed`).
- Kiểm thử host: `kami_test` (perft), `kami_mt` (đa luồng), `kami_bench`. CI chạy perft luôn; phần so khớp với JS chỉ chạy khi chưa có `tuned_params.h`.
- Engine tune nhận hệ số tại thời điểm chạy (`KAMI_TUNE`); khi build `.so` có `tuned_params.h`, hệ số được "nướng" vào lúc khởi động.

## NNUE (v24)
Lõi NNUE tích hợp trong `.so` (`nnue.h`, mạng nhúng `nnue_net.inc`, mặc định BẬT). Tắt: `KamiEngine.nnueSet(0, -1)`; xem trạng thái: `KamiEngine.nnueInfo()`.
Huấn luyện lại / từ ván cờ theo định dạng Book Tool: xem `nnue/README_NNUE.md`.
