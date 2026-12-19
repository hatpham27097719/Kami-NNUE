# match/ – so sánh 2 bản engine (code khác nhau)

- `base/` : engine hiện dùng (mốc so sánh). 
- `cand/` : engine ứng viên (bản đang thử). Ban đầu giống hệt `base/`.

Mỗi thư mục có đủ 3 file: `engine.cpp`, `engine.h`, `tables.inc`. Cả hai bên dùng **cùng một bộ trọng số** (`tune/params_start.json`, nếu không có thì trọng số gốc), nên chênh lệch chỉ do khác code.

## Quy trình thử một nâng cấp
1. Sửa `match/cand/engine.cpp` (hoặc dán engine mới vào đó). Giữ nguyên chữ ký hàm trong `engine.h` mà `tune/tgame.cpp` đang dùng, và giữ khối `KAMI_TUNE` để nhận trọng số.
2. Actions → **`So sanh 2 ban engine`** → Run workflow (mặc định 400 ván, 200 ms).
3. Đọc dòng kết quả trong Summary: `Elo(cand - base) = +X (sai so ~ +-Y)`.
   - Dương và lớn hơn khoảng 2 lần sai số: giữ.
   - Gần 0 hoặc âm: bỏ.
4. Nếu giữ: chép 3 file từ `match/cand/` ra gốc repo (đè `engine.cpp`, `engine.h`, `tables.inc`) **và** vào `match/base/` (để lần sau mốc là bản mới). Rồi chạy `build-so`.

Chạy trên máy: `cd tune && python3 tune.py enginematch --games 100 --ms 100`.
