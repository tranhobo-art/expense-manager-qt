#include "pages/history/HistoryTab.h"

#include "core/ExpenseStore.h"
#include "core/FormatUtils.h"

#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <utility>

namespace {

QFrame* createOwnerBanner(const QString& text, QWidget* parent) {
    auto* bannerFrame = new QFrame(parent);
    bannerFrame->setObjectName(QStringLiteral("ownerBanner"));
    bannerFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto* layout = new QHBoxLayout(bannerFrame);
    layout->setContentsMargins(10, 6, 10, 6);

    auto* label = new QLabel(text, bannerFrame);
    label->setObjectName(QStringLiteral("ownerText"));
    label->setWordWrap(true);
    layout->addWidget(label);
    return bannerFrame;
}

QFrame* createPlaceholderFrame(const QString& title, QLabel** outDescLabel, int minHeight, QWidget* parent) {
    auto* frame = new QFrame(parent);
    frame->setObjectName(QStringLiteral("placeholderBox"));
    frame->setMinimumHeight(minHeight);
    frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);

    auto* layout = new QVBoxLayout(frame);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(4);

    auto* titleLabel = new QLabel(title, frame);
    titleLabel->setObjectName(QStringLiteral("placeholderTitle"));
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setWordWrap(true);

    auto* descLabel = new QLabel(frame);
    descLabel->setObjectName(QStringLiteral("placeholderDesc"));
    descLabel->setAlignment(Qt::AlignCenter);
    descLabel->setWordWrap(true);

    layout->addStretch(1);
    layout->addWidget(titleLabel);
    layout->addWidget(descLabel);
    layout->addStretch(1);

    if (outDescLabel) {
        *outDescLabel = descLabel;
    }
    return frame;
}

} // namespace

HistoryTab::HistoryTab(ExpenseStore* store, QWidget* parent)
    : BaseTabPage(store, parent) {
    setupUi();
    setupConnections();
    refreshData();
}

void HistoryTab::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN);
    mainLayout->setSpacing(DEFAULT_SPACING);

    mainLayout->addWidget(createOwnerBanner(
        QStringLiteral("Thành viên 3  |  Thư mục: src/pages/history/  |  Nhánh Git: feature/03-history  |  Phụ trách trọn gói CRUD && Lọc"),
        this));

    // Toolbar CRUD + filter placeholder
    auto* toolbarGroup = new QGroupBox(QStringLiteral("Thanh thao tác CRUD && Bộ lọc tra cứu"), this);
    auto* toolbarLayout = new QVBoxLayout(toolbarGroup);
    toolbarLayout->setSpacing(8);

    auto* crudRow = new QHBoxLayout();
    crudRow->setSpacing(8);
    m_addExpenseButton = new QPushButton(QStringLiteral("+ Thêm khoản chi"), toolbarGroup);
    m_editExpenseButton = new QPushButton(QStringLiteral("Sửa khoản đã chọn"), toolbarGroup);
    m_deleteExpenseButton = new QPushButton(QStringLiteral("Xóa khoản đã chọn"), toolbarGroup);

    auto* crudHintLabel = new QLabel(
        QStringLiteral("Nút [+ Thêm chi tiêu] trên Header gọi trực tiếp HistoryTab::openAddExpenseForm()."),
        toolbarGroup);
    crudHintLabel->setWordWrap(true);

    crudRow->addWidget(m_addExpenseButton);
    crudRow->addWidget(m_editExpenseButton);
    crudRow->addWidget(m_deleteExpenseButton);
    crudRow->addWidget(crudHintLabel, 1);

    QLabel* filterDescLabel = nullptr;
    toolbarLayout->addLayout(crudRow);
    toolbarLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 3] Thanh tìm kiếm & bộ lọc"),
        &filterDescLabel,
        68,
        toolbarGroup));
    filterDescLabel->setText(QStringLiteral(
        "Ô tìm ghi chú (QLineEdit)  |  Lọc Danh mục (QComboBox)  |  Từ ngày – Đến ngày (QDateEdit)  |  Sắp xếp Ngày / Số tiền"));
    mainLayout->addWidget(toolbarGroup);

    // Transaction table placeholder
    auto* tableGroup = new QGroupBox(QStringLiteral("Danh sách toàn bộ khoản chi"), this);
    auto* tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 3] Bảng chính QTableWidget — Lịch sử giao dịch"),
        &m_tablePlaceholderLabel,
        260,
        tableGroup));
    mainLayout->addWidget(tableGroup, 1);

    // Footer summary
    auto* summaryGroup = new QGroupBox(QStringLiteral("Tổng hợp theo bộ lọc"), this);
    auto* summaryLayout = new QHBoxLayout(summaryGroup);
    m_summaryFooterLabel = new QLabel(summaryGroup);
    m_summaryFooterLabel->setWordWrap(true);
    summaryLayout->addWidget(m_summaryFooterLabel);
    mainLayout->addWidget(summaryGroup);
}

void HistoryTab::setupConnections() {
    connect(m_addExpenseButton, &QPushButton::clicked, this, &HistoryTab::onAddButtonClicked);
    connect(m_editExpenseButton, &QPushButton::clicked, this, &HistoryTab::onEditButtonClicked);
    connect(m_deleteExpenseButton, &QPushButton::clicked, this, &HistoryTab::onDeleteButtonClicked);
}

void HistoryTab::openAddExpenseForm() {
    // TODO (Thành viên 3): Thay QMessageBox này bằng QDialog nhập khoản chi mới và gọi m_store->addExpense(...).
    QMessageBox::information(
        this,
        QStringLiteral("Khung mẫu — Thêm khoản chi"),
        QStringLiteral("Hàm HistoryTab::openAddExpenseForm() đã kết nối thành công!\n\n"
                       "Thành viên 3 sẽ thay thông báo này bằng hộp thoại QDialog nhập "
                       "(Ngày, Danh mục, Số tiền > 0, Ghi chú) và gọi m_store->addExpense(...)."));
}

void HistoryTab::onAddButtonClicked() {
    openAddExpenseForm();
}

void HistoryTab::onEditButtonClicked() {
    // TODO (Thành viên 3): Lấy ID dòng đang chọn trên QTableWidget, mở QDialog sửa và gọi m_store->updateExpense(...).
    QMessageBox::information(
        this,
        QStringLiteral("Khung mẫu — Sửa khoản chi"),
        QStringLiteral("Thành viên 3 sẽ triển khai sửa dòng đã chọn bằng m_store->updateExpense(...)."));
}

void HistoryTab::onDeleteButtonClicked() {
    // TODO (Thành viên 3): Hỏi xác nhận QMessageBox::question trước khi gọi m_store->removeExpense(id).
    QMessageBox::information(
        this,
        QStringLiteral("Khung mẫu — Xóa khoản chi"),
        QStringLiteral("Thành viên 3 sẽ triển khai xác nhận và xóa dòng đã chọn bằng m_store->removeExpense(...)."));
}

void HistoryTab::refreshData() {
    if (!m_store) {
        return;
    }

    const QVector<Expense> allExpenses = m_store->getAllExpenses();
    const QString currency = m_store->getSettings().getCurrency();
    double totalAmount = 0.0;
    for (const Expense& expense : std::as_const(allExpenses)) {
        totalAmount += expense.getAmount();
    }

    // TODO (Thành viên 3): Nạp dữ liệu đã lọc vào QTableWidget và tính tổng theo các dòng khớp bộ lọc.
    m_tablePlaceholderLabel->setText(QStringLiteral(
        "ExpenseStore đang lưu sẵn %1 giao dịch mẫu (4 tháng gần nhất).\n"
        "Các cột cần hiển thị: Mã ID | Ngày (dd/MM/yyyy) | Danh mục | Số tiền | Ghi chú.")
        .arg(allExpenses.size()));

    m_summaryFooterLabel->setText(QStringLiteral(
        "Tổng số giao dịch hiện có: %1  |  Tổng số tiền: %2")
        .arg(allExpenses.size())
        .arg(FormatUtils::formatCurrency(totalAmount, currency)));
}
