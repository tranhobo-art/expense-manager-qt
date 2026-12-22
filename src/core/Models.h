#pragma once

#include <QDate>
#include <QString>
#include <algorithm>

class Expense {
public:
    Expense() = default;

    Expense(const QString& id,
            const QDate& date,
            const QString& categoryId,
            double amount,
            const QString& note = QString())
        : m_id(id),
          m_date(date),
          m_categoryId(categoryId),
          m_amount(amount),
          m_note(note) {}

    QString getId() const { return m_id; }
    QDate getDate() const { return m_date; }
    QString getCategoryId() const { return m_categoryId; }
    double getAmount() const { return m_amount; }
    QString getNote() const { return m_note; }

    bool isValid() const {
        return m_date.isValid() && !m_categoryId.trimmed().isEmpty() && m_amount > 0.0;
    }

    void setId(const QString& id) { m_id = id.trimmed(); }
    void setDate(const QDate& date) { m_date = date; }
    void setCategoryId(const QString& categoryId) { m_categoryId = categoryId.trimmed(); }
    void setAmount(double amount) { m_amount = amount; }
    void setNote(const QString& note) { m_note = note.trimmed(); }

private:
    QString m_id;
    QDate m_date;
    QString m_categoryId;
    double m_amount = 0.0;
    QString m_note;
};

class Category {
public:
    Category() = default;

    Category(const QString& id,
             const QString& name,
             const QString& colorHex,
             bool isDefault = false)
        : m_id(id),
          m_name(name),
          m_colorHex(colorHex),
          m_isDefault(isDefault) {}

    QString getId() const { return m_id; }
    QString getName() const { return m_name; }
    QString getColorHex() const { return m_colorHex; }
    bool isDefault() const { return m_isDefault; }

    bool isValid() const {
        return !m_id.trimmed().isEmpty() && !m_name.trimmed().isEmpty();
    }

    void setId(const QString& id) { m_id = id.trimmed(); }
    void setName(const QString& name) { m_name = name.trimmed(); }
    void setColorHex(const QString& colorHex) { m_colorHex = colorHex.trimmed(); }
    void setIsDefault(bool isDefault) { m_isDefault = isDefault; }

private:
    QString m_id;
    QString m_name;
    QString m_colorHex;
    bool m_isDefault = false;
};

class UserProfile {
public:
    UserProfile() = default;

    UserProfile(const QString& fullName,
                const QString& studentIdOrEmail,
                const QString& savingsGoalNote)
        : m_fullName(fullName),
          m_studentIdOrEmail(studentIdOrEmail),
          m_savingsGoalNote(savingsGoalNote) {}

    QString getFullName() const { return m_fullName; }
    QString getStudentIdOrEmail() const { return m_studentIdOrEmail; }
    QString getSavingsGoalNote() const { return m_savingsGoalNote; }

    void setFullName(const QString& fullName) { m_fullName = fullName.trimmed(); }
    void setStudentIdOrEmail(const QString& studentIdOrEmail) { m_studentIdOrEmail = studentIdOrEmail.trimmed(); }
    void setSavingsGoalNote(const QString& savingsGoalNote) { m_savingsGoalNote = savingsGoalNote.trimmed(); }

private:
    QString m_fullName = QStringLiteral("Sinh viên Nhóm Qt6");
    QString m_studentIdOrEmail = QStringLiteral("sv.nhom5@university.edu.vn");
    QString m_savingsGoalNote = QStringLiteral("Tiết kiệm 1.500.000 VNĐ/tháng cho quỹ dự phòng");
};

class AppSettings {
public:
    static constexpr int DEFAULT_WARNING_PERCENT = 80;
    static constexpr double DEFAULT_MONTHLY_BUDGET = 5000000.0;

    AppSettings() = default;

    const UserProfile& getProfile() const { return m_profile; }
    double getMonthlyBudget() const { return m_monthlyBudget; }
    int getWarningThresholdPercent() const { return m_warningThresholdPercent; }
    QString getCurrency() const { return m_currency; }

    void setProfile(const UserProfile& profile) { m_profile = profile; }

    void setMonthlyBudget(double monthlyBudget) {
        m_monthlyBudget = std::max(0.0, monthlyBudget);
    }

    void setWarningThresholdPercent(int warningThresholdPercent) {
        m_warningThresholdPercent = std::clamp(warningThresholdPercent, 1, 100);
    }

    void setCurrency(const QString& currency) {
        const QString normalized = currency.trimmed().toUpper();
        m_currency = (normalized == QStringLiteral("USD")) ? QStringLiteral("USD") : QStringLiteral("VND");
    }

private:
    UserProfile m_profile;
    double m_monthlyBudget = DEFAULT_MONTHLY_BUDGET;
    int m_warningThresholdPercent = DEFAULT_WARNING_PERCENT;
    QString m_currency = QStringLiteral("VND");
};
