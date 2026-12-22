#pragma once

#include "core/BaseTabPage.h"

#include <QDate>
#include <QString>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;

class HistoryTab : public BaseTabPage {
    Q_OBJECT

public:
    explicit HistoryTab(ExpenseStore* store, QWidget* parent = nullptr);
    void refreshData() override;

    // Called directly by MainWindow header button "+ Thêm chi tiêu"
    void openAddExpenseForm();

private:
    enum ColumnIndex {
        ColId = 0,
        ColDate,
        ColCategory,
        ColAmount,
        ColNote,
        ColCount
    };

    enum SortOption {
        SortDateDesc = 0,
        SortDateAsc,
        SortAmountDesc,
        SortAmountAsc
    };

    void setupUi();
    void setupConnections();
    void populateCategoryFilter();
    void applyFiltersAndPopulateTable();
    void updateActionButtonsState();
    QString selectedExpenseId() const;
    void selectExpenseById(const QString& expenseId);

    void onAddButtonClicked();
    void onEditButtonClicked();
    void onDeleteButtonClicked();
    void onResetFiltersClicked();
    void onDateFilterToggled(bool checked);
    void onFromDateChanged(const QDate& date);
    void onToDateChanged(const QDate& date);
    void onTableDoubleClicked(int row, int column);

    static constexpr int DEFAULT_MARGIN = 16;
    static constexpr int DEFAULT_SPACING = 12;

    QPushButton* m_addExpenseButton = nullptr;
    QPushButton* m_editExpenseButton = nullptr;
    QPushButton* m_deleteExpenseButton = nullptr;
    QPushButton* m_resetFilterButton = nullptr;

    QLineEdit* m_searchNoteEdit = nullptr;
    QComboBox* m_categoryFilterCombo = nullptr;
    QComboBox* m_sortOrderCombo = nullptr;

    QCheckBox* m_dateFilterCheckBox = nullptr;
    QDateEdit* m_fromDateEdit = nullptr;
    QDateEdit* m_toDateEdit = nullptr;

    QTableWidget* m_expenseTable = nullptr;
    QLabel* m_emptyStateLabel = nullptr;
    QLabel* m_summaryFooterLabel = nullptr;
};
