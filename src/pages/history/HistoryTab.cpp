#include "pages/history/HistoryTab.h"

#include "core/ExpenseStore.h"
#include "core/FormatUtils.h"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPixmap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <algorithm>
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

QIcon createCategoryColorIcon(const QString& colorHex) {
    QPixmap pixmap(12, 12);
    pixmap.fill(Qt::transparent);

    QColor dotColor(colorHex);
    if (!dotColor.isValid()) {
        dotColor = QColor(QStringLiteral("#64748B"));
    }

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    painter.setBrush(dotColor);
    painter.drawEllipse(1, 1, 10, 10);

    return QIcon(pixmap);
}

class ExpenseFormDialog : public QDialog {
public:
    ExpenseFormDialog(ExpenseStore* store, const Expense* existingExpense, QWidget* parent = nullptr)
        : QDialog(parent),
          m_store(store),
          m_isEditMode(existingExpense != nullptr) {
        setWindowTitle(m_isEditMode
                           ? QStringLiteral("Chỉnh sửa khoản chi")
                           : QStringLiteral("Thêm khoản chi mới"));
        setModal(true);
        setMinimumWidth(440);

        const QString currency = m_store ? m_store->getSettings().getCurrency() : QStringLiteral("VND");
        const QString displayId = m_isEditMode
            ? existingExpense->getId()
            : (m_store ? m_store->generateNextExpenseId() : QStringLiteral("EXP-0001"));

        auto* mainLayout = new QVBoxLayout(this);
        mainLayout->setContentsMargins(16, 16, 16, 16);
        mainLayout->setSpacing(12);

        auto* formLayout = new QFormLayout();
        formLayout->setSpacing(10);

        auto* idValueLabel = new QLabel(displayId, this);
        QFont idFont = idValueLabel->font();
        idFont.setBold(true);
        idValueLabel->setFont(idFont);

        m_dateEdit = new QDateEdit(this);
        m_dateEdit->setCalendarPopup(true);
        m_dateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        m_dateEdit->setDate(m_isEditMode ? existingExpense->getDate() : QDate::currentDate());

        m_categoryCombo = new QComboBox(this);
        if (m_store) {
            const QVector<Category> categories = m_store->getCategories();
            for (const Category& category : std::as_const(categories)) {
                m_categoryCombo->addItem(
                    createCategoryColorIcon(category.getColorHex()),
                    category.getName(),
                    category.getId());
            }
        }
        if (m_isEditMode) {
            const int idx = m_categoryCombo->findData(existingExpense->getCategoryId());
            if (idx >= 0) {
                m_categoryCombo->setCurrentIndex(idx);
            }
        }

        m_amountSpinBox = new QDoubleSpinBox(this);
        m_amountSpinBox->setGroupSeparatorShown(true);
        if (currency == QStringLiteral("USD")) {
            m_amountSpinBox->setDecimals(2);
            m_amountSpinBox->setSingleStep(1.0);
            m_amountSpinBox->setPrefix(QStringLiteral("$"));
            m_amountSpinBox->setRange(0.0, 10000000.0);
        } else {
            m_amountSpinBox->setDecimals(0);
            m_amountSpinBox->setSingleStep(10000.0);
            m_amountSpinBox->setSuffix(QStringLiteral(" VNĐ"));
            m_amountSpinBox->setRange(0.0, 1000000000.0);
        }
        m_amountSpinBox->setValue(m_isEditMode ? existingExpense->getAmount() : 0.0);

        m_noteEdit = new QLineEdit(this);
        m_noteEdit->setPlaceholderText(QStringLiteral("Ví dụ: Cơm trưa, đổ xăng, mua sách..."));
        m_noteEdit->setMaxLength(200);
        if (m_isEditMode) {
            m_noteEdit->setText(existingExpense->getNote());
        }

        formLayout->addRow(QStringLiteral("Mã giao dịch:"), idValueLabel);
        formLayout->addRow(QStringLiteral("Ngày chi tiêu:"), m_dateEdit);
        formLayout->addRow(QStringLiteral("Danh mục:"), m_categoryCombo);
        formLayout->addRow(QStringLiteral("Số tiền:"), m_amountSpinBox);
        formLayout->addRow(QStringLiteral("Ghi chú:"), m_noteEdit);

        m_errorLabel = new QLabel(this);
        m_errorLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
        m_errorLabel->setWordWrap(true);
        m_errorLabel->hide();

        auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
        if (auto* saveButton = buttonBox->button(QDialogButtonBox::Save)) {
            saveButton->setText(QStringLiteral("Lưu"));
            saveButton->setDefault(true);
        }
        if (auto* cancelButton = buttonBox->button(QDialogButtonBox::Cancel)) {
            cancelButton->setText(QStringLiteral("Hủy"));
        }

        mainLayout->addLayout(formLayout);
        mainLayout->addWidget(m_errorLabel);
        mainLayout->addWidget(buttonBox);

        m_resultExpense.setId(displayId);

        connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(buttonBox, &QDialogButtonBox::accepted, this, [this]() {
            onSaveClicked();
        });

        m_amountSpinBox->setFocus();
    }

    Expense getExpense() const {
        return m_resultExpense;
    }

private:
    void showValidationError(const QString& message, QWidget* focusWidget) {
        m_errorLabel->setText(message);
        m_errorLabel->show();
        if (focusWidget) {
            focusWidget->setFocus();
        }
    }

    void onSaveClicked() {
        const QDate date = m_dateEdit->date();
        const QString categoryId = m_categoryCombo->currentData().toString().trimmed();
        const double amount = m_amountSpinBox->value();
        const QString note = m_noteEdit->text().trimmed();

        if (!date.isValid()) {
            showValidationError(QStringLiteral("Vui lòng chọn ngày chi tiêu hợp lệ."), m_dateEdit);
            return;
        }
        if (categoryId.isEmpty()) {
            showValidationError(QStringLiteral("Vui lòng chọn danh mục chi tiêu."), m_categoryCombo);
            return;
        }
        if (amount <= 0.0) {
            showValidationError(QStringLiteral("Số tiền phải lớn hơn 0."), m_amountSpinBox);
            return;
        }

        m_errorLabel->hide();
        m_resultExpense.setDate(date);
        m_resultExpense.setCategoryId(categoryId);
        m_resultExpense.setAmount(amount);
        m_resultExpense.setNote(note);
        accept();
    }

    ExpenseStore* m_store = nullptr;
    bool m_isEditMode = false;
    Expense m_resultExpense;

    QDateEdit* m_dateEdit = nullptr;
    QComboBox* m_categoryCombo = nullptr;
    QDoubleSpinBox* m_amountSpinBox = nullptr;
    QLineEdit* m_noteEdit = nullptr;
    QLabel* m_errorLabel = nullptr;
};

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
        QStringLiteral("Thành viên 3  |  Thư mục: src/pages/history/  |  Nhánh Git: feature/03-history  |  CRUD & Bộ lọc Lịch sử chi tiêu"),
        this));

    // Toolbar CRUD + search/filter/sort
    auto* toolbarGroup = new QGroupBox(QStringLiteral("Thanh thao tác CRUD && Bộ lọc tra cứu"), this);
    auto* toolbarLayout = new QVBoxLayout(toolbarGroup);
    toolbarLayout->setContentsMargins(12, 10, 12, 10);
    toolbarLayout->setSpacing(8);

    // Row 1: CRUD actions + Reset filter
    auto* crudRow = new QHBoxLayout();
    crudRow->setSpacing(8);

    m_addExpenseButton = new QPushButton(QStringLiteral("+ Thêm khoản chi"), toolbarGroup);
    m_addExpenseButton->setMinimumHeight(32);

    m_editExpenseButton = new QPushButton(QStringLiteral("Sửa khoản đã chọn"), toolbarGroup);
    m_editExpenseButton->setMinimumHeight(32);

    m_deleteExpenseButton = new QPushButton(QStringLiteral("Xóa khoản đã chọn"), toolbarGroup);
    m_deleteExpenseButton->setMinimumHeight(32);

    m_resetFilterButton = new QPushButton(QStringLiteral("Đặt lại bộ lọc"), toolbarGroup);
    m_resetFilterButton->setMinimumHeight(32);

    crudRow->addWidget(m_addExpenseButton);
    crudRow->addWidget(m_editExpenseButton);
    crudRow->addWidget(m_deleteExpenseButton);
    crudRow->addStretch(1);
    crudRow->addWidget(m_resetFilterButton);

    // Row 2: Search + Category + Sort
    auto* filterRow = new QHBoxLayout();
    filterRow->setSpacing(8);

    m_searchNoteEdit = new QLineEdit(toolbarGroup);
    m_searchNoteEdit->setPlaceholderText(QStringLiteral("Tìm theo ghi chú hoặc mã ID..."));
    m_searchNoteEdit->setClearButtonEnabled(true);

    m_categoryFilterCombo = new QComboBox(toolbarGroup);
    m_categoryFilterCombo->setMinimumWidth(170);

    m_sortOrderCombo = new QComboBox(toolbarGroup);
    m_sortOrderCombo->addItem(QStringLiteral("Ngày mới nhất"), SortDateDesc);
    m_sortOrderCombo->addItem(QStringLiteral("Ngày cũ nhất"), SortDateAsc);
    m_sortOrderCombo->addItem(QStringLiteral("Số tiền cao → thấp"), SortAmountDesc);
    m_sortOrderCombo->addItem(QStringLiteral("Số tiền thấp → cao"), SortAmountAsc);

    filterRow->addWidget(new QLabel(QStringLiteral("Tìm kiếm:"), toolbarGroup));
    filterRow->addWidget(m_searchNoteEdit, 2);
    filterRow->addWidget(new QLabel(QStringLiteral("Danh mục:"), toolbarGroup));
    filterRow->addWidget(m_categoryFilterCombo);
    filterRow->addWidget(new QLabel(QStringLiteral("Sắp xếp:"), toolbarGroup));
    filterRow->addWidget(m_sortOrderCombo);

    // Row 3: Date range filter
    auto* dateRow = new QHBoxLayout();
    dateRow->setSpacing(8);

    const QDate today = QDate::currentDate();
    m_dateFilterCheckBox = new QCheckBox(QStringLiteral("Lọc theo khoảng ngày"), toolbarGroup);

    m_fromDateEdit = new QDateEdit(QDate(today.year(), today.month(), 1), toolbarGroup);
    m_fromDateEdit->setCalendarPopup(true);
    m_fromDateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_fromDateEdit->setEnabled(false);

    m_toDateEdit = new QDateEdit(today, toolbarGroup);
    m_toDateEdit->setCalendarPopup(true);
    m_toDateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
    m_toDateEdit->setEnabled(false);

    dateRow->addWidget(m_dateFilterCheckBox);
    dateRow->addWidget(new QLabel(QStringLiteral("Từ ngày:"), toolbarGroup));
    dateRow->addWidget(m_fromDateEdit);
    dateRow->addWidget(new QLabel(QStringLiteral("Đến ngày:"), toolbarGroup));
    dateRow->addWidget(m_toDateEdit);
    dateRow->addStretch(1);

    toolbarLayout->addLayout(crudRow);
    toolbarLayout->addLayout(filterRow);
    toolbarLayout->addLayout(dateRow);
    mainLayout->addWidget(toolbarGroup);

    // Transaction table + empty state
    auto* tableGroup = new QGroupBox(QStringLiteral("Danh sách khoản chi"), this);
    auto* tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(12, 10, 12, 10);
    tableLayout->setSpacing(6);

    m_expenseTable = new QTableWidget(0, ColCount, tableGroup);
    m_expenseTable->setHorizontalHeaderLabels({
        QStringLiteral("Mã ID"),
        QStringLiteral("Ngày"),
        QStringLiteral("Danh mục"),
        QStringLiteral("Số tiền"),
        QStringLiteral("Ghi chú")
    });
    m_expenseTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_expenseTable->setSelectionMode(QAbstractItemView::SingleSelection);
    m_expenseTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_expenseTable->setAlternatingRowColors(true);
    m_expenseTable->verticalHeader()->hide();
    m_expenseTable->setWordWrap(false);

    auto* header = m_expenseTable->horizontalHeader();
    header->setSectionResizeMode(ColId, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ColDate, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ColCategory, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ColAmount, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(ColNote, QHeaderView::Stretch);
    header->setMinimumSectionSize(90);

    m_emptyStateLabel = new QLabel(tableGroup);
    m_emptyStateLabel->setAlignment(Qt::AlignCenter);
    m_emptyStateLabel->setWordWrap(true);
    m_emptyStateLabel->setMinimumHeight(180);
    m_emptyStateLabel->setStyleSheet(QStringLiteral("color: #64748b; font-size: 13px;"));
    m_emptyStateLabel->hide();

    tableLayout->addWidget(m_expenseTable, 1);
    tableLayout->addWidget(m_emptyStateLabel, 1);
    mainLayout->addWidget(tableGroup, 1);

    // Footer summary
    auto* summaryGroup = new QGroupBox(QStringLiteral("Tổng hợp theo bộ lọc"), this);
    auto* summaryLayout = new QHBoxLayout(summaryGroup);
    summaryLayout->setContentsMargins(12, 8, 12, 8);

    m_summaryFooterLabel = new QLabel(summaryGroup);
    m_summaryFooterLabel->setWordWrap(true);
    summaryLayout->addWidget(m_summaryFooterLabel);
    mainLayout->addWidget(summaryGroup);
}

void HistoryTab::setupConnections() {
    connect(m_addExpenseButton, &QPushButton::clicked, this, &HistoryTab::onAddButtonClicked);
    connect(m_editExpenseButton, &QPushButton::clicked, this, &HistoryTab::onEditButtonClicked);
    connect(m_deleteExpenseButton, &QPushButton::clicked, this, &HistoryTab::onDeleteButtonClicked);
    connect(m_resetFilterButton, &QPushButton::clicked, this, &HistoryTab::onResetFiltersClicked);

    connect(m_searchNoteEdit, &QLineEdit::textChanged, this, &HistoryTab::applyFiltersAndPopulateTable);
    connect(m_categoryFilterCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &HistoryTab::applyFiltersAndPopulateTable);
    connect(m_sortOrderCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &HistoryTab::applyFiltersAndPopulateTable);

    connect(m_dateFilterCheckBox, &QCheckBox::toggled, this, &HistoryTab::onDateFilterToggled);
    connect(m_fromDateEdit, &QDateEdit::dateChanged, this, &HistoryTab::onFromDateChanged);
    connect(m_toDateEdit, &QDateEdit::dateChanged, this, &HistoryTab::onToDateChanged);

    connect(m_expenseTable, &QTableWidget::itemSelectionChanged, this, &HistoryTab::updateActionButtonsState);
    connect(m_expenseTable, &QTableWidget::cellDoubleClicked, this, &HistoryTab::onTableDoubleClicked);
}

void HistoryTab::populateCategoryFilter() {
    if (!m_store || !m_categoryFilterCombo) {
        return;
    }

    const QString previousCategoryId = m_categoryFilterCombo->currentData().toString();
    const QSignalBlocker blocker(m_categoryFilterCombo);

    m_categoryFilterCombo->clear();
    m_categoryFilterCombo->addItem(QStringLiteral("Tất cả danh mục"), QString());

    const QVector<Category> categories = m_store->getCategories();
    for (const Category& category : std::as_const(categories)) {
        m_categoryFilterCombo->addItem(
            createCategoryColorIcon(category.getColorHex()),
            category.getName(),
            category.getId());
    }

    const int restoredIndex = m_categoryFilterCombo->findData(previousCategoryId);
    m_categoryFilterCombo->setCurrentIndex(restoredIndex >= 0 ? restoredIndex : 0);
}

void HistoryTab::applyFiltersAndPopulateTable() {
    if (!m_store || !m_expenseTable) {
        return;
    }

    const QVector<Expense> allExpenses = m_store->getAllExpenses();
    const QString currency = m_store->getSettings().getCurrency();
    const QString keyword = m_searchNoteEdit ? m_searchNoteEdit->text().trimmed() : QString();
    const QString selectedCategoryId = m_categoryFilterCombo ? m_categoryFilterCombo->currentData().toString() : QString();
    const bool useDateFilter = m_dateFilterCheckBox && m_dateFilterCheckBox->isChecked();
    const QDate fromDate = m_fromDateEdit ? m_fromDateEdit->date() : QDate();
    const QDate toDate = m_toDateEdit ? m_toDateEdit->date() : QDate();

    QVector<Expense> filtered;
    filtered.reserve(allExpenses.size());

    for (const Expense& expense : std::as_const(allExpenses)) {
        if (!selectedCategoryId.isEmpty() && expense.getCategoryId() != selectedCategoryId) {
            continue;
        }
        if (useDateFilter) {
            const QDate date = expense.getDate();
            if (!date.isValid() || date < fromDate || date > toDate) {
                continue;
            }
        }
        if (!keyword.isEmpty()) {
            const bool noteMatches = expense.getNote().contains(keyword, Qt::CaseInsensitive);
            const bool idMatches = expense.getId().contains(keyword, Qt::CaseInsensitive);
            if (!noteMatches && !idMatches) {
                continue;
            }
        }
        filtered.append(expense);
    }

    const int sortOption = m_sortOrderCombo ? m_sortOrderCombo->currentData().toInt() : SortDateDesc;
    std::sort(filtered.begin(), filtered.end(), [sortOption](const Expense& a, const Expense& b) {
        switch (sortOption) {
            case SortDateAsc:
                if (a.getDate() != b.getDate()) {
                    return a.getDate() < b.getDate();
                }
                break;
            case SortAmountDesc:
                if (a.getAmount() != b.getAmount()) {
                    return a.getAmount() > b.getAmount();
                }
                break;
            case SortAmountAsc:
                if (a.getAmount() != b.getAmount()) {
                    return a.getAmount() < b.getAmount();
                }
                break;
            case SortDateDesc:
            default:
                if (a.getDate() != b.getDate()) {
                    return a.getDate() > b.getDate();
                }
                break;
        }
        return a.getId() > b.getId();
    });

    double filteredTotal = 0.0;
    m_expenseTable->setRowCount(filtered.size());

    for (int row = 0; row < filtered.size(); ++row) {
        const Expense& expense = filtered[row];
        const Category category = m_store->findCategoryById(expense.getCategoryId());
        const QString categoryName = category.isValid() ? category.getName() : QStringLiteral("Không xác định");
        const QString categoryColor = category.isValid() ? category.getColorHex() : QStringLiteral("#64748B");
        const QString formattedAmount = FormatUtils::formatCurrency(expense.getAmount(), currency);

        auto* idItem = new QTableWidgetItem(expense.getId());
        idItem->setData(Qt::UserRole, expense.getId());
        idItem->setTextAlignment(Qt::AlignCenter);

        auto* dateItem = new QTableWidgetItem(FormatUtils::formatDate(expense.getDate()));
        dateItem->setTextAlignment(Qt::AlignCenter);

        auto* categoryItem = new QTableWidgetItem(createCategoryColorIcon(categoryColor), categoryName);
        categoryItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignLeft);

        auto* amountItem = new QTableWidgetItem(formattedAmount);
        amountItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignRight);
        QFont amountFont = amountItem->font();
        amountFont.setBold(true);
        amountItem->setFont(amountFont);

        auto* noteItem = new QTableWidgetItem(expense.getNote());
        noteItem->setToolTip(expense.getNote());
        noteItem->setTextAlignment(Qt::AlignVCenter | Qt::AlignLeft);

        m_expenseTable->setItem(row, ColId, idItem);
        m_expenseTable->setItem(row, ColDate, dateItem);
        m_expenseTable->setItem(row, ColCategory, categoryItem);
        m_expenseTable->setItem(row, ColAmount, amountItem);
        m_expenseTable->setItem(row, ColNote, noteItem);

        filteredTotal += expense.getAmount();
    }

    if (filtered.isEmpty()) {
        m_expenseTable->hide();
        m_emptyStateLabel->setText(allExpenses.isEmpty()
                                       ? QStringLiteral("Chưa có giao dịch nào trong hệ thống.\nNhấn \"+ Thêm khoản chi\" để tạo giao dịch đầu tiên.")
                                       : QStringLiteral("Không tìm thấy khoản chi nào phù hợp với bộ lọc hiện tại.\nThử thay đổi từ khóa hoặc nhấn \"Đặt lại bộ lọc\"."));
        m_emptyStateLabel->show();
    } else {
        m_emptyStateLabel->hide();
        m_expenseTable->show();
    }

    const double averageAmount = filtered.isEmpty() ? 0.0 : (filteredTotal / filtered.size());
    m_summaryFooterLabel->setText(QStringLiteral(
        "Đang hiển thị: %1 / %2 giao dịch  |  Tổng cộng: %3  |  Trung bình mỗi khoản: %4")
        .arg(filtered.size())
        .arg(allExpenses.size())
        .arg(FormatUtils::formatCurrency(filteredTotal, currency))
        .arg(FormatUtils::formatCurrency(averageAmount, currency)));

    updateActionButtonsState();
}

void HistoryTab::updateActionButtonsState() {
    const bool hasSelection = !selectedExpenseId().isEmpty();
    if (m_editExpenseButton) {
        m_editExpenseButton->setEnabled(hasSelection);
    }
    if (m_deleteExpenseButton) {
        m_deleteExpenseButton->setEnabled(hasSelection);
    }
}

QString HistoryTab::selectedExpenseId() const {
    if (!m_expenseTable) {
        return QString();
    }
    const int row = m_expenseTable->currentRow();
    if (row < 0) {
        return QString();
    }
    const QTableWidgetItem* idItem = m_expenseTable->item(row, ColId);
    return idItem ? idItem->data(Qt::UserRole).toString() : QString();
}

void HistoryTab::selectExpenseById(const QString& expenseId) {
    if (!m_expenseTable || expenseId.isEmpty()) {
        return;
    }
    for (int row = 0; row < m_expenseTable->rowCount(); ++row) {
        const QTableWidgetItem* idItem = m_expenseTable->item(row, ColId);
        if (idItem && idItem->data(Qt::UserRole).toString() == expenseId) {
            m_expenseTable->selectRow(row);
            m_expenseTable->scrollToItem(idItem, QAbstractItemView::PositionAtCenter);
            updateActionButtonsState();
            return;
        }
    }
}

void HistoryTab::openAddExpenseForm() {
    if (!m_store) {
        return;
    }
    if (m_store->getCategories().isEmpty()) {
        QMessageBox::warning(
            this,
            QStringLiteral("Thiếu danh mục"),
            QStringLiteral("Chưa có danh mục chi tiêu nào. Vui lòng tạo danh mục tại Tab 5 trước khi thêm khoản chi."));
        return;
    }

    ExpenseFormDialog dialog(m_store, nullptr, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const Expense newExpense = dialog.getExpense();
    if (!m_store->addExpense(newExpense)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Không thể thêm khoản chi"),
            QStringLiteral("Dữ liệu khoản chi không hợp lệ hoặc mã giao dịch bị trùng."));
        return;
    }

    selectExpenseById(newExpense.getId());
}

void HistoryTab::onAddButtonClicked() {
    openAddExpenseForm();
}

void HistoryTab::onEditButtonClicked() {
    if (!m_store) {
        return;
    }
    const QString targetId = selectedExpenseId();
    if (targetId.isEmpty()) {
        return;
    }

    const QVector<Expense> allExpenses = m_store->getAllExpenses();
    Expense found;
    bool exists = false;
    for (const Expense& expense : std::as_const(allExpenses)) {
        if (expense.getId() == targetId) {
            found = expense;
            exists = true;
            break;
        }
    }
    if (!exists) {
        return;
    }

    ExpenseFormDialog dialog(m_store, &found, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    const Expense updated = dialog.getExpense();
    if (!m_store->updateExpense(updated)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Không thể cập nhật"),
            QStringLiteral("Không thể lưu thay đổi cho khoản chi %1.").arg(targetId));
        return;
    }

    selectExpenseById(updated.getId());
}

void HistoryTab::onDeleteButtonClicked() {
    if (!m_store) {
        return;
    }
    const QString targetId = selectedExpenseId();
    if (targetId.isEmpty()) {
        return;
    }

    const QVector<Expense> allExpenses = m_store->getAllExpenses();
    Expense found;
    bool exists = false;
    for (const Expense& expense : std::as_const(allExpenses)) {
        if (expense.getId() == targetId) {
            found = expense;
            exists = true;
            break;
        }
    }
    if (!exists) {
        return;
    }

    const QString currency = m_store->getSettings().getCurrency();
    const QString confirmMessage = QStringLiteral(
        "Bạn có chắc chắn muốn xóa khoản chi sau?\n\n"
        "• Mã giao dịch: %1\n"
        "• Ngày: %2\n"
        "• Danh mục: %3\n"
        "• Số tiền: %4\n"
        "• Ghi chú: %5")
        .arg(found.getId())
        .arg(FormatUtils::formatDate(found.getDate()))
        .arg(m_store->getCategoryName(found.getCategoryId()))
        .arg(FormatUtils::formatCurrency(found.getAmount(), currency))
        .arg(found.getNote().isEmpty() ? QStringLiteral("(không có)") : found.getNote());

    const auto reply = QMessageBox::question(
        this,
        QStringLiteral("Xác nhận xóa khoản chi"),
        confirmMessage,
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes) {
        return;
    }

    if (!m_store->removeExpense(targetId)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Không thể xóa"),
            QStringLiteral("Không thể xóa khoản chi %1.").arg(targetId));
    }
}

void HistoryTab::onResetFiltersClicked() {
    const QDate today = QDate::currentDate();
    {
        const QSignalBlocker searchBlocker(m_searchNoteEdit);
        const QSignalBlocker categoryBlocker(m_categoryFilterCombo);
        const QSignalBlocker sortBlocker(m_sortOrderCombo);
        const QSignalBlocker checkBlocker(m_dateFilterCheckBox);
        const QSignalBlocker fromBlocker(m_fromDateEdit);
        const QSignalBlocker toBlocker(m_toDateEdit);

        m_searchNoteEdit->clear();
        m_categoryFilterCombo->setCurrentIndex(0);
        m_sortOrderCombo->setCurrentIndex(SortDateDesc);
        m_dateFilterCheckBox->setChecked(false);
        m_fromDateEdit->setDate(QDate(today.year(), today.month(), 1));
        m_toDateEdit->setDate(today);
        m_fromDateEdit->setEnabled(false);
        m_toDateEdit->setEnabled(false);
    }

    applyFiltersAndPopulateTable();
}

void HistoryTab::onDateFilterToggled(bool checked) {
    if (m_fromDateEdit) {
        m_fromDateEdit->setEnabled(checked);
    }
    if (m_toDateEdit) {
        m_toDateEdit->setEnabled(checked);
    }
    applyFiltersAndPopulateTable();
}

void HistoryTab::onFromDateChanged(const QDate& date) {
    if (m_toDateEdit && date > m_toDateEdit->date()) {
        const QSignalBlocker blocker(m_toDateEdit);
        m_toDateEdit->setDate(date);
    }
    applyFiltersAndPopulateTable();
}

void HistoryTab::onToDateChanged(const QDate& date) {
    if (m_fromDateEdit && date < m_fromDateEdit->date()) {
        const QSignalBlocker blocker(m_fromDateEdit);
        m_fromDateEdit->setDate(date);
    }
    applyFiltersAndPopulateTable();
}

void HistoryTab::onTableDoubleClicked(int row, int column) {
    Q_UNUSED(row);
    Q_UNUSED(column);
    onEditButtonClicked();
}

void HistoryTab::refreshData() {
    if (!m_store) {
        return;
    }

    const QString previousSelection = selectedExpenseId();
    populateCategoryFilter();
    applyFiltersAndPopulateTable();
    if (!previousSelection.isEmpty()) {
        selectExpenseById(previousSelection);
    }
}
