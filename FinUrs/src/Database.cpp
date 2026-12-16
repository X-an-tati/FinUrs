
#include "Database.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QUuid>

QString Database::defaultPath() {
    const QString directory =
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty()) {
        return QString();
    }
    return QDir(directory).filePath("FinUrs.db");
}

Database::Database(const QString& filename)
    : connectionName(QUuid::createUuid().toString(QUuid::WithoutBraces)) {
    db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    db.setDatabaseName(filename.isEmpty() ? defaultPath() : filename);
}

Database::~Database() {
    db.close();
    db = QSqlDatabase();
    QSqlDatabase::removeDatabase(connectionName);
}

bool Database::connect() {
    const QString filename = db.databaseName();
    if (filename.isEmpty() ||
        (filename != ":memory:" &&
         !QDir().mkpath(QFileInfo(filename).absolutePath()))) {
        qWarning() << "Cannot create database directory:" << filename;
        return false;
    }
    if (!db.open()) {
        qDebug() << db.lastError().text();
        return false;
    }

    qDebug() << "Database connected successfully!";
    return true;
}

bool Database::createTables() {
    QSqlQuery query(db);

    bool success = query.exec(R"(
        CREATE TABLE IF NOT EXISTS transactions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            type TEXT NOT NULL
                CHECK(type IN ('income', 'expense')),
            category TEXT NOT NULL,
            amount INTEGER NOT NULL CHECK(amount > 0),
            date TEXT NOT NULL,
            description TEXT
        )
    )");

    if (!success) {
        qDebug() << query.lastError().text();
        return false;
    }

    qDebug() << "Tables created successfully!";
    return true;
}

bool Database::addTransaction(const Transaction& t) {
    if (!t.isValid()) {
        qDebug() << "Invalid transaction!";
        return false;
    }

    QSqlQuery query(db);

    query.prepare(R"(
        INSERT INTO transactions
        (type, category, amount, date, description)
        VALUES
        (:type, :category, :amount, :date, :description)
    )");

    query.bindValue(":type", t.type);
    query.bindValue(":category", t.category);
    query.bindValue(":amount", t.amount);
    query.bindValue(":date", t.date.toString(Qt::ISODate));
    query.bindValue(":description", t.description);

    if (!query.exec()) {
        qDebug() << query.lastError().text();
        return false;
    }

    return true;
}

bool Database::updateTransaction(const Transaction& t) {
    if (!t.isValid() || t.id <= 0) {
        return false;
    }

    QSqlQuery query(db);

    query.prepare(R"(
        UPDATE transactions
        SET type = :type,
            category = :category,
            amount = :amount,
            date = :date,
            description = :description
        WHERE id = :id
    )");

    query.bindValue(":type", t.type);
    query.bindValue(":category", t.category);
    query.bindValue(":amount", t.amount);
    query.bindValue(":date", t.date.toString(Qt::ISODate));
    query.bindValue(":description", t.description);
    query.bindValue(":id", t.id);

    if (!query.exec()) {
        qDebug() << query.lastError().text();
        return false;
    }

    return query.numRowsAffected() > 0;
}

bool Database::deleteTransaction(int id) {
    QSqlQuery query(db);

    query.prepare(
        "DELETE FROM transactions WHERE id = :id"
    );

    query.bindValue(":id", id);

    if (!query.exec()) {
        qDebug() << query.lastError().text();
        return false;
    }

    return query.numRowsAffected() > 0;
}

QList<Transaction> Database::getTransactions() const {
    QList<Transaction> transactions;

    QSqlQuery query(db);

    if (!query.exec(R"(
        SELECT id, type, category, amount, date, description
        FROM transactions
        ORDER BY date DESC, id DESC
    )")) {
        qDebug() << query.lastError().text();
        return transactions;
    }

    while (query.next()) {
        Transaction t;

        t.id = query.value(0).toInt();
        t.type = query.value(1).toString();
        t.category = query.value(2).toString();
        t.amount = query.value(3).toLongLong();
        t.date = QDate::fromString(
            query.value(4).toString(),
            Qt::ISODate
        );
        t.description = query.value(5).toString();

        transactions.append(t);
    }

    return transactions;
}

qint64 Database::getTotalIncome() const {
    QSqlQuery query(db);

    if (query.exec(R"(
        SELECT COALESCE(SUM(amount), 0)
        FROM transactions
        WHERE type = 'income'
    )") && query.next()) {
        return query.value(0).toLongLong();
    }

    qDebug() << query.lastError().text();
    return 0;
}

qint64 Database::getTotalExpense() const {
    QSqlQuery query(db);

    if (query.exec(R"(
        SELECT COALESCE(SUM(amount), 0)
        FROM transactions
        WHERE type = 'expense'
    )") && query.next()) {
        return query.value(0).toLongLong();
    }

    qDebug() << query.lastError().text();
    return 0;
}

qint64 Database::getBalance() const {
    return getTotalIncome() - getTotalExpense();
}
