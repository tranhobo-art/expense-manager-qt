#pragma once

#include "core/BaseTabPage.h"

class QChartView;
class QComboBox;
class QLabel;

class MonthCompareTab : public BaseTabPage {
    Q_OBJECT

public:
    explicit MonthCompareTab(ExpenseStore* store, QWidget* parent = nullptr);
    void refreshData() override;

private:
    void setupUi();
    void setupConnections();
    void onCompareSelectionChanged();
    void populateMonthOptions();

    static constexpr int DEFAULT_MARGIN = 16;
    static constexpr int DEFAULT_SPACING = 12;
    static constexpr int MONTHS_IN_SELECTOR = 6;

    QComboBox* m_monthACombo = nullptr;
    QComboBox* m_monthBCombo = nullptr;
    QComboBox* m_modeCombo = nullptr;
    QLabel* m_diffSummaryLabel = nullptr;
    QLabel* m_topIncreaseLabel = nullptr;
    QLabel* m_topSavingLabel = nullptr;
    QChartView* m_compareChartView = nullptr;
    QLabel* m_compareTablePlaceholderLabel = nullptr;
};
