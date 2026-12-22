#pragma once

#include "core/BaseTabPage.h"

class QLabel;
class QPushButton;

class HistoryTab : public BaseTabPage {
    Q_OBJECT

public:
    explicit HistoryTab(ExpenseStore* store, QWidget* parent = nullptr);
    void refreshData() override;

    // Called directly by MainWindow header button "+ Thêm chi tiêu"
    void openAddExpenseForm();

private:
    void setupUi();
    void setupConnections();
    void onAddButtonClicked();
    void onEditButtonClicked();
    void onDeleteButtonClicked();

    static constexpr int DEFAULT_MARGIN = 16;
    static constexpr int DEFAULT_SPACING = 12;

    QPushButton* m_addExpenseButton = nullptr;
    QPushButton* m_editExpenseButton = nullptr;
    QPushButton* m_deleteExpenseButton = nullptr;
    QLabel* m_tablePlaceholderLabel = nullptr;
    QLabel* m_summaryFooterLabel = nullptr;
};
