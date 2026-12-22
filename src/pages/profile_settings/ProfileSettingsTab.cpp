#include "pages/profile_settings/ProfileSettingsTab.h"

#include "core/ExpenseStore.h"
#include "core/FormatUtils.h"

#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace {

QFrame* createOwnerBanner(const QString& text, QWidget* parent) {
    auto* bannerFrame = new QFrame(parent);
    bannerFrame->setObjectName(QStringLiteral("ownerBanner"));
    bannerFrame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto* layout = new QHBoxLayout(bannerFrame);
    layout->setContentsMargins(10, 6, 10, 6);

    auto* label = new QLabel(text, bannerFrame);
    label->setObjectName(QStringLiteral("ownerText"));
    label->setWordWrap(true);
    layout->addWidget(label);
    return bannerFrame;
}

QFrame* createPlaceholderFrame(const QString& title, QLabel** outDescLabel, int minHeight, QWidget* parent) {
    auto* frame = new QFrame(parent);
    frame->setObjectName(QStringLiteral("placeholderBox"));
    frame->setMinimumHeight(minHeight);
    frame->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);

    auto* layout = new QVBoxLayout(frame);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(4);

    auto* titleLabel = new QLabel(title, frame);
    titleLabel->setObjectName(QStringLiteral("placeholderTitle"));
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setWordWrap(true);

    auto* descLabel = new QLabel(frame);
    descLabel->setObjectName(QStringLiteral("placeholderDesc"));
    descLabel->setAlignment(Qt::AlignCenter);
    descLabel->setWordWrap(true);

    layout->addStretch(1);
    layout->addWidget(titleLabel);
    layout->addWidget(descLabel);
    layout->addStretch(1);

    if (outDescLabel) {
        *outDescLabel = descLabel;
    }
    return frame;
}

} // namespace

ProfileSettingsTab::ProfileSettingsTab(ExpenseStore* store, QWidget* parent)
    : BaseTabPage(store, parent) {
    setupUi();
    setupConnections();
    refreshData();
}

void ProfileSettingsTab::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN, DEFAULT_MARGIN);
    mainLayout->setSpacing(DEFAULT_SPACING);

    mainLayout->addWidget(createOwnerBanner(
        QStringLiteral("Thành viên 5  |  Thư mục: src/pages/profile_settings/  |  Nhánh Git: feature/05-profile-settings  |  Class: ProfileSettingsTab"),
        this));

    auto* gridLayout = new QGridLayout();
    gridLayout->setSpacing(DEFAULT_SPACING);

    auto* profileGroup = new QGroupBox(QStringLiteral("Hồ sơ cá nhân"), this);
    auto* profileLayout = new QVBoxLayout(profileGroup);
    profileLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 5] Form QFormLayout — Hồ sơ người dùng"),
        &m_profilePlaceholderLabel,
        180,
        profileGroup));

    auto* budgetGroup = new QGroupBox(QStringLiteral("Thiết lập Ngân sách && Tiền tệ"), this);
    auto* budgetLayout = new QVBoxLayout(budgetGroup);
    budgetLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 5] Form QFormLayout — Ngân sách & Tiền tệ"),
        &m_budgetPlaceholderLabel,
        180,
        budgetGroup));

    auto* categoryGroup = new QGroupBox(QStringLiteral("Quản lý Danh mục chi tiêu"), this);
    auto* categoryLayout = new QVBoxLayout(categoryGroup);
    categoryLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 5] QListWidget + Thêm / Xóa danh mục tùy chỉnh"),
        &m_categoryPlaceholderLabel,
        180,
        categoryGroup));

    auto* backupGroup = new QGroupBox(QStringLiteral("Sao lưu && Dữ liệu mẫu JSON"), this);
    auto* backupLayout = new QVBoxLayout(backupGroup);
    backupLayout->addWidget(createPlaceholderFrame(
        QStringLiteral("[TODO Thành viên 5] Xuất JSON / Nhập JSON / Khôi phục dữ liệu mẫu"),
        &m_backupPlaceholderLabel,
        180,
        backupGroup));

    gridLayout->addWidget(profileGroup, 0, 0);
    gridLayout->addWidget(budgetGroup, 0, 1);
    gridLayout->addWidget(categoryGroup, 1, 0);
    gridLayout->addWidget(backupGroup, 1, 1);
    gridLayout->setRowStretch(0, 1);
    gridLayout->setRowStretch(1, 1);
    gridLayout->setColumnStretch(0, 1);
    gridLayout->setColumnStretch(1, 1);

    mainLayout->addLayout(gridLayout, 1);
}

void ProfileSettingsTab::setupConnections() {
    // TODO (Thành viên 5): Kết nối nút Lưu hồ sơ, Áp dụng cài đặt, Thêm/Xóa danh mục và Xuất/Nhập JSON.
}

void ProfileSettingsTab::refreshData() {
    if (!m_store) {
        return;
    }

    const AppSettings& settings = m_store->getSettings();
    const UserProfile& profile = settings.getProfile();
    const QString currency = settings.getCurrency();

    m_profilePlaceholderLabel->setText(QStringLiteral(
        "Dữ liệu hiện tại:\n"
        "• Họ tên: %1\n"
        "• Email/MSSV: %2\n"
        "• Mục tiêu: %3\n\n"
        "Lưu bằng m_store->updateSettings(...) để Header tự cập nhật.")
        .arg(profile.getFullName())
        .arg(profile.getStudentIdOrEmail())
        .arg(profile.getSavingsGoalNote()));

    m_budgetPlaceholderLabel->setText(QStringLiteral(
        "Dữ liệu hiện tại:\n"
        "• Ngân sách tháng: %1\n"
        "• Ngưỡng cảnh báo: %2%\n"
        "• Đơn vị tiền tệ: %3\n\n"
        "Thay bằng QDoubleSpinBox, QSpinBox, QComboBox (VND / USD).")
        .arg(FormatUtils::formatCurrency(settings.getMonthlyBudget(), currency))
        .arg(settings.getWarningThresholdPercent())
        .arg(currency));

    m_categoryPlaceholderLabel->setText(QStringLiteral(
        "Đang có %1 danh mục trong ExpenseStore (8 mặc định được bảo vệ không cho xóa).\n\n"
        "Gợi ý API: addCategory(...) và removeCategory(...) (tự chặn nếu đang có giao dịch).")
        .arg(m_store->getCategories().size()));

    m_backupPlaceholderLabel->setText(QStringLiteral(
        "Đường dẫn dữ liệu cục bộ:\n%1\n\n"
        "Gợi ý API: exportToJsonFile(), importFromJsonFile(), resetToSeedData().")
        .arg(m_store->getStorageFilePath()));
}
