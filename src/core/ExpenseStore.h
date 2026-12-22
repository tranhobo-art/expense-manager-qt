#pragma once

#include "core/Models.h"

#include <QMap>
#include <QObject>
#include <QString>
#include <QVector>

class ExpenseStore : public QObject {
    Q_OBJECT

public:
    explicit ExpenseStore(const QString& storageFilePath, QObject* parent = nullptr);

    // --- 1. Truy vấn dữ liệu (Read-only, const-correct) ---
    QVector<Expense> getAllExpenses() const;
    QVector<Expense> getExpensesByMonth(int year, int month) const;
    QVector<Category> getCategories() const;
    double getTotalSpentForMonth(int year, int month) const;
    QMap<QString, double> getCategoryTotalsForMonth(int year, int month) const;
    const AppSettings& getSettings() const;

    // --- Helper truy vấn tiện ích ---
    Category findCategoryById(const QString& categoryId) const;
    QString getCategoryName(const QString& categoryId) const;
    QString generateNextExpenseId() const;
    QString getStorageFilePath() const;

    // --- 2. Cập nhật dữ liệu (Tự động kiểm tra, lưu JSON & emit dataChanged()) ---
    bool addExpense(const Expense& expense);
    bool updateExpense(const Expense& expense);
    bool removeExpense(const QString& expenseId);
    bool addCategory(const Category& category);
    bool removeCategory(const QString& categoryId);
    void updateSettings(const AppSettings& settings);

    // --- 3. Sao lưu & dữ liệu mẫu (dùng cho Tab 5 - Cá nhân & cài đặt) ---
    bool exportToJsonFile(const QString& filePath) const;
    bool importFromJsonFile(const QString& filePath);
    void resetToSeedData();

signals:
    void dataChanged();

private:
    bool loadFromJsonFile(const QString& filePath);
    bool saveToJsonFile(const QString& filePath) const;
    void buildDefaultCategories();
    void buildSeedData();
    bool hasCategoryId(const QString& categoryId) const;
    bool isCategoryUsedByExpenses(const QString& categoryId) const;
    void sortExpensesDescending();

    QString m_storageFilePath;
    QVector<Expense> m_expenses;
    QVector<Category> m_categories;
    AppSettings m_settings;
};
