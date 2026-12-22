#include "pages/category_stats/CategoryStatsTab.h"

#include "core/ExpenseStore.h"
#include "core/FormatUtils.h"

#include <QChart>
#include <QChartView>
#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QSizePolicy>
#include <QVBoxLayout>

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

CategoryStatsTab::CategoryStatsTab(ExpenseStore* store, QWidget* parent)
    : BaseTabPage(store, parent) {
    setupUi();
    setupConnections();
    refreshData();
}

void CategoryStatsTab::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN);
    mainLayout->setSpacing(DEFAULT_SPACING);

    mainLayout->addWidget(createOwnerBanner(
        QStringLiteral("Thành viên 2  |  Thư mục: src/pages/category_stats/  |  Nhánh Git: feature/02-category-stats  |  Class: CategoryStatsTab"),
        this));

    auto* filterGroup = new QGroupBox(QStringLiteral("Bộ lọc thời gian thống kê"), this);
    auto* filterLayout = new QHBoxLayout(filterGroup);
    filterLayout->setContentsMargins(12, 8, 12, 8);
    filterLayout->setSpacing(DEFAULT_SPACING);

    m_monthCombo = new QComboBox(filterGroup);
    m_monthCombo->setMinimumWidth(140);
    m_yearCombo = new QComboBox(filterGroup);
    m_yearCombo->setMinimumWidth(100);
    populateFilterOptions();

    m_filterStatusLabel = new QLabel(filterGroup);
    m_filterStatusLabel->setWordWrap(true);

    filterLayout->addWidget(new QLabel(QStringLiteral("Tháng:"), filterGroup));
    filterLayout->addWidget(m_monthCombo);
    filterLayout->addWidget(new QLabel(QStringLiteral("Năm:"), filterGroup));
    filterLayout->addWidget(m_yearCombo);
    filterLayout->addWidget(m_filterStatusLabel, 1);
    mainLayout->addWidget(filterGroup);

    auto* contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(DEFAULT_SPACING);

    auto* pieGroup = new QGroupBox(QStringLiteral("Biểu đồ tròn cơ cấu chi tiêu (QPieSeries)"), this);
    auto* pieLayout = new QVBoxLayout(pieGroup);
    auto* starterChart = new QChart();
    starterChart->setTitle(QStringLiteral("[TODO Thành viên 2] Gắn QPieSeries theo Category::getColorHex()"));
    starterChart->legend()->hide();
    m_categoryChartView = new QChartView(starterChart, pieGroup);
    m_categoryChartView->setMinimumHeight(320);
    pieLayout->addWidget(m_categoryChartView);

    auto* rankingGroup = new QGroupBox(QStringLiteral("Bảng xếp hạng danh mục chi tiêu"), this);
    auto* rankingLayout = new QVBoxLayout(rankingGroup);
    rankingLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 2] Bảng QTableWidget xếp hạng giảm dần theo số tiền"),
        &m_rankingPlaceholderLabel,
        320,
        rankingGroup));

    contentLayout->addWidget(pieGroup, 1);
    contentLayout->addWidget(rankingGroup, 1);
    mainLayout->addLayout(contentLayout, 1);
}

void CategoryStatsTab::setupConnections() {
    connect(m_monthCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &CategoryStatsTab::onFilterChanged);
    connect(m_yearCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &CategoryStatsTab::onFilterChanged);
}

void CategoryStatsTab::populateFilterOptions() {
    const QDate today = QDate::currentDate();

    m_monthCombo->clear();
    m_monthCombo->addItem(QStringLiteral("Cả năm"), 0);
    for (int month = 1; month <= 12; ++month) {
        m_monthCombo->addItem(QStringLiteral("Tháng %1").arg(month, 2, 10, QLatin1Char('0')), month);
    }
    m_monthCombo->setCurrentIndex(today.month());

    m_yearCombo->clear();
    for (int offset = 0; offset < 4; ++offset) {
        const int year = today.year() - offset;
        m_yearCombo->addItem(QString::number(year), year);
    }
}

void CategoryStatsTab::onFilterChanged() {
    refreshData();
}

void CategoryStatsTab::refreshData() {
    if (!m_store || !m_monthCombo || !m_yearCombo) {
        return;
    }

    const int selectedMonth = m_monthCombo->currentData().toInt();
    const int selectedYear = m_yearCombo->currentData().toInt();
    const QString currency = m_store->getSettings().getCurrency();
    const int categoryCount = m_store->getCategories().size();

    double totalSpent = 0.0;
    int activeCategories = 0;
    if (selectedMonth == 0) {
        for (int month = 1; month <= 12; ++month) {
            totalSpent += m_store->getTotalSpentForMonth(selectedYear, month);
        }
        m_filterStatusLabel->setText(QStringLiteral("Năm %1  |  Tổng chi: %2  |  %3 danh mục")
            .arg(selectedYear)
            .arg(FormatUtils::formatCurrency(totalSpent, currency))
            .arg(categoryCount));
    } else {
        totalSpent = m_store->getTotalSpentForMonth(selectedYear, selectedMonth);
        activeCategories = m_store->getCategoryTotalsForMonth(selectedYear, selectedMonth).size();
        m_filterStatusLabel->setText(QStringLiteral("%1  |  Tổng chi: %2  |  %3/%4 danh mục có phát sinh")
            .arg(FormatUtils::formatMonthYear(selectedYear, selectedMonth))
            .arg(FormatUtils::formatCurrency(totalSpent, currency))
            .arg(activeCategories)
            .arg(categoryCount));
    }

    // TODO (Thành viên 2): Vẽ QPieSeries trên m_categoryChartView dựa vào getCategoryTotalsForMonth().
    // TODO (Thành viên 2): Thay khung placeholder bằng QTableWidget: Hạng | Danh mục | Số giao dịch | Tổng tiền | Tỷ lệ %.
    m_rankingPlaceholderLabel->setText(QStringLiteral(
        "Tổng tiền đang lọc: %1.\n"
        "Gợi ý API: m_store->getCategoryTotalsForMonth(year, month) và m_store->getCategories().")
        .arg(FormatUtils::formatCurrency(totalSpent, currency)));
}
