// Book khai cuoc tinh (ct_book1..4.js) giai ma va tra cuu trong C++ (thay phan giai ma JS cham, ton RAM).
// Dinh dang du lieu: giong het JS trong ct_book1.js (ham dec/bkGet). Khong phu thuoc engine.cpp.
#pragma once
#include <string>
namespace kbook {
bool load(int part, const char* data, size_t len);   // part 1..4 (phai nap theo thu tu 1,2,3,4). true = giai ma xong
bool ready();                                         // du 4 phan
void reset();
// khoa = noi cac ma nuoc 3 ky tu (giong JS bkKey). true neu co nut; out = "ma:trongso,ma:trongso" (co the rong)
bool get(const char* key, size_t len, std::string& out);
size_t nodeCount();
}
