# HƯỚNG DẪN KamiEngine v24 (engine C++ + NNUE)

Tài liệu này thay cho các đoạn hướng dẫn rời rạc trước đó. Mọi bước đều làm được **chỉ bằng GitHub Actions + điện thoại/trình duyệt**; chạy tại máy (g++) là tuỳ chọn.

---
## 1. Gói gồm gì
| Đường dẫn | Việc |
|---|---|
| `engine.cpp/.h`, `tables.inc`, `tuned_params.h` | Engine (tìm kiếm + đánh giá thủ công HCE + trọng số đã tune) |
| `nnue.h` | Lõi NNUE (nạp mạng, chỉ số đặc trưng, suy luận số nguyên) |
| `nnue_net.inc` | **Mạng NNUE nhúng sẵn vào `.so`** (sinh bởi trainer). Xoá file này = `.so` không có NNUE |
| `jni_bridge.cpp`, `java/kami/engine/KamiEngine.java` | Cầu JNI + lớp Java (thêm 3 hàm NNUE) |
| `nnue/` | Công cụ NNUE: `gen_data.cpp` (sinh dữ liệu), `train.cpp` (huấn luyện), `check_net.cpp` (kiểm tra), `nngame.cpp` (đấu thử), `gamefmt.h` (bộ đọc ván giống Book Tool), `net/` (mạng kèm theo) |
| `.github/workflows/` | `build-so.yml` (build `.so`), **`nnue-train.yml`** (huấn luyện), **`nnue-match.yml`** (đấu thử 2 mạng), `tune.yml`/`validate.yml` (tune HCE cũ), `match.yml` |
| `HUONG_DAN.md` | Tệp này |

## 2. Đưa lên GitHub
1. Giải nén `kami-engine-v24.zip`, upload **toàn bộ nội dung bên trong thư mục `kami-engine-v24/`** vào **gốc** repo (để `engine.cpp` nằm cạnh `CMakeLists.txt`, còn `.github/` ở gốc repo).
2. Nếu bắt buộc để trong thư mục con `abc/`: `.github/workflows/` vẫn phải ở gốc repo; sửa `working-directory: .` thành `abc` trong `build-so.yml`, và thêm `working-directory: abc` vào từng bước `run:` của `nnue-train.yml`/`nnue-match.yml`; đường dẫn `paths:` trong `build-so.yml` thêm tiền tố `abc/`.
3. Vào tab **Actions** → bật workflow nếu GitHub hỏi.

## 3. Build `.so` (arm64-v8a + armeabi-v7a)
1. Actions → **build-so** → Run workflow (cũng tự chạy khi push `engine.cpp`, `nnue.h`, `nnue_net.inc`, `tuned_params.h`…).
2. Chạy xong → tải artifact **kamiengine-so** (`arm64-v8a/libkamiengine.so`, `armeabi-v7a/libkamiengine.so`).
3. Workflow tự kiểm tra: perft trên máy chủ, và `.so` phải xuất **≥ 24 hàm JNI** (bản cũ 21; 3 hàm mới là NNUE). Báo lỗi ở bước này = thiếu `jni_bridge.cpp` mới.
4. Có `nnue_net.inc` ở gốc repo → `.so` **mang NNUE, mặc định BẬT**. Không có → chạy HCE như v23.

## 4. Gắn vào app (Sketchware Pro)
1. Native Library Manager: thay `libkamiengine.so` bằng 2 file vừa tải (đúng ABI).
2. Thay `KamiEngine.java` (package `kami.engine`) bằng file trong `java/kami/engine/`.
3. Kiểm tra: gọi `KamiEngine.nnueInfo()` → thấy `NNUE: BAT H=256 nb=8 tuyet-doi mix=100% id=...`.
   - `NNUE: .so cu (chua ho tro)` = app vẫn đang dùng `.so` cũ.
   - `NNUE: khong co mang` = `.so` build khi chưa có `nnue_net.inc`.

### API Java mới (`kami.engine.KamiEngine`)
| Hàm | Ý nghĩa |
|---|---|
| `String nnueInfo()` | Trạng thái: bật/tắt, H, kiểu (tuyệt đối/phần dư), mix, mã mạng |
| `boolean nnueSet(int on, int mixPct)` | `on`: 1 bật, 0 tắt, -1 giữ. `mixPct`: 0–200, -1 giữ. **Tuyệt đối**: 100 = chỉ mạng, <100 = trộn với HCE (50 = nửa nửa). **Phần dư**: HCE + mạng×mix%. |
| `boolean nnueLoad(byte[] knn1)` | Nạp mạng `.bin` khác lúc chạy (ví dụ tải từ asset). `false` nếu sai định dạng (giữ mạng cũ) |

Quy tắc: 2 hàm `nnueSet`/`nnueLoad` **từ chối (trả `false`) khi đang tìm kiếm/ponder** — gọi lại sau khi hủy ponder. Đổi cấu hình NNUE tự xóa bảng băm (điểm cũ/mới không trộn lẫn). Tắt NNUE: `nnueSet(0, -1)`.
Các hàm cũ (`search`, `ponder`, `moveSafe`, `bkGet`…) giữ nguyên.

## 5. Huấn luyện / huấn luyện lại trên GitHub
Actions → **NNUE - sinh du lieu va huan luyen** → Run workflow. Tham số:

| Tham số | Mặc định | Ghi chú |
|---|---|---|
| `minutes` | 210 | Phút sinh dữ liệu tự chơi trên **mọi nhân CPU**. ~1 triệu vị trí ≈ 35 phút trên 2 nhân. 0 = bỏ qua |
| `ms`, `depth` | 15, 5 | Thời gian/độ sâu mỗi nước khi tự chơi (nhanh = nhiều dữ liệu) |
| `games_file` | rỗng | Đường dẫn tệp ván cờ **theo định dạng Book Tool** trong repo, ví dụ `nnue/van.txt` |
| `van_ms`, `van_depth` | 30, 6 | Cấu hình gán nhãn cho ván cờ |
| `hidden` | 256 | 256 (tối đa 256, chia hết cho 8; xem mục 8); bị bỏ qua nếu có `init_net` |
| `epochs` | 20 | Dữ liệu nhiều thì 15–25 là đủ |
| `lambda` | 1.0 | 1.0 = nhãn là điểm tìm kiếm; 0.0 = nhãn là kết quả ván. Tự chơi nên để 1.0; ván người chơi có kết quả tin cậy thì thử 0.7 |
| `mode` | 0 | 0 = tuyệt đối (thay HCE), 1 = phần dư |
| `init_net` | rỗng | Tệp `.bin` trong repo để huấn luyện **tiếp** (giữ H/kiểu của mạng đó) |
| `gen_with_net` | 0 | 1 = sinh dữ liệu bằng chính `init_net` (vòng 2, nên làm sau khi đã có mạng đầu) |
| `extra_data` | rỗng | Tệp `.knd` đã có trong repo (cách nhau dấu cách) |
| `compare_net` | `nnue/net/net_256_v0.bin` (mạng kèm theo) | Mạng cũ để đấu với mạng mới (rỗng = bỏ qua) |
| `vgames`, `vms` | 80, 100 | Số ván mỗi trận thử (vs HCE và vs `compare_net`); 0 = bỏ qua |

**Kết quả** (artifact `nnue-ket-qua`): `nnue_net.inc`, `net.bin`, `train.log`, `check.log`, `match.txt` ("NNUE moi vs HCE") và `match_cu.txt` ("NNUE moi vs mang cu"), cùng hiện ở Summary. Artifact `nnue-du-lieu-knd` giữ dữ liệu 7 ngày.

**Đưa mạng mới vào app:**
1. Chỉ dùng nếu điểm trong `match.txt` và `match_cu.txt` đều > 55% và `check.log` ghi "lệch tối đa 0".
2. Upload `nnue_net.inc` vào **gốc repo** (đè file cũ) → `build-so` tự chạy → tải `.so` mới → thay trong app.
3. Nên giữ `net.bin` ở `nnue/net/` để dùng làm `init_net` hoặc trong `nnue-match`.

### Dùng ván cờ của bạn (định dạng Book Tool)
Trainer đọc ván **đúng như Book Tool** (`nnue/gamefmt.h` là bản C++ của `CT.playGame/parseMoves`, đã đối chiếu với JS từng nước):
- Ván cách nhau bằng dòng chỉ có `...` (hoặc `…`).
- Ký hiệu nước đi chấp nhận: Việt (`Xe 2 tiến 1`, `Pháo 2 bình 5`, `Xe trước tiến 1`), gọn (`X2.4`, `P8-5`, `Tg.1`, thêm `+` nếu chiếu), tọa độ (`H2-E2`), đại số (`Pc5`, `Nhg8`), WXF (`C2.5 h2+3`), tiếng Trung (`炮二平五`, `前炮平四`); có số thứ tự `1.` thì cũng được.
- `Đen đi trước` ở đầu ván để đổi bên đi trước (mặc định Đỏ).
- Kết quả: `Đỏ thắng`, `Đen thắng`, `1-0`, `0-1`, `1/2-1/2`, `紅方勝`, `黑方勝`, `和棋`. Không ghi kết quả → chỉ dùng điểm tìm kiếm (nên để `lambda=1.0`).
- Ván lỗi giữa chừng: lấy phần nước đọc được; log in số ván đúng/lỗi.
- Cách dùng: upload ví dụ `nnue/van.txt` lên repo, điền `games_file=nnue/van.txt`. Dữ liệu tự chơi và dữ liệu ván được gộp khi huấn luyện.
- Chạy tay: `build/gen_data games van.txt 30 6 data/van.knd`.
- Kiểm tra bộ đọc: `sh nnue/test_gamefmt.sh Book_Tool.html` (cần `node`; có `Book_Tool.html` trong repo thì workflow tự chạy).

## 6. Đấu thử 2 mạng
Actions → **NNUE - tran thu 2 mang**: `net_a`, `net_b` (`-` = HCE thuần), `mix_a/mix_b`, số ván, ms. Kết quả ghi vào Summary (điểm % và Elo ước lượng). Dưới 200 ván sai số rất lớn: chỉ tin chênh lệch rõ.
Thử trộn: đặt `mix_a=70` để xem trộn 70% mạng + 30% HCE có hơn 100% không.

## 7. Chạy tại máy (Linux/Termux, cần g++)
```
g++ -O3 -ffp-contract=off -fno-fast-math -std=c++17 -pthread nnue/gen_data.cpp engine.cpp -o build/gen_data
g++ -O3 -march=native -std=c++17 -pthread nnue/train.cpp -o build/train
build/gen_data selfplay <so_van> <ms> <do_sau> <seed> data/a.knd 8      # nhớ ĐỦ 7 đối số; seed khác nhau cho mỗi tiến trình
build/train net.bin -epochs 40 -lambda 1.0 -threads 2 -inc nnue_net.inc data/*.knd
g++ -O2 -std=c++17 -pthread -DKAMI_NN_VERIFY -DKAMI_TT_BITS=20 nnue/check_net.cpp engine.cpp -o build/check_net && build/check_net net.bin data/a.knd
sh nnue/build_nngame.sh && build/nngame 40 100 1 net.bin 100 - 100     # RES thắng hòa thua (góc nhìn A)
```
Tuỳ chọn `train`: `-H 8..256 (mặc định 256) -nb 8 -epochs -lr -lambda -mode 0|1 -batch -threads -K -init net.bin -inc tệp.inc -mix 100 -on 1 -seed`.
Biến môi trường `KAMI_NET=net.bin KAMI_MIX=100` cho `gen_data` = sinh dữ liệu bằng NNUE.

## 8. Cỡ mạng: H=256 (gấp đôi bản 128 cũ)
- Gói chỉ dùng **H=256**: mạng kèm theo `nnue/net/net_256_v0.bin` (~654 KB) chính là mạng nhúng trong `nnue_net.inc`. Không còn mạng 128.
- Mạng 256 kèm theo mới học trên ~1,2 triệu vị trí tự chơi nên là **điểm khởi đầu**; muốn mạnh thêm thì cần nhiều dữ liệu hơn (mục 8b), không cần đổi cỡ.
- Lớp ra cộng theo khối int32 rồi int64 (`nnRed` trong `engine.cpp`): với H=256 cộng thẳng int32 có thể tràn trong trường hợp xấu nhất, nên đừng đưa về vòng cộng đơn giản.
- Dữ liệu `.knd` giữ lại dùng cho mọi lần huấn luyện. Giữ dữ liệu: tải artifact `nnue-du-lieu-knd` (chỉ lưu 7 ngày) rồi commit vào repo/Release; lần sau nạp lại bằng `extra_data`.
- Đổi `.bin` thành `nnue_net.inc` ngoài workflow: `python3 nnue/bin2inc.py net.bin nnue_net.inc`.
- Giới hạn: H chia hết cho 8, tối đa 256.

## 8b. Công thức chạy (làm lần lượt)
**Vòng 1 – từ đầu, H=256**  (Actions → *NNUE - sinh du lieu va huan luyen*):
`minutes=210`, `ms=15`, `depth=5`, `hidden=256`, `epochs=20`, `lambda=1.0`, `mode=0`, `init_net` để trống, `compare_net=nnue/net/net_256_v0.bin`, `vgames=80`, `vms=100`.
- Tổng thời gian ước tính ~4–4,5 giờ (gồm sinh dữ liệu 3,5 giờ, huấn luyện, trận thử); giới hạn job là 350 phút nên **đừng đặt `minutes` quá 230**. Repo riêng tư chỉ có 2 nhân → dữ liệu ít hơn một nửa.
- Xong: đọc Summary (2 dòng: *vs HCE* và *vs mạng cũ*) + `check.log` phải ghi "lệch tối đa 0".
- Nếu *vs mạng cũ* > 55%: lưu `net.bin` thành `nnue/net/net_256_v1.bin` , upload `nnue_net.inc` vào gốc repo → `build-so` build lại `.so`. Nếu không: giữ mạng hiện tại, chạy thêm vòng nữa với `extra_data` là dữ liệu vòng 1.

**Vòng 2 – dữ liệu do chính mạng sinh ra:** `init_net=nnue/net/net_256_v1.bin`, `gen_with_net=1`, `lambda=1.0`, `epochs=12`, `compare_net=nnue/net/net_256_v1.bin`, `extra_data` = dữ liệu vòng 1 (nếu đã đưa vào repo). Lặp lại nếu vẫn thắng.

**Thêm ván người chơi:** thêm `games_file=nnue/van.txt` (định dạng Book Tool, mục 5). Ván có ghi kết quả có thể thử `lambda=0.7`.

## 9. Lưu ý quan trọng
- **Tune HCE (`tune.yml`, `validate.yml`, `match.yml`) luôn chạy bản KHÔNG có NNUE** (biên dịch với `KAMI_TUNE` thì không tự bật mạng). Khi NNUE bật ở chế độ tuyệt đối, trọng số tune chỉ còn tác dụng khi bạn đặt `mix < 100` hoặc tắt NNUE.
- `build-so` bỏ bước "so khớp với bản gốc JS" khi có `tuned_params.h` hoặc `nnue_net.inc` (điểm số khác là đúng).
- Giới hạn nạp mạng qua `nnueLoad`: 8 MB. Mạng H=256 ≈ 654 KB.
- Toàn bộ kiểm thử đã chạy trên x86-64. **Chưa chạy trên Android thật**: nên thử `nnueInfo()` và vài ván trên máy trước khi phát hành. Số nút/giây trên điện thoại sẽ khác.
- Kết quả đấu thử (mạng kèm theo vs HCE v23, 1 luồng): 40 ms 46-13-21; 150 ms 25-4-3. Mẫu nhỏ.

## 10. Lỗi thường gặp
| Triệu chứng | Nguyên nhân / cách xử |
|---|---|
| `build-so` báo "So ham JNI ... can 24" | `jni_bridge.cpp` cũ còn ở repo; upload lại file v24 |
| Biên dịch: `nnue.h: No such file` | Thiếu `nnue.h` ở gốc repo |
| `nnueInfo()` = ".so cu" | App chưa thay `.so` mới / sai ABI |
| `nnueLoad` trả `false` | Tệp không phải KNN1, hoặc H/QA/QB không khớp (phải do `train.cpp` v24 sinh) |
| `train`: "qua it du lieu" | Dưới 1000 vị trí: tăng `minutes` |
| Tự chơi ra tệp tên lạ (`8`) | Thiếu đối số `seed` khi chạy tay `gen_data selfplay` |
| Mạng mới yếu hơn HCE | Ít dữ liệu hoặc quá nhiều epoch; tăng `minutes`, thử `mode=1`, hoặc `nnueSet(1, 50)` để trộn |

## 11. Thông báo NNUE trong "Cấu hình máy"
Các file trong thư mục `app/` (MAINACTIVITY v22g, TACH_BOOK v22g, ct_menu v22c) thêm dòng dưới RAM:
`Engine .so: v24` + `NNUE: ĐANG DÙNG - H=256 ...` (hoặc: đã nạp nhưng TẮT / KHÔNG - .so cũ / KHÔNG - .so không kèm mạng / chưa đọc được).
Cần cập nhật cả MAINACTIVITY và TACH_BOOK (cả hai đều định nghĩa KamiNative).
