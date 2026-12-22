#pragma once

#include "core/BaseTabPage.h"

class QChartView;
class QComboBox;
class QLabel;
class QProgressBar;

class OverviewTab : public BaseTabPage {
    Q_OBJECT

public:
    explicit OverviewTab(ExpenseStore* store, QWidget* parent = nullptr);
    void refreshData() override;

private:
    void setupUi();
    void setupConnections();
    void onMonthFilterChanged();
    void populateMonthOptions();

    static constexpr int DEFAULT_MARGIN = 16;
    static constexpr int DEFAULT_SPACING = 12;
    static constexpr int MONTHS_IN_SELECTOR = 6;

    QComboBox* m_monthFilterCombo = nullptr;
    QLabel* m_totalSpentLabel = nullptr;
    QLabel* m_monthlyBudgetLabel = nullptr;
    QLabel* m_remainingBudgetLabel = nullptr;
    QProgressBar* m_budgetProgressBar = nullptr;
    QLabel* m_budgetWarningLabel = nullptr;
    QChartView* m_dailyChartView = nullptr;
    QLabel* m_recentSummaryLabel = nullptr;
};
