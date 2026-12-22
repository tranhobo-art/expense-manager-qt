#include "pages/month_compare/MonthCompareTab.h"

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

MonthCompareTab::MonthCompareTab(ExpenseStore* store, QWidget* parent)
    : BaseTabPage(store, parent) {
    setupUi();
    setupConnections();
    refreshData();
}

void MonthCompareTab::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN);
    mainLayout->setSpacing(DEFAULT_SPACING);

    mainLayout->addWidget(createOwnerBanner(
        QStringLiteral("Thành viên 4  |  Thư mục: src/pages/month_compare/  |  Nhánh Git: feature/04-month-compare  |  Class: MonthCompareTab"),
        this));

    // Month selectors
    auto* selectorGroup = new QGroupBox(QStringLiteral("Chọn tháng đối chiếu"), this);
    auto* selectorLayout = new QHBoxLayout(selectorGroup);
    selectorLayout->setContentsMargins(12, 8, 12, 8);
    selectorLayout->setSpacing(DEFAULT_SPACING);

    m_monthACombo = new QComboBox(selectorGroup);
    m_monthACombo->setMinimumWidth(140);
    m_monthBCombo = new QComboBox(selectorGroup);
    m_monthBCombo->setMinimumWidth(140);
    m_modeCombo = new QComboBox(selectorGroup);
    m_modeCombo->addItems({
        QStringLiteral("Đối chiếu 2 tháng"),
        QStringLiteral("Xu hướng 6 tháng gần nhất")
    });
    m_modeCombo->setMinimumWidth(200);
    populateMonthOptions();

    selectorLayout->addWidget(new QLabel(QStringLiteral("Tháng A:"), selectorGroup));
    selectorLayout->addWidget(m_monthACombo);
    selectorLayout->addWidget(new QLabel(QStringLiteral("so với Tháng B:"), selectorGroup));
    selectorLayout->addWidget(m_monthBCombo);
    selectorLayout->addWidget(new QLabel(QStringLiteral("Chế độ:"), selectorGroup));
    selectorLayout->addWidget(m_modeCombo);
    selectorLayout->addStretch(1);
    mainLayout->addWidget(selectorGroup);

    // 3 Insight cards
    auto* insightLayout = new QHBoxLayout();
    insightLayout->setSpacing(DEFAULT_SPACING);

    auto* diffGroup = new QGroupBox(QStringLiteral("Chênh lệch tổng chi (B − A)"), this);
    auto* diffLayout = new QVBoxLayout(diffGroup);
    m_diffSummaryLabel = new QLabel(diffGroup);
    m_diffSummaryLabel->setAlignment(Qt::AlignCenter);
    m_diffSummaryLabel->setWordWrap(true);
    diffLayout->addWidget(m_diffSummaryLabel);

    auto* topUpGroup = new QGroupBox(QStringLiteral("Danh mục tăng mạnh nhất"), this);
    auto* topUpLayout = new QVBoxLayout(topUpGroup);
    m_topIncreaseLabel = new QLabel(QStringLiteral("[TODO Thành viên 4] Tính từ getCategoryTotalsForMonth()"), topUpGroup);
    m_topIncreaseLabel->setAlignment(Qt::AlignCenter);
    m_topIncreaseLabel->setWordWrap(true);
    topUpLayout->addWidget(m_topIncreaseLabel);

    auto* topSaveGroup = new QGroupBox(QStringLiteral("Danh mục tiết kiệm nhất"), this);
    auto* topSaveLayout = new QVBoxLayout(topSaveGroup);
    m_topSavingLabel = new QLabel(QStringLiteral("[TODO Thành viên 4] Tính từ getCategoryTotalsForMonth()"), topSaveGroup);
    m_topSavingLabel->setAlignment(Qt::AlignCenter);
    m_topSavingLabel->setWordWrap(true);
    topSaveLayout->addWidget(m_topSavingLabel);

    insightLayout->addWidget(diffGroup, 1);
    insightLayout->addWidget(topUpGroup, 1);
    insightLayout->addWidget(topSaveGroup, 1);
    mainLayout->addLayout(insightLayout);

    // Bottom split: Chart (3) + Table (2)
    auto* bottomLayout = new QHBoxLayout();
    bottomLayout->setSpacing(DEFAULT_SPACING);

    auto* chartGroup = new QGroupBox(QStringLiteral("Biểu đồ cột ghép so sánh (QBarSeries)"), this);
    auto* chartLayout = new QVBoxLayout(chartGroup);
    auto* starterChart = new QChart();
    starterChart->setTitle(QStringLiteral("[TODO Thành viên 4] Biểu đồ QBarSeries (2 QBarSet: Tháng A vs Tháng B)"));
    starterChart->legend()->hide();
    m_compareChartView = new QChartView(starterChart, chartGroup);
    m_compareChartView->setMinimumHeight(210);
    chartLayout->addWidget(m_compareChartView);

    auto* tableGroup = new QGroupBox(QStringLiteral("Bảng đối chiếu chi tiết từng danh mục"), this);
    auto* tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 4] Bảng QTableWidget so sánh từng mục"),
        &m_compareTablePlaceholderLabel,
        210,
        tableGroup));

    bottomLayout->addWidget(chartGroup, 3);
    bottomLayout->addWidget(tableGroup, 2);
    mainLayout->addLayout(bottomLayout, 1);
}

void MonthCompareTab::setupConnections() {
    connect(m_monthACombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &MonthCompareTab::onCompareSelectionChanged);
    connect(m_monthBCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &MonthCompareTab::onCompareSelectionChanged);
    connect(m_modeCombo,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &MonthCompareTab::onCompareSelectionChanged);
}

void MonthCompareTab::populateMonthOptions() {
    const QDate today = QDate::currentDate();
    m_monthACombo->clear();
    m_monthBCombo->clear();

    for (int i = 0; i < MONTHS_IN_SELECTOR; ++i) {
        const QDate ref = today.addMonths(-i);
        const QString label = FormatUtils::formatMonthYear(ref.year(), ref.month());
        m_monthACombo->addItem(label, ref);
        m_monthBCombo->addItem(label, ref);
    }

    if (m_monthACombo->count() > 1) {
        m_monthACombo->setCurrentIndex(1); // Previous month as default A
    }
    m_monthBCombo->setCurrentIndex(0); // Current month as default B
}

void MonthCompareTab::onCompareSelectionChanged() {
    refreshData();
}

void MonthCompareTab::refreshData() {
    if (!m_store || !m_monthACombo || !m_monthBCombo) {
        return;
    }

    const QDate dateA = m_monthACombo->currentData().toDate();
    const QDate dateB = m_monthBCombo->currentData().toDate();
    if (!dateA.isValid() || !dateB.isValid()) {
        return;
    }

    const QString currency = m_store->getSettings().getCurrency();
    const double totalA = m_store->getTotalSpentForMonth(dateA.year(), dateA.month());
    const double totalB = m_store->getTotalSpentForMonth(dateB.year(), dateB.month());
    const double diff = totalB - totalA;

    QString percentText = QStringLiteral("N/A");
    if (totalA > 0.0) {
        const double pct = (diff / totalA) * 100.0;
        percentText = QStringLiteral("%1%2%").arg(pct >= 0.0 ? QStringLiteral("+") : QString()).arg(pct, 0, 'f', 1);
    }

    m_diffSummaryLabel->setText(QStringLiteral("%1 (%2)\nA: %3  |  B: %4")
        .arg(FormatUtils::formatCurrency(diff, currency))
        .arg(percentText)
        .arg(FormatUtils::formatCurrency(totalA, currency))
        .arg(FormatUtils::formatCurrency(totalB, currency)));

    // TODO (Thành viên 4): Tìm danh mục tăng mạnh nhất / tiết kiệm nhất cho m_topIncreaseLabel, m_topSavingLabel.
    // TODO (Thành viên 4): Vẽ QBarSeries (2 QBarSet) lên m_compareChartView và thay khung bằng QTableWidget.
    m_compareTablePlaceholderLabel->setText(QStringLiteral(
        "Cột cần hiển thị:\nDanh mục | Tiền Tháng A | Tiền Tháng B | Chênh lệch | % tăng/giảm\n\n"
        "Chế độ hiện tại: %1 (lưu ý xử lý chia cho 0 khi Tháng A = 0).")
        .arg(m_modeCombo->currentText()));
}
