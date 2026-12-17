# So sánh ngữ nghĩa phần dịch C++17 sang C# (Mục 6.2)

Phần dịch gồm 4 thành phần: `IClock` (interface), `Shift` (Value Object) do TV4 phụ trách, `Book` (lớp trừu tượng) và `Textbook` (lớp con cụ thể) do TV2 phụ trách.

| Khía cạnh | C++17 | C# | Hệ quả khi dịch | Người viết |
| :--- | :--- | :--- | :--- | :--- |
| Interface | | | | TV4 |
| Value Equality | | | | TV4 |
| Sở hữu & vòng đời (RAII / GC) | | | | TV2 |
| Gọi hàm ảo trong constructor | | | | TV2 |
| Const-correctness | | | | TV2 |
| virtual / override / sealed | | | | TV2 |
