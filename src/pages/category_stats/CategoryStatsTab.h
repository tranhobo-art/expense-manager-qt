#pragma once

#include "core/BaseTabPage.h"

class QChartView;
class QComboBox;
class QLabel;

class CategoryStatsTab : public BaseTabPage {
    Q_OBJECT

public:
    explicit CategoryStatsTab(ExpenseStore* store, QWidget* parent = nullptr);
    void refreshData() override;

private:
    void setupUi();
    void setupConnections();
    void onFilterChanged();
    void populateFilterOptions();

    static constexpr int DEFAULT_MARGIN = 16;
    static constexpr int DEFAULT_SPACING = 12;

    QComboBox* m_monthCombo = nullptr;
    QComboBox* m_yearCombo = nullptr;
    QLabel* m_filterStatusLabel = nullptr;
    QChartView* m_categoryChartView = nullptr;
    QLabel* m_rankingPlaceholderLabel = nullptr;
};
