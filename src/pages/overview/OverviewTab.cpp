#include "pages/overview/OverviewTab.h"

#include "core/ExpenseStore.h"
#include "core/FormatUtils.h"

#include <QChart>
#include <QChartView>
#include <QComboBox>
#include <QDate>
#include <QFont>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <algorithm>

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

OverviewTab::OverviewTab(ExpenseStore* store, QWidget* parent)
    : BaseTabPage(store, parent) {
    setupUi();
    setupConnections();
    refreshData();
}

void OverviewTab::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN);
    mainLayout->setSpacing(DEFAULT_SPACING);

    mainLayout->addWidget(createOwnerBanner(
        QStringLiteral("Thành viên 1  |  Thư mục: src/pages/overview/  |  Nhánh Git: feature/01-overview  |  Class: OverviewTab"),
        this));

    // Month selector
    auto* filterGroup = new QGroupBox(QStringLiteral("Bộ chọn thời gian"), this);
    auto* filterLayout = new QHBoxLayout(filterGroup);
    filterLayout->setContentsMargins(12, 8, 12, 8);
    filterLayout->setSpacing(DEFAULT_SPACING);

    m_monthFilterCombo = new QComboBox(filterGroup);
    m_monthFilterCombo->setMinimumWidth(160);
    populateMonthOptions();

    auto* filterHintLabel = new QLabel(
        QStringLiteral("Dữ liệu bên dưới được đọc trực tiếp từ ExpenseStore và tự đồng bộ khi các tab khác thay đổi."),
        filterGroup);
    filterHintLabel->setWordWrap(true);

    filterLayout->addWidget(new QLabel(QStringLiteral("Tháng xem:"), filterGroup));
    filterLayout->addWidget(m_monthFilterCombo);
    filterLayout->addWidget(filterHintLabel, 1);
    mainLayout->addWidget(filterGroup);

    // 3 Summary cards
    auto* cardsLayout = new QHBoxLayout();
    cardsLayout->setSpacing(DEFAULT_SPACING);

    QFont metricFont = font();
    metricFont.setPointSize(metricFont.pointSize() + 4);
    metricFont.setBold(true);

    auto* spentGroup = new QGroupBox(QStringLiteral("Tổng đã chi"), this);
    auto* spentLayout = new QVBoxLayout(spentGroup);
    m_totalSpentLabel = new QLabel(QStringLiteral("0 VNĐ"), spentGroup);
    m_totalSpentLabel->setFont(metricFont);
    m_totalSpentLabel->setAlignment(Qt::AlignCenter);
    spentLayout->addWidget(m_totalSpentLabel);

    auto* budgetGroup = new QGroupBox(QStringLiteral("Ngân sách tháng"), this);
    auto* budgetLayout = new QVBoxLayout(budgetGroup);
    m_monthlyBudgetLabel = new QLabel(QStringLiteral("0 VNĐ"), budgetGroup);
    m_monthlyBudgetLabel->setFont(metricFont);
    m_monthlyBudgetLabel->setAlignment(Qt::AlignCenter);
    budgetLayout->addWidget(m_monthlyBudgetLabel);

    auto* remainGroup = new QGroupBox(QStringLiteral("Số dư ngân sách còn lại"), this);
    auto* remainLayout = new QVBoxLayout(remainGroup);
    m_remainingBudgetLabel = new QLabel(QStringLiteral("0 VNĐ"), remainGroup);
    m_remainingBudgetLabel->setFont(metricFont);
    m_remainingBudgetLabel->setAlignment(Qt::AlignCenter);
    remainLayout->addWidget(m_remainingBudgetLabel);

    cardsLayout->addWidget(spentGroup, 1);
    cardsLayout->addWidget(budgetGroup, 1);
    cardsLayout->addWidget(remainGroup, 1);
    mainLayout->addLayout(cardsLayout);

    // Progress bar
    auto* progressGroup = new QGroupBox(QStringLiteral("Tiến độ sử dụng ngân sách"), this);
    auto* progressLayout = new QVBoxLayout(progressGroup);
    progressLayout->setSpacing(6);

    m_budgetProgressBar = new QProgressBar(progressGroup);
    m_budgetProgressBar->setRange(0, 100);
    m_budgetWarningLabel = new QLabel(progressGroup);
    m_budgetWarningLabel->setWordWrap(true);

    progressLayout->addWidget(m_budgetProgressBar);
    progressLayout->addWidget(m_budgetWarningLabel);
    mainLayout->addWidget(progressGroup);

    // Bottom split: Chart (3) + Recent Transactions (2)
    auto* bottomLayout = new QHBoxLayout();
    bottomLayout->setSpacing(DEFAULT_SPACING);

    auto* chartGroup = new QGroupBox(QStringLiteral("Biểu đồ chi tiêu theo ngày trong tháng (Qt6::Charts)"), this);
    auto* chartLayout = new QVBoxLayout(chartGroup);
    auto* starterChart = new QChart();
    starterChart->setTitle(QStringLiteral("[TODO Thành viên 1] Thay bằng biểu đồ cột/đường chi tiêu theo ngày"));
    starterChart->legend()->hide();
    m_dailyChartView = new QChartView(starterChart, chartGroup);
    m_dailyChartView->setMinimumHeight(200);
    chartLayout->addWidget(m_dailyChartView);

    auto* recentGroup = new QGroupBox(QStringLiteral("5 Giao dịch gần nhất"), this);
    auto* recentLayout = new QVBoxLayout(recentGroup);
    recentLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 1] Bảng QTableWidget 5 giao dịch mới nhất"),
        &m_recentSummaryLabel,
        200,
        recentGroup));

    bottomLayout->addWidget(chartGroup, 3);
    bottomLayout->addWidget(recentGroup, 2);
    mainLayout->addLayout(bottomLayout, 1);
}

void OverviewTab::setupConnections() {
    connect(m_monthFilterCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &OverviewTab::onMonthFilterChanged);
}

void OverviewTab::populateMonthOptions() {
    if (!m_monthFilterCombo) {
        return;
    }

    const QDate today = QDate::currentDate();
    m_monthFilterCombo->clear();
    for (int i = 0; i < MONTHS_IN_SELECTOR; ++i) {
        const QDate ref = today.addMonths(-i);
        m_monthFilterCombo->addItem(FormatUtils::formatMonthYear(ref.year(), ref.month()), ref);
    }
}

void OverviewTab::onMonthFilterChanged() {
    refreshData();
}

void OverviewTab::refreshData() {
    if (!m_store || !m_monthFilterCombo) {
        return;
    }

    const QDate selectedDate = m_monthFilterCombo->currentData().toDate();
    if (!selectedDate.isValid()) {
        return;
    }

    const AppSettings& settings = m_store->getSettings();
    const QString currency = settings.getCurrency();
    const double spent = m_store->getTotalSpentForMonth(selectedDate.year(), selectedDate.month());
    const double budget = settings.getMonthlyBudget();
    const double remaining = budget - spent;
    const int percent = (budget > 0.0) ? static_cast<int>(std::min(100.0, (spent / budget) * 100.0)) : 0;
    const int warningThreshold = settings.getWarningThresholdPercent();

    m_totalSpentLabel->setText(FormatUtils::formatCurrency(spent, currency));
    m_monthlyBudgetLabel->setText(FormatUtils::formatCurrency(budget, currency));
    m_remainingBudgetLabel->setText(FormatUtils::formatCurrency(remaining, currency));

    m_budgetProgressBar->setValue(percent);
    m_budgetProgressBar->setFormat(QStringLiteral("%1% ngân sách tháng").arg(percent));

    if (budget > 0.0 && (spent / budget) * 100.0 >= warningThreshold) {
        m_budgetWarningLabel->setText(QStringLiteral(
            "Cảnh báo: Đã chạm/vượt ngưỡng cảnh báo %1% (cấu hình tại Tab 5).")
            .arg(warningThreshold));
        m_budgetWarningLabel->setStyleSheet(QStringLiteral("color: #b91c1c; font-weight: 600;"));
    } else {
        m_budgetWarningLabel->setText(QStringLiteral(
            "Chi tiêu đang trong mức an toàn (ngưỡng cảnh báo hiện tại: %1%).")
            .arg(warningThreshold));
        m_budgetWarningLabel->setStyleSheet(QStringLiteral("color: #166534;"));
    }

    // TODO (Thành viên 1): Vẽ QBarSeries / QLineSeries cho m_dailyChartView theo từng ngày trong selectedDate.
    // TODO (Thành viên 1): Thay khung placeholder dưới đây bằng QTableWidget hiển thị tối đa 5 giao dịch gần nhất.
    const QVector<Expense> monthExpenses = m_store->getExpensesByMonth(selectedDate.year(), selectedDate.month());
    m_recentSummaryLabel->setText(QStringLiteral(
        "Hiện có %1 giao dịch trong %2.\n"
        "Cột cần hiển thị: Ngày | Danh mục | Số tiền | Ghi chú rút gọn.")
        .arg(monthExpenses.size())
        .arg(FormatUtils::formatMonthYear(selectedDate.year(), selectedDate.month())));
}
