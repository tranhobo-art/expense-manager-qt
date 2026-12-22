#pragma once

#include <QWidget>

class ExpenseStore;

class BaseTabPage : public QWidget {
    Q_OBJECT

public:
    explicit BaseTabPage(ExpenseStore* store, QWidget* parent = nullptr)
        : QWidget(parent), m_store(store) {}

    ~BaseTabPage() override = default;

    virtual void refreshData() = 0;

protected:
    ExpenseStore* m_store = nullptr;
};
