#pragma once

#include <QMainWindow>

class CategoryStatsTab;
class ExpenseStore;
class HistoryTab;
class MonthCompareTab;
class OverviewTab;
class ProfileSettingsTab;
class QLabel;
class QPushButton;
class QTabWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(ExpenseStore* store, QWidget* parent = nullptr);

    int getTabCount() const;
    void setCurrentTabIndex(int index);

private:
    void setupUi();
    void setupConnections();
    void updateHeaderInfo();
    void onQuickAddClicked();
    void onStoreDataChanged();

    static constexpr int DEFAULT_MARGIN = 12;
    static constexpr int DEFAULT_SPACING = 10;
    static constexpr int HISTORY_TAB_INDEX = 2;

    ExpenseStore* m_store = nullptr;
    QLabel* m_headerStatusLabel = nullptr;
    QPushButton* m_quickAddButton = nullptr;
    QTabWidget* m_tabWidget = nullptr;

    OverviewTab* m_overviewTab = nullptr;
    CategoryStatsTab* m_categoryStatsTab = nullptr;
    HistoryTab* m_historyTab = nullptr;
    MonthCompareTab* m_monthCompareTab = nullptr;
    ProfileSettingsTab* m_profileSettingsTab = nullptr;
};
