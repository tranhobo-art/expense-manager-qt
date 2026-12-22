#include "app/MainWindow.h"
#include "core/ExpenseStore.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include <iostream>

namespace {

QString resolveDataFilePath() {
    const QDir currentDir = QDir::current();
    if (currentDir.exists(QStringLiteral("CMakeLists.txt"))) {
        return currentDir.filePath(QStringLiteral("data/expenses_data.json"));
    }

    QDir appParentDir(QCoreApplication::applicationDirPath());
    if (appParentDir.cdUp() && appParentDir.exists(QStringLiteral("CMakeLists.txt"))) {
        return appParentDir.filePath(QStringLiteral("data/expenses_data.json"));
    }

    return QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("data/expenses_data.json"));
}

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ExpenseManager"));
    app.setApplicationVersion(QStringLiteral("1.0.0"));

    const QString dataFilePath = resolveDataFilePath();
    ExpenseStore store(dataFilePath);

    MainWindow window(&store);
    window.show();

    const QStringList args = app.arguments();
    if (args.contains(QStringLiteral("--smoke-test"))) {
        const int tabCount = window.getTabCount();
        for (int i = 0; i < tabCount; ++i) {
            window.setCurrentTabIndex(i);
            QApplication::processEvents();
        }

        const bool hasDataFile = QFileInfo::exists(dataFilePath);
        const bool hasCategories = store.getCategories().size() >= 8;
        const bool hasExpenses = !store.getAllExpenses().isEmpty();

        if (!hasDataFile || !hasCategories || !hasExpenses || tabCount != 5) {
            std::cerr << "Smoke test failed: "
                      << "file=" << hasDataFile
                      << " categories=" << store.getCategories().size()
                      << " expenses=" << store.getAllExpenses().size()
                      << " tabs=" << tabCount << std::endl;
            return 1;
        }

        std::cout << "Smoke test passed: tabs=" << tabCount
                  << " categories=" << store.getCategories().size()
                  << " expenses=" << store.getAllExpenses().size()
                  << " dataFile=" << dataFilePath.toStdString() << std::endl;
        return 0;
    }

    return app.exec();
}
