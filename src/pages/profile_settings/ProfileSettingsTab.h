#pragma once

#include "core/BaseTabPage.h"

class QLabel;

class ProfileSettingsTab : public BaseTabPage {
    Q_OBJECT

public:
    explicit ProfileSettingsTab(ExpenseStore* store, QWidget* parent = nullptr);
    void refreshData() override;

private:
    void setupUi();
    void setupConnections();

    static constexpr int DEFAULT_MARGIN = 16;
    static constexpr int DEFAULT_SPACING = 12;

    QLabel* m_profilePlaceholderLabel = nullptr;
    QLabel* m_budgetPlaceholderLabel = nullptr;
    QLabel* m_categoryPlaceholderLabel = nullptr;
    QLabel* m_backupPlaceholderLabel = nullptr;
};
