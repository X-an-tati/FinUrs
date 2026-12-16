
#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QList>
#include "Transaction.h"

class Database {
private:
    QSqlDatabase db;
    QString connectionName;

public:
    explicit Database(const QString& filename = QString());
    static QString defaultPath();
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    bool connect();
    bool createTables();

    bool addTransaction(const Transaction& transaction);
    bool updateTransaction(const Transaction& transaction);
    bool deleteTransaction(int id);

    QList<Transaction> getTransactions() const;

    qint64 getTotalIncome() const;
    qint64 getTotalExpense() const;
    qint64 getBalance() const;
};

#endif
