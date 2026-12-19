# So sánh ngữ nghĩa phần dịch C++17 sang C# (Mục 6.2)

Phần dịch gồm 4 lớp: `Book` (lớp trừu tượng) và `Textbook` (lớp con cụ thể) do TV3 phụ trách; `IClock` (interface) và `Shift` (Value Object) do TV5 phụ trách.

| Khía cạnh | C++17 | C# | Hệ quả khi dịch | Người viết |
| :--- | :--- | :--- | :--- | :--- |
| Kế thừa & interface | | | | TV3 |
| Sở hữu & vòng đời (unique_ptr / GC) | | | | TV3 |
| Gọi hàm ảo trong constructor | | | | TV3 |
| const vs get-only property | | | | TV3 |
| virtual / override / sealed | | | | TV3 |
| Interface thuần (IClock) | | | | TV5 |
| Value Equality vs Reference Equality (Shift) | | | | TV5 |
