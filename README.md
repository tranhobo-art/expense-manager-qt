# expense-manager-qt — Ứng dụng Quản lý Chi tiêu Cá nhân (C++17 / Qt6)

![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)
![Qt6](https://img.shields.io/badge/Qt-6%20Widgets%20%26%20Charts-41CD52.svg)
![CMake](https://img.shields.io/badge/Build-CMake%20%2B%20Ninja-064F8C.svg)
![Team](https://img.shields.io/badge/Team-5%20Thành%20viên-orange.svg)
[![Build & Smoke Test](https://github.com/tranhobo-art/expense-manager-qt/actions/workflows/build.yml/badge.svg)](https://github.com/tranhobo-art/expense-manager-qt/actions/workflows/build.yml)

Dự án ứng dụng Desktop quản lý chi tiêu cá nhân và ngân sách hàng tháng, được thiết kế theo kiến trúc **Plug-and-Play** dành cho **nhóm 5 thành viên**: mỗi người phụ trách độc lập **1 tab giao diện** trong thư mục riêng, đồng bộ dữ liệu thời gian thực qua lớp OOP trung tâm **`ExpenseStore`** (lưu trữ JSON cục bộ, tự tạo dữ liệu mẫu 4 tháng ngay lần đầu chạy).

> **Giao diện 100% code C++ thuần** (không dùng file XML `.ui` kéo thả) để tránh xung đột khi ghép nhánh trên GitHub.

---

## 1. Sơ đồ Kiến trúc & Đồng bộ Dữ liệu

```mermaid
flowchart TD
    MW["MainWindow (QMainWindow)<br/>Header [+ Thêm chi tiêu] + QTabWidget"]
    MW --> T1["1. OverviewTab<br/>(src/pages/overview/)"]
    MW --> T2["2. CategoryStatsTab<br/>(src/pages/category_stats/)"]
    MW --> T3["3. HistoryTab<br/>(src/pages/history/)<br/>openAddExpenseForm()"]
    MW --> T4["4. MonthCompareTab<br/>(src/pages/month_compare/)"]
    MW --> T5["5. ProfileSettingsTab<br/>(src/pages/profile_settings/)"]

    T1 & T2 & T3 & T4 & T5 <-->|"dataChanged() / refreshData()"| Store["ExpenseStore (src/core/)<br/>QVector&lt;Expense&gt;, QVector&lt;Category&gt;, AppSettings"]
    Store <--> JSON["data/expenses_data.json<br/>(Auto Seed 4 tháng)"]
    Fmt["FormatUtils (src/core/)"] -.-> T1 & T2 & T3 & T4 & T5
```

---

## 2. Bảng Phân công 5 Thành viên

| Tab | Lớp (Class) | Thư mục độc quyền | Nhánh Git | Nhiệm vụ chính | Thành viên |
| --- | --- | --- | --- | --- | --- |
| **1. Tổng quan** | `OverviewTab` | `src/pages/overview/` | `feature/01-overview` | Chọn tháng, 3 thẻ tóm tắt, thanh tiến độ ngân sách & cảnh báo `%`, biểu đồ chi tiêu theo ngày, bảng 5 giao dịch gần nhất | Thành viên 1 |
| **2. Thống kê mục chi** | `CategoryStatsTab` | `src/pages/category_stats/` | `feature/02-category-stats` | Lọc theo tháng/cả năm, biểu đồ tròn `QPieSeries` theo màu danh mục, bảng xếp hạng giảm dần | Thành viên 2 |
| **3. Lịch sử chi tiêu** | `HistoryTab` | `src/pages/history/` | `feature/03-history` | **Trọn gói CRUD** (Thêm/Sửa/Xóa + `openAddExpenseForm()`), validate dữ liệu, tìm kiếm ghi chú, lọc danh mục & khoảng ngày, sắp xếp | Thành viên 3 |
| **4. So sánh tháng** | `MonthCompareTab` | `src/pages/month_compare/` | `feature/04-month-compare` | Đối chiếu Tháng A vs Tháng B (hoặc xu hướng 6 tháng), biểu đồ cột ghép `QBarSeries`, bảng chênh lệch & `%` (tránh chia 0), mục tăng/tiết kiệm nhất | Thành viên 4 |
| **5. Cá nhân & cài đặt** | `ProfileSettingsTab` | `src/pages/profile_settings/` | `feature/05-profile-settings` | Form hồ sơ cá nhân, ngân sách tháng, ngưỡng cảnh báo `%`, tiền tệ (`VND`/`USD`), thêm/xóa danh mục tùy chỉnh, xuất/nhập JSON & reset dữ liệu mẫu | Thành viên 5 |

> **Lưu ý:** Toàn bộ thao tác Thêm/Sửa/Xóa khoản chi tập trung tại **Tab 3 (`HistoryTab`)**. Nút **`+ Thêm chi tiêu`** trên Header chung tự động chuyển sang Tab 3 và gọi `HistoryTab::openAddExpenseForm()`.

---

## 3. Cây Thư mục Dự án

```text
expense-manager-qt/
├── .github/workflows/build.yml        # GitHub Actions tự động build & smoke-test mọi PR
├── .gitignore                         # Loại trừ build/, *.exe, .vscode/, data/expenses_data.json
├── CMakeLists.txt                     # Cấu hình C++17 + Qt6 (Core, Gui, Widgets, Charts)
├── README.md                          # Trang kế hoạch & hướng dẫn chính trên GitHub
└── src/
    ├── main.cpp                       # Điểm khởi chạy QApplication, nạp ExpenseStore & MainWindow
    ├── app/
    │   ├── MainWindow.h / .cpp        # [Nhóm trưởng] Header + QTabWidget 5 tab + nút + Thêm chi tiêu
    ├── core/                          # [Nhóm trưởng] Lớp dữ liệu OOP & tiện ích dùng chung
    │   ├── Models.h                   # Expense, Category, UserProfile, AppSettings
    │   ├── BaseTabPage.h              # Lớp cha trừu tượng cho 5 tab (refreshData() = 0)
    │   ├── ExpenseStore.h / .cpp      # Kho dữ liệu trung tâm, đọc/ghi JSON, emit dataChanged()
    │   └── FormatUtils.h / .cpp       # Định dạng tiền tệ (VNĐ/USD) và ngày tháng (dd/MM/yyyy)
    └── pages/                         # 5 thư mục ĐỘC LẬP — mỗi bạn CHỈ sửa thư mục của mình
        ├── overview/                  # Thành viên 1: OverviewTab.h / .cpp
        ├── category_stats/            # Thành viên 2: CategoryStatsTab.h / .cpp
        ├── history/                   # Thành viên 3: HistoryTab.h / .cpp
        ├── month_compare/             # Thành viên 4: MonthCompareTab.h / .cpp
        └── profile_settings/          # Thành viên 5: ProfileSettingsTab.h / .cpp
```

---

## 4. Hướng dẫn Cài đặt & Chạy trên Máy (MSYS2 UCRT64)

Mỗi thành viên mở **MSYS2 UCRT64** trên Windows và chạy:

```bash
# Bước 1: Cài thư viện biểu đồ Qt6 Charts (chỉ chạy 1 lần trên mỗi máy)
pacman -S --needed mingw-w64-ucrt-x86_64-qt6-charts

# Bước 2: Tải dự án về máy và biên dịch thử
git clone https://github.com/tranhobo-art/expense-manager-qt.git
cd expense-manager-qt
cmake -S . -B build -G Ninja
cmake --build build

# Bước 3: Chạy ứng dụng (tự tạo data/expenses_data.json với 4 tháng dữ liệu mẫu)
./build/ExpenseManager.exe
```

Kiểm tra nhanh không cần mở cửa sổ (giống GitHub Actions CI):

```bash
QT_QPA_PLATFORM=offscreen ./build/ExpenseManager.exe --smoke-test
```

---

## 5. Hợp đồng Dữ liệu OOP Dùng chung (`src/core/`)

Tất cả 5 tab **bắt buộc** đọc/ghi dữ liệu thông qua `m_store` (`ExpenseStore*`) kế thừa từ `BaseTabPage`, không tự mở file JSON riêng.

### Các phương thức chính của `ExpenseStore`

```cpp
// Đọc dữ liệu (Read-only)
QVector<Expense> getAllExpenses() const;
QVector<Expense> getExpensesByMonth(int year, int month) const;
QVector<Category> getCategories() const;
double getTotalSpentForMonth(int year, int month) const;
QMap<QString, double> getCategoryTotalsForMonth(int year, int month) const;
const AppSettings& getSettings() const;
Category findCategoryById(const QString& categoryId) const;
QString getCategoryName(const QString& categoryId) const;

// Ghi dữ liệu (tự động lưu JSON & emit dataChanged())
bool addExpense(const Expense& expense);
bool updateExpense(const Expense& expense);
bool removeExpense(const QString& expenseId);
bool addCategory(const Category& category);
bool removeCategory(const QString& categoryId); // chặn xóa danh mục mặc định / đang dùng
void updateSettings(const AppSettings& settings);

// Sao lưu & dữ liệu mẫu (dùng cho Tab 5)
bool exportToJsonFile(const QString& filePath) const;
bool importFromJsonFile(const QString& filePath);
void resetToSeedData();
```

### Tiện ích định dạng (`FormatUtils`)

- `FormatUtils::formatCurrency(amount, currency)` → `"1.250.000 VNĐ"` hoặc `"$50.00"`
- `FormatUtils::formatDate(date)` → `"22/12/2026"`
- `FormatUtils::formatMonthYear(year, month)` → `"Tháng 12/2026"`

### 8 Danh mục Chi tiêu Mặc định

| ID | Tên hiển thị | Màu HEX | ID | Tên hiển thị | Màu HEX |
| --- | --- | --- | --- | --- | --- |
| `food` | Ăn uống | `#EF4444` | `entertainment` | Giải trí | `#EC4899` |
| `transport` | Di chuyển | `#F59E0B` | `education` | Học tập | `#10B981` |
| `shopping` | Mua sắm | `#8B5CF6` | `health` | Sức khỏe | `#14B8A6` |
| `bills` | Hóa đơn & Tiện ích | `#3B82F6` | `other` | Khác | `#64748B` |

---

## 6. Quy tắc Đặt tên & Thống nhất Code

- **Class & tên file `.h/.cpp`:** `PascalCase` (VD: `CategoryStatsTab.h`).
- **Thư mục con:** `snake_case` (VD: `category_stats/`).
- **Hàm / Slot / Biến cục bộ:** `camelCase` (VD: `setupUi()`, `setupConnections()`, `refreshData()`, `monthlyTotal`).
- **Biến thành viên class:** tiền tố `m_` + `camelCase` + hậu tố widget (`...Label`, `...Button`, `...Edit`, `...SpinBox`, `...DateEdit`, `...Combo`, `...Table`, `...ProgressBar`, `...ChartView`, `...Group`).
- **Hằng số:** `UPPER_SNAKE_CASE` (VD: `DEFAULT_MARGIN = 16`, `DEFAULT_SPACING = 12`).
- **Chuẩn C++17 & Qt6:**
  - `#pragma once`, mã hóa **UTF-8**, thụt lề **4 spaces**, biên dịch sạch `-Wall -Wextra`.
  - Dùng `connect(sender, &Sender::sig, this, &MyTab::slot)` (cấm macro `SIGNAL/SLOT` cũ).
  - Không hardcode `setGeometry()`; dùng `QLayout` với lề `16` và khoảng cách `12`.
  - Trên Qt6 Charts **không** viết `using namespace QtCharts;`.
  - Viết dấu `&` thành `&&` trong tiêu đề `QGroupBox` và nhãn `QPushButton` để tránh mất ký tự.

---

## 7. Quy trình 5 Bước Đẩy Code lên GitHub (Chống Xung Đột)

1. **Cập nhật & tạo nhánh riêng:**
   ```bash
   git checkout main
   git pull origin main
   git checkout -b feature/0X-ten-muc
   ```
2. **Code & build thử:** Chỉ sửa file trong `src/pages/<muc_cua_minh>/`, sau đó chạy `cmake --build build` đảm bảo không lỗi/warning.
3. **Commit đúng chuẩn:**
   ```bash
   git add src/pages/<muc_cua_minh>/
   git commit -m "feat(<muc>): mo ta ngan gon tinh nang"
   ```
   Tiền tố commit: `feat(<muc>):`, `fix(<muc>):`, `refactor(<muc>):`, `docs:`.
4. **Cập nhật `main` & đẩy nhánh:**
   ```bash
   git pull origin main --rebase
   git push -u origin feature/0X-ten-muc
   ```
5. **Tạo Pull Request (PR):** Mở PR trên GitHub → chờ dấu tích xanh **GitHub Actions CI** → Nhóm trưởng review và bấm **Merge** vào `main`.

### Checklist tự kiểm tra trước khi tạo PR

- [ ] `git status` chỉ có file trong thư mục tab của mình (không dính `build/`, `*.exe`, `.vscode/`, `data/expenses_data.json`).
- [ ] `cmake --build build` pass 100%, không cảnh báo `-Wall -Wextra`.
- [ ] Đặt tên đúng chuẩn `PascalCase` / `camelCase` / `m_` / hậu tố Widget / `UPPER_SNAKE_CASE`.
- [ ] Đủ 3 hàm `setupUi()`, `setupConnections()`, `refreshData() override`; lề `16px`, khoảng cách `12px`.
- [ ] Tab tự đồng bộ khi dữ liệu hoặc cài đặt thay đổi (`dataChanged()`).
- [ ] Dùng `connect()` kiểu con trỏ hàm và `FormatUtils` cho tiền tệ/ngày tháng.
- [ ] File lưu UTF-8, tiếng Việt có dấu hiển thị chuẩn, co giãn cửa sổ không vỡ bố cục.
- [ ] Đã kiểm tra trường hợp rỗng (tháng chưa có giao dịch) và tránh chia cho 0.
