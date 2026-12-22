#include "core/FormatUtils.h"

#include <cmath>

namespace {

QString groupThousands(qint64 value, QChar separator) {
    QString digits = QString::number(value);
    for (int pos = digits.length() - 3; pos > 0; pos -= 3) {
        digits.insert(pos, separator);
    }
    return digits;
}

} // namespace

QString FormatUtils::formatCurrency(double amount, const QString& currency) {
    const bool isNegative = amount < 0.0;
    const double absAmount = std::abs(amount);
    const QString normalized = currency.trimmed().toUpper();

    if (normalized == QStringLiteral("USD")) {
        const qint64 totalCents = static_cast<qint64>(std::llround(absAmount * 100.0));
        const qint64 dollars = totalCents / 100;
        const qint64 cents = totalCents % 100;
        const QString formatted = QStringLiteral("$%1.%2")
            .arg(groupThousands(dollars, QLatin1Char(',')))
            .arg(cents, 2, 10, QLatin1Char('0'));
        return isNegative ? QStringLiteral("-%1").arg(formatted) : formatted;
    }

    const qint64 roundedVnd = static_cast<qint64>(std::llround(absAmount));
    const QString formatted = QStringLiteral("%1 VNĐ").arg(groupThousands(roundedVnd, QLatin1Char('.')));
    return isNegative ? QStringLiteral("-%1").arg(formatted) : formatted;
}

QString FormatUtils::formatDate(const QDate& date) {
    if (!date.isValid()) {
        return QStringLiteral("--/--/----");
    }
    return date.toString(QStringLiteral("dd/MM/yyyy"));
}

QString FormatUtils::formatMonthYear(int year, int month) {
    return QStringLiteral("Tháng %1/%2")
        .arg(month, 2, 10, QLatin1Char('0'))
        .arg(year);
}
