# NNUE cho KamiEngine (v24)

Lõi NNUE nằm **trong cùng file `.so`** (`engine.cpp` + `nnue.h`), mạng nhúng sẵn qua `nnue_net.inc`.
Không có `nnue_net.inc` hoặc đặt tắt → engine chạy **y hệt v23** (đã so từng nút với v23 trên `tools/ref_d9.txt`, `ref_rep.txt`).

## Kiến trúc
- Đặc trưng: 2 góc nhìn × 14 loại quân tương đối (của ta / của địch) × 90 ô = 1260. Góc nhìn Đen lật dọc (`hàng → 9-hàng`).
- 1260 → H (256, int16, cộng dồn tăng dần) → SCReLU → nối [bên đi, bên kia] (2H) → 1 đầu ra, chọn 1 trong 8 "bucket" theo số quân Xe/Mã/Pháo còn lại.
- Lượng tử: QA=255, QB=64, đầu ra ×400 = centipawn. Trọng số lớp ra kẹp int16 ±127 nên cộng int32 không tràn.
- Cộng dồn tính lười: `mk` chỉ đẩy delta; chỉ tính khi cần đánh giá. Nước null = delta rỗng. Mỗi lần `setup()` (gốc tìm kiếm) tính lại từ đầu.
- Hai chế độ (ghi trong mạng): **tuyệt đối** (thay HCE, có thể trộn `mix%` với HCE) hoặc **phần dư** (HCE + mạng × `mix%`).

## API
- C++: `kami::nnueSet(on, mixPct)`, `nnueLoad(bytes, len)`, `nnueInfo(buf, cap)`.
- Java (`KamiEngine`): `nnueInfo()`, `nnueSet(on, mixPct)`, `nnueLoad(byte[])`. Gọi khi đang không tìm kiếm.
- `.so` cũ chưa có hàm → các wrapper bắt `Throwable`, trả "chưa hỗ trợ", app vẫn chạy.
- Workflow `build-so.yml` giờ đòi ≥ 24 hàm JNI (cũ 21).

## Quy trình huấn luyện (chạy trên máy/Codespace, chỉ cần g++)
```
g++ -O3 -ffp-contract=off -fno-fast-math -std=c++17 -pthread nnue/gen_data.cpp engine.cpp -o build/gen_data
g++ -O3 -march=native -std=c++17 -pthread nnue/train.cpp -o build/train

# 1) dữ liệu tự chơi (ván, ms/nước, độ sâu, seed, tệp ra, số nước mở đầu ngẫu nhiên tối đa)
build/gen_data selfplay 100000 15 5 1 data/sp_1.knd 8
# 2) dữ liệu từ ván người chơi — ĐỊNH DẠNG ĐỌC GIỐNG HỆT BOOK TOOL (Xe 2 tiến 1, X2.4, H2-E2, Pc5, C2.5 h2+3, 炮二平五...,
#    ván cách nhau bằng dòng "...", "Đỏ/Đen đi trước", "Đỏ thắng"/1-0/0-1/和棋 để lấy kết quả)
build/gen_data games vanco.txt 30 6 data/van.knd
# 3) huấn luyện (tự khớp K, mirror trái-phải, Adam, cosine). -mode 1 = phần dư
build/train net.bin -epochs 40 -inc nnue_net.inc data/sp_*.knd data/van.knd
# 4) kiểm tra số nguyên == float + cộng dồn đúng, rồi build .so như thường lệ
g++ -O2 -std=c++17 -pthread -DKAMI_NN_VERIFY -DKAMI_TT_BITS=20 nnue/check_net.cpp engine.cpp -o build/check_net && build/check_net net.bin data/sp_1.knd
```
Vòng 2: `KAMI_NET=net.bin KAMI_MIX=100 build/gen_data selfplay ...` sinh dữ liệu bằng chính mạng, rồi huấn luyện tiếp với `-init net.bin`.

## So sánh mạnh/yếu
`sh nnue/build_nngame.sh` rồi `build/nngame <ván> <ms> <seed> <netA|-> <mixA> <netB|-> <mixB>` (`-` = HCE thuần; kết quả `RES thắng hòa thua` góc nhìn A).

## Kiểm thử bộ đọc ván
`sh nnue/test_gamefmt.sh Book_Tool.html` — trích module `CT` từ Book_Tool.html, chạy bằng node trên ~190 ván nhiều ký hiệu, so từng nước với `gamefmt.h` (C++).

- Cỡ mạng: H=256. Công cụ đổi `.bin` → `nnue_net.inc`: `nnue/bin2inc.py`.
- Hướng dẫn đầy đủ, gồm workflow GitHub `nnue-train.yml`, `nnue-match.yml`: `HUONG_DAN.md`.

## Mạng kèm theo (`nnue/net/net_256_v0.bin`, cũng là `nnue_net.inc`)
- H=256, 8 bucket, chế độ tuyệt đối, huấn luyện trên ~1,2 triệu vị trí tự chơi (độ sâu 5, 15 ms, nhãn = điểm tìm kiếm, λ=1). Chưa dùng ván người chơi.
- Đối đầu với HCE v23 (cùng mã nguồn, chỉ khác NNUE bật/tắt, 1 luồng, 60 ms/nước): 36-9-15 (≈67%). Mẫu nhỏ, chỉ mang tính tham khảo.
- Chưa build/chạy trên Android thật: `.so` do workflow `build-so.yml` build; ở đây chỉ chạy trên host x86-64.
