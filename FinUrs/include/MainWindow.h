
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>
#include <QTableWidget>
#include <QStackedWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QCheckBox>
#include <QProgressBar>
#include <QSettings>
#include <QPushButton>
#include <QMap>

#include "Database.h"

class FinanceChart;

class MainWindow : public QMainWindow {
private:
    Database& database;
    QSettings settings;

    QStackedWidget* pages = nullptr;

    QLabel* balanceLabel = nullptr;
    QLabel* incomeLabel = nullptr;
    QLabel* expenseLabel = nullptr;
    QLabel* countLabel = nullptr;

    QTableWidget* recentTable = nullptr;
    QTableWidget* transactionTable = nullptr;

    QLineEdit* searchInput = nullptr;
    QComboBox* typeFilter = nullptr;
    QComboBox* categoryFilter = nullptr;

    QCheckBox* dateFilter = nullptr;
    QDateEdit* dateFrom = nullptr;
    QDateEdit* dateTo = nullptr;

    QLabel* filteredTotal = nullptr;

    QDateEdit* analyticsMonth = nullptr;

    QLabel* analyticsIncome = nullptr;
    QLabel* analyticsExpense = nullptr;
    QLabel* analyticsSavings = nullptr;
    QLabel* analyticsAverage = nullptr;
    QLabel* topCategory = nullptr;

    FinanceChart* pieChart = nullptr;
    FinanceChart* barChart = nullptr;

    QDateEdit* budgetMonth = nullptr;
    QLineEdit* budgetInput = nullptr;
    QProgressBar* budgetProgress = nullptr;

    QLabel* budgetSpent = nullptr;
    QLabel* budgetRemaining = nullptr;
    QLabel* budgetStatus = nullptr;

    QDateEdit* reportFrom = nullptr;
    QDateEdit* reportTo = nullptr;
    QTableWidget* reportTable = nullptr;
    QLabel* reportSummary = nullptr;

    QComboBox* themeSelector = nullptr;

    bool darkTheme = true;

    void setupUI();
    void setupStyles();

    QWidget* createDashboardPage();
    QWidget* createTransactionsPage();
    QWidget* createAnalyticsPage();
    QWidget* createBudgetPage();
    QWidget* createReportsPage();
    QWidget* createSettingsPage();

    QWidget* createCard(
        const QString& title,
        QLabel*& value,
        const QString& color
    );

    QTableWidget* createTransactionTable();

    void fillTable(
        QTableWidget* table,
        const QList<Transaction>& transactions
    );

    void refreshData();
    void refreshDashboard();
    void refreshAnalytics();
    void refreshBudget();
    void refreshCategories();

    void applyFilters();

    void addTransaction();
    void editTransaction();
    void deleteTransaction();

    void saveBudget();
    void loadBudget();

    void generateReport();
    void exportCSV();

    QList<Transaction> getReportTransactions() const;

    QString formatMoney(qint64 amount) const;
    QString budgetKey() const;

public:
    explicit MainWindow(
        Database& database,
        QWidget* parent = nullptr
    );
};

#endif
