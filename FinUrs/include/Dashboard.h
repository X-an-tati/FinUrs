
#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <QWidget>
#include <QLabel>
#include <QTableWidget>
#include "Database.h"

class Dashboard : public QWidget {
private:
    Database& database;

    QLabel* balanceLabel;
    QLabel* incomeLabel;
    QLabel* expenseLabel;
    QLabel* countLabel;

    QTableWidget* categoryTable;

    QString formatMoney(qint64 amount) const;

public:
    explicit Dashboard(
        Database& database,
        QWidget* parent = nullptr
    );

    void refreshData();
};

#endif
