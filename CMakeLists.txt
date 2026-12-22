cmake_minimum_required(VERSION 3.16)
project(ExpenseManager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Charts)

set(PROJECT_SOURCES
    src/main.cpp

    # Application Shell (Team Leader)
    src/app/MainWindow.h
    src/app/MainWindow.cpp

    # Shared Core OOP Layer (Team Leader)
    src/core/Models.h
    src/core/BaseTabPage.h
    src/core/FormatUtils.h
    src/core/FormatUtils.cpp
    src/core/ExpenseStore.h
    src/core/ExpenseStore.cpp

    # 5 Independent Member Tabs (Each member edits only their folder)
    src/pages/overview/OverviewTab.h
    src/pages/overview/OverviewTab.cpp

    src/pages/category_stats/CategoryStatsTab.h
    src/pages/category_stats/CategoryStatsTab.cpp

    src/pages/history/HistoryTab.h
    src/pages/history/HistoryTab.cpp

    src/pages/month_compare/MonthCompareTab.h
    src/pages/month_compare/MonthCompareTab.cpp

    src/pages/profile_settings/ProfileSettingsTab.h
    src/pages/profile_settings/ProfileSettingsTab.cpp
)

add_executable(ExpenseManager ${PROJECT_SOURCES})

target_include_directories(ExpenseManager PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(ExpenseManager PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Charts
)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ExpenseManager PRIVATE
        -Wall
        -Wextra
        -finput-charset=UTF-8
        -fexec-charset=UTF-8
    )
endif()
