#include "app/MainWindow.h"

#include "core/ExpenseStore.h"
#include "core/FormatUtils.h"
#include "pages/category_stats/CategoryStatsTab.h"
#include "pages/history/HistoryTab.h"
#include "pages/month_compare/MonthCompareTab.h"
#include "pages/overview/OverviewTab.h"
#include "pages/profile_settings/ProfileSettingsTab.h"

#include <QDate>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(ExpenseStore* store, QWidget* parent)
    : QMainWindow(parent),
      m_store(store) {
    setWindowTitle(QStringLiteral("Quản lý Chi tiêu Cá nhân — expense-manager-qt (C++17 / Qt6)"));
    resize(1180, 800);
    setMinimumSize(980, 700);

    setupUi();
    setupConnections();
    onStoreDataChanged();
}

int MainWindow::getTabCount() const {
    return m_tabWidget ? m_tabWidget->count() : 0;
}

void MainWindow::setCurrentTabIndex(int index) {
    if (m_tabWidget && index >= 0 && index < m_tabWidget->count()) {
        m_tabWidget->setCurrentIndex(index);
    }
}

void MainWindow::setupUi() {
    auto* centralWidget = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->setContentsMargins(DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN);
    mainLayout->setSpacing(DEFAULT_SPACING);

    // Light shared styling only for placeholder/owner guide boxes while keeping native Windows widgets
    centralWidget->setStyleSheet(QStringLiteral(
        "#placeholderBox {"
        "  border: 1.5px dashed #64748b;"
        "  border-radius: 5px;"
        "  background-color: rgba(148, 163, 184, 22);"
        "}"
        "#ownerBanner {"
        "  border: 1px solid #93c5fd;"
        "  border-radius: 4px;"
        "  background-color: rgba(59, 130, 246, 22);"
        "}"
        "#ownerText {"
        "  font-weight: 600;"
        "  color: #1e3a8a;"
        "}"
        "#placeholderTitle {"
        "  font-weight: 700;"
        "  color: #1e293b;"
        "}"
        "#placeholderDesc {"
        "  color: #475569;"
        "}"
    ));

    // 1. Common Header bar
    auto* headerGroup = new QGroupBox(QStringLiteral("Quản lý chi tiêu cá nhân"), centralWidget);
    auto* headerLayout = new QHBoxLayout(headerGroup);
    headerLayout->setContentsMargins(12, 8, 12, 8);
    headerLayout->setSpacing(DEFAULT_SPACING);

    auto* headerTextLayout = new QVBoxLayout();
    headerTextLayout->setSpacing(2);

    auto* appTitleLabel = new QLabel(QStringLiteral("ỨNG DỤNG QUẢN LÝ CHI TIÊU (EXPENSE-MANAGER-QT)"), headerGroup);
    QFont titleFont = appTitleLabel->font();
    titleFont.setPointSize(titleFont.pointSize() + 2);
    titleFont.setBold(true);
    appTitleLabel->setFont(titleFont);

    m_headerStatusLabel = new QLabel(headerGroup);
    m_headerStatusLabel->setWordWrap(true);

    headerTextLayout->addWidget(appTitleLabel);
    headerTextLayout->addWidget(m_headerStatusLabel);

    m_quickAddButton = new QPushButton(QStringLiteral("+ Thêm chi tiêu"), headerGroup);
    m_quickAddButton->setMinimumHeight(38);
    m_quickAddButton->setMinimumWidth(160);

    headerLayout->addLayout(headerTextLayout, 1);
    headerLayout->addWidget(m_quickAddButton, 0, Qt::AlignVCenter);

    // 2. Native Windows QTabWidget containing all 5 independent member tabs
    m_tabWidget = new QTabWidget(centralWidget);

    m_overviewTab = new OverviewTab(m_store, m_tabWidget);
    m_categoryStatsTab = new CategoryStatsTab(m_store, m_tabWidget);
    m_historyTab = new HistoryTab(m_store, m_tabWidget);
    m_monthCompareTab = new MonthCompareTab(m_store, m_tabWidget);
    m_profileSettingsTab = new ProfileSettingsTab(m_store, m_tabWidget);

    m_tabWidget->addTab(m_overviewTab, QStringLiteral("1. Tổng quan"));
    m_tabWidget->addTab(m_categoryStatsTab, QStringLiteral("2. Thống kê mục chi"));
    m_tabWidget->addTab(m_historyTab, QStringLiteral("3. Lịch sử chi tiêu"));
    m_tabWidget->addTab(m_monthCompareTab, QStringLiteral("4. So sánh tháng"));
    m_tabWidget->addTab(m_profileSettingsTab, QStringLiteral("5. Cá nhân và cài đặt"));

    mainLayout->addWidget(headerGroup);
    mainLayout->addWidget(m_tabWidget, 1);

    setCentralWidget(centralWidget);
}

void MainWindow::setupConnections() {
    connect(m_quickAddButton, &QPushButton::clicked, this, &MainWindow::onQuickAddClicked);
    if (m_store) {
        connect(m_store, &ExpenseStore::dataChanged, this, &MainWindow::onStoreDataChanged);
    }
}

void MainWindow::updateHeaderInfo() {
    if (!m_store || !m_headerStatusLabel) {
        return;
    }

    const QDate today = QDate::currentDate();
    const AppSettings& settings = m_store->getSettings();
    const QString currency = settings.getCurrency();
    const double currentMonthSpent = m_store->getTotalSpentForMonth(today.year(), today.month());
    const double budget = settings.getMonthlyBudget();
    const int totalTransactions = m_store->getAllExpenses().size();

    m_headerStatusLabel->setText(QStringLiteral(
        "Xin chào, %1  |  %2: đã chi %3 / %4  |  Tổng giao dịch: %5")
        .arg(settings.getProfile().getFullName())
        .arg(FormatUtils::formatMonthYear(today.year(), today.month()))
        .arg(FormatUtils::formatCurrency(currentMonthSpent, currency))
        .arg(FormatUtils::formatCurrency(budget, currency))
        .arg(totalTransactions));
}

void MainWindow::onQuickAddClicked() {
    if (m_tabWidget && m_historyTab) {
        m_tabWidget->setCurrentIndex(HISTORY_TAB_INDEX);
        m_historyTab->openAddExpenseForm();
    }
}

void MainWindow::onStoreDataChanged() {
    updateHeaderInfo();

    if (m_overviewTab) {
        m_overviewTab->refreshData();
    }
    if (m_categoryStatsTab) {
        m_categoryStatsTab->refreshData();
    }
    if (m_historyTab) {
        m_historyTab->refreshData();
    }
    if (m_monthCompareTab) {
        m_monthCompareTab->refreshData();
    }
    if (m_profileSettingsTab) {
        m_profileSettingsTab->refreshData();
    }
}
