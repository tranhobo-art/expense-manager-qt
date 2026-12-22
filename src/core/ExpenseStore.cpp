#include "core/ExpenseStore.h"

#include <QDate>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <algorithm>
#include <utility>

namespace {

constexpr int SEED_MONTH_COUNT = 4;

struct SeedItemTemplate {
    int dayOfMonth;
    const char* categoryId;
    double amount;
    const char* note;
};

} // namespace

ExpenseStore::ExpenseStore(const QString& storageFilePath, QObject* parent)
    : QObject(parent),
      m_storageFilePath(storageFilePath) {
    if (!loadFromJsonFile(m_storageFilePath)) {
        buildSeedData();
        saveToJsonFile(m_storageFilePath);
    }
}

QVector<Expense> ExpenseStore::getAllExpenses() const {
    return m_expenses;
}

QVector<Expense> ExpenseStore::getExpensesByMonth(int year, int month) const {
    QVector<Expense> filtered;
    for (const Expense& expense : std::as_const(m_expenses)) {
        const QDate date = expense.getDate();
        if (date.isValid() && date.year() == year && date.month() == month) {
            filtered.append(expense);
        }
    }
    return filtered;
}

QVector<Category> ExpenseStore::getCategories() const {
    return m_categories;
}

double ExpenseStore::getTotalSpentForMonth(int year, int month) const {
    double total = 0.0;
    for (const Expense& expense : std::as_const(m_expenses)) {
        const QDate date = expense.getDate();
        if (date.isValid() && date.year() == year && date.month() == month) {
            total += expense.getAmount();
        }
    }
    return total;
}

QMap<QString, double> ExpenseStore::getCategoryTotalsForMonth(int year, int month) const {
    QMap<QString, double> totals;
    for (const Expense& expense : std::as_const(m_expenses)) {
        const QDate date = expense.getDate();
        if (date.isValid() && date.year() == year && date.month() == month) {
            totals[expense.getCategoryId()] += expense.getAmount();
        }
    }
    return totals;
}

const AppSettings& ExpenseStore::getSettings() const {
    return m_settings;
}

Category ExpenseStore::findCategoryById(const QString& categoryId) const {
    const QString target = categoryId.trimmed();
    for (const Category& category : std::as_const(m_categories)) {
        if (category.getId() == target) {
            return category;
        }
    }
    return Category();
}

QString ExpenseStore::getCategoryName(const QString& categoryId) const {
    const Category category = findCategoryById(categoryId);
    return category.isValid() ? category.getName() : QStringLiteral("Không xác định");
}

QString ExpenseStore::generateNextExpenseId() const {
    int maxIndex = 0;
    for (const Expense& expense : std::as_const(m_expenses)) {
        const QString id = expense.getId();
        if (id.startsWith(QStringLiteral("EXP-"))) {
            bool ok = false;
            const int parsed = id.mid(4).toInt(&ok);
            if (ok && parsed > maxIndex) {
                maxIndex = parsed;
            }
        }
    }
    return QStringLiteral("EXP-%1").arg(maxIndex + 1, 4, 10, QLatin1Char('0'));
}

QString ExpenseStore::getStorageFilePath() const {
    return m_storageFilePath;
}

bool ExpenseStore::addExpense(const Expense& expense) {
    Expense newExpense = expense;
    if (newExpense.getId().trimmed().isEmpty()) {
        newExpense.setId(generateNextExpenseId());
    }
    if (!newExpense.isValid() || !hasCategoryId(newExpense.getCategoryId())) {
        return false;
    }

    for (const Expense& existing : std::as_const(m_expenses)) {
        if (existing.getId() == newExpense.getId()) {
            return false;
        }
    }

    m_expenses.append(newExpense);
    sortExpensesDescending();
    saveToJsonFile(m_storageFilePath);
    emit dataChanged();
    return true;
}

bool ExpenseStore::updateExpense(const Expense& expense) {
    if (!expense.isValid() || expense.getId().trimmed().isEmpty() || !hasCategoryId(expense.getCategoryId())) {
        return false;
    }

    for (int i = 0; i < m_expenses.size(); ++i) {
        if (m_expenses[i].getId() == expense.getId()) {
            m_expenses[i] = expense;
            sortExpensesDescending();
            saveToJsonFile(m_storageFilePath);
            emit dataChanged();
            return true;
        }
    }
    return false;
}

bool ExpenseStore::removeExpense(const QString& expenseId) {
    const QString targetId = expenseId.trimmed();
    for (int i = 0; i < m_expenses.size(); ++i) {
        if (m_expenses[i].getId() == targetId) {
            m_expenses.removeAt(i);
            saveToJsonFile(m_storageFilePath);
            emit dataChanged();
            return true;
        }
    }
    return false;
}

bool ExpenseStore::addCategory(const Category& category) {
    if (!category.isValid() || hasCategoryId(category.getId())) {
        return false;
    }

    Category newCategory = category;
    if (newCategory.getColorHex().trimmed().isEmpty()) {
        newCategory.setColorHex(QStringLiteral("#64748B"));
    }

    m_categories.append(newCategory);
    saveToJsonFile(m_storageFilePath);
    emit dataChanged();
    return true;
}

bool ExpenseStore::removeCategory(const QString& categoryId) {
    const QString targetId = categoryId.trimmed();
    for (int i = 0; i < m_categories.size(); ++i) {
        if (m_categories[i].getId() == targetId) {
            if (m_categories[i].isDefault() || isCategoryUsedByExpenses(targetId)) {
                return false;
            }
            m_categories.removeAt(i);
            saveToJsonFile(m_storageFilePath);
            emit dataChanged();
            return true;
        }
    }
    return false;
}

void ExpenseStore::updateSettings(const AppSettings& settings) {
    m_settings = settings;
    saveToJsonFile(m_storageFilePath);
    emit dataChanged();
}

bool ExpenseStore::exportToJsonFile(const QString& filePath) const {
    return saveToJsonFile(filePath);
}

bool ExpenseStore::importFromJsonFile(const QString& filePath) {
    if (!loadFromJsonFile(filePath)) {
        return false;
    }
    saveToJsonFile(m_storageFilePath);
    emit dataChanged();
    return true;
}

void ExpenseStore::resetToSeedData() {
    buildSeedData();
    saveToJsonFile(m_storageFilePath);
    emit dataChanged();
}

bool ExpenseStore::loadFromJsonFile(const QString& filePath) {
    QFile file(filePath);
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }

    const QJsonObject root = doc.object();

    // Load settings
    AppSettings loadedSettings;
    if (root.contains(QStringLiteral("settings")) && root.value(QStringLiteral("settings")).isObject()) {
        const QJsonObject settingsObj = root.value(QStringLiteral("settings")).toObject();
        loadedSettings.setMonthlyBudget(settingsObj.value(QStringLiteral("monthlyBudget")).toDouble(AppSettings::DEFAULT_MONTHLY_BUDGET));
        loadedSettings.setWarningThresholdPercent(settingsObj.value(QStringLiteral("warningThresholdPercent")).toInt(AppSettings::DEFAULT_WARNING_PERCENT));
        loadedSettings.setCurrency(settingsObj.value(QStringLiteral("currency")).toString(QStringLiteral("VND")));

        if (settingsObj.contains(QStringLiteral("profile")) && settingsObj.value(QStringLiteral("profile")).isObject()) {
            const QJsonObject profileObj = settingsObj.value(QStringLiteral("profile")).toObject();
            UserProfile profile;
            profile.setFullName(profileObj.value(QStringLiteral("fullName")).toString(profile.getFullName()));
            profile.setStudentIdOrEmail(profileObj.value(QStringLiteral("studentIdOrEmail")).toString(profile.getStudentIdOrEmail()));
            profile.setSavingsGoalNote(profileObj.value(QStringLiteral("savingsGoalNote")).toString(profile.getSavingsGoalNote()));
            loadedSettings.setProfile(profile);
        }
    }

    // Load categories
    QVector<Category> loadedCategories;
    const QJsonArray categoriesArray = root.value(QStringLiteral("categories")).toArray();
    for (const QJsonValue& value : categoriesArray) {
        if (!value.isObject()) {
            continue;
        }
        const QJsonObject obj = value.toObject();
        const Category category(
            obj.value(QStringLiteral("id")).toString(),
            obj.value(QStringLiteral("name")).toString(),
            obj.value(QStringLiteral("colorHex")).toString(QStringLiteral("#64748B")),
            obj.value(QStringLiteral("isDefault")).toBool(false)
        );
        if (category.isValid()) {
            loadedCategories.append(category);
        }
    }

    // Load expenses
    QVector<Expense> loadedExpenses;
    const QJsonArray expensesArray = root.value(QStringLiteral("expenses")).toArray();
    for (const QJsonValue& value : expensesArray) {
        if (!value.isObject()) {
            continue;
        }
        const QJsonObject obj = value.toObject();
        const QDate date = QDate::fromString(obj.value(QStringLiteral("date")).toString(), Qt::ISODate);
        const Expense expense(
            obj.value(QStringLiteral("id")).toString(),
            date,
            obj.value(QStringLiteral("categoryId")).toString(),
            obj.value(QStringLiteral("amount")).toDouble(),
            obj.value(QStringLiteral("note")).toString()
        );
        if (expense.isValid()) {
            loadedExpenses.append(expense);
        }
    }

    if (loadedCategories.isEmpty()) {
        return false;
    }

    m_settings = loadedSettings;
    m_categories = loadedCategories;
    m_expenses = loadedExpenses;
    sortExpensesDescending();
    return true;
}

bool ExpenseStore::saveToJsonFile(const QString& filePath) const {
    const QFileInfo fileInfo(filePath);
    if (!fileInfo.dir().exists() && !fileInfo.dir().mkpath(QStringLiteral("."))) {
        return false;
    }

    QJsonObject profileObj;
    profileObj.insert(QStringLiteral("fullName"), m_settings.getProfile().getFullName());
    profileObj.insert(QStringLiteral("studentIdOrEmail"), m_settings.getProfile().getStudentIdOrEmail());
    profileObj.insert(QStringLiteral("savingsGoalNote"), m_settings.getProfile().getSavingsGoalNote());

    QJsonObject settingsObj;
    settingsObj.insert(QStringLiteral("profile"), profileObj);
    settingsObj.insert(QStringLiteral("monthlyBudget"), m_settings.getMonthlyBudget());
    settingsObj.insert(QStringLiteral("warningThresholdPercent"), m_settings.getWarningThresholdPercent());
    settingsObj.insert(QStringLiteral("currency"), m_settings.getCurrency());

    QJsonArray categoriesArray;
    for (const Category& category : std::as_const(m_categories)) {
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), category.getId());
        obj.insert(QStringLiteral("name"), category.getName());
        obj.insert(QStringLiteral("colorHex"), category.getColorHex());
        obj.insert(QStringLiteral("isDefault"), category.isDefault());
        categoriesArray.append(obj);
    }

    QJsonArray expensesArray;
    for (const Expense& expense : std::as_const(m_expenses)) {
        QJsonObject obj;
        obj.insert(QStringLiteral("id"), expense.getId());
        obj.insert(QStringLiteral("date"), expense.getDate().toString(Qt::ISODate));
        obj.insert(QStringLiteral("categoryId"), expense.getCategoryId());
        obj.insert(QStringLiteral("amount"), expense.getAmount());
        obj.insert(QStringLiteral("note"), expense.getNote());
        expensesArray.append(obj);
    }

    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("settings"), settingsObj);
    root.insert(QStringLiteral("categories"), categoriesArray);
    root.insert(QStringLiteral("expenses"), expensesArray);

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

void ExpenseStore::buildDefaultCategories() {
    m_categories = {
        Category(QStringLiteral("food"), QStringLiteral("Ăn uống"), QStringLiteral("#EF4444"), true),
        Category(QStringLiteral("transport"), QStringLiteral("Di chuyển"), QStringLiteral("#F59E0B"), true),
        Category(QStringLiteral("shopping"), QStringLiteral("Mua sắm"), QStringLiteral("#8B5CF6"), true),
        Category(QStringLiteral("bills"), QStringLiteral("Hóa đơn & Tiện ích"), QStringLiteral("#3B82F6"), true),
        Category(QStringLiteral("entertainment"), QStringLiteral("Giải trí"), QStringLiteral("#EC4899"), true),
        Category(QStringLiteral("education"), QStringLiteral("Học tập"), QStringLiteral("#10B981"), true),
        Category(QStringLiteral("health"), QStringLiteral("Sức khỏe"), QStringLiteral("#14B8A6"), true),
        Category(QStringLiteral("other"), QStringLiteral("Khác"), QStringLiteral("#64748B"), true)
    };
}

void ExpenseStore::buildSeedData() {
    m_settings = AppSettings();
    buildDefaultCategories();
    m_expenses.clear();

    const SeedItemTemplate templates[12] = {
        {1,  "bills",         1200000.0, "Tiền điện, nước và internet tháng"},
        {3,  "food",           185000.0, "Đi chợ nấu ăn đầu tuần"},
        {5,  "transport",       95000.0, "Đổ xăng xe máy đi học"},
        {7,  "education",      240000.0, "Sách bài tập và giáo trình C++"},
        {9,  "food",           145000.0, "Cơm trưa và cà phê cùng nhóm"},
        {11, "entertainment",  160000.0, "Xem phim cuối tuần"},
        {13, "shopping",       320000.0, "Mua áo thun và phụ kiện học tập"},
        {15, "health",         130000.0, "Mua thuốc cảm và vitamin C"},
        {17, "food",           210000.0, "Ăn tối liên hoan nhóm đồ án"},
        {19, "transport",       80000.0, "Gửi xe và vé xe buýt"},
        {22, "bills",          150000.0, "Nạp cước điện thoại và 4G"},
        {25, "other",          110000.0, "In ấn tài liệu và chi phí phát sinh"}
    };

    const double monthMultipliers[SEED_MONTH_COUNT] = {0.86, 1.05, 0.94, 1.00};
    const QDate today = QDate::currentDate();
    int counter = 1;

    for (int m = 0; m < SEED_MONTH_COUNT; ++m) {
        const int monthsAgo = (SEED_MONTH_COUNT - 1) - m;
        const QDate refDate = today.addMonths(-monthsAgo);
        const int maxDay = (monthsAgo == 0) ? today.day() : refDate.daysInMonth();
        const double factor = monthMultipliers[m];

        for (int i = 0; i < 12; ++i) {
            const SeedItemTemplate& item = templates[i];
            int day = item.dayOfMonth;
            if (monthsAgo == 0 && maxDay > 0) {
                day = std::min(maxDay, std::max(1, (item.dayOfMonth * maxDay) / 26));
            } else {
                day = std::min(day, refDate.daysInMonth());
            }

            const QDate expenseDate(refDate.year(), refDate.month(), day);
            const double roundedAmount = std::max(10000.0, std::llround((item.amount * factor) / 5000.0) * 5000.0);
            const QString id = QStringLiteral("EXP-%1").arg(counter++, 4, 10, QLatin1Char('0'));

            m_expenses.append(Expense(
                id,
                expenseDate,
                QString::fromLatin1(item.categoryId),
                roundedAmount,
                QString::fromUtf8(item.note)
            ));
        }
    }

    sortExpensesDescending();
}

bool ExpenseStore::hasCategoryId(const QString& categoryId) const {
    const QString target = categoryId.trimmed();
    for (const Category& category : std::as_const(m_categories)) {
        if (category.getId() == target) {
            return true;
        }
    }
    return false;
}

bool ExpenseStore::isCategoryUsedByExpenses(const QString& categoryId) const {
    const QString target = categoryId.trimmed();
    for (const Expense& expense : std::as_const(m_expenses)) {
        if (expense.getCategoryId() == target) {
            return true;
        }
    }
    return false;
}

void ExpenseStore::sortExpensesDescending() {
    std::sort(m_expenses.begin(), m_expenses.end(), [](const Expense& a, const Expense& b) {
        if (a.getDate() != b.getDate()) {
            return a.getDate() > b.getDate();
        }
        return a.getId() > b.getId();
    });
}
