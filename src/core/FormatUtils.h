#pragma once

#include <QDate>
#include <QString>

class FormatUtils {
public:
    FormatUtils() = delete;

    static QString formatCurrency(double amount, const QString& currency = QStringLiteral("VND"));
    static QString formatDate(const QDate& date);
    static QString formatMonthYear(int year, int month);
};
