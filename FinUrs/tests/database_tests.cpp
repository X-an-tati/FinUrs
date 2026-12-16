#include <QCoreApplication>
#include <QTemporaryDir>
#include <QDebug>
#include <QDir>
#include "Database.h"

#define CHECK(condition) do { if (!(condition)) { qCritical() << "Failed:" << #condition << "at" << __LINE__; return 1; } } while (false)

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const QString path = QDir(dir.path()).filePath("test.db");
    const QDate date(2026, 12, 1);
    {
        Database db(path);
        CHECK(db.connect());
        CHECK(db.createTables());
        CHECK(db.getTransactions().isEmpty());
        CHECK(db.getBalance() == 0);
        CHECK(!db.addTransaction(Transaction("invalid", "Test", 100, date, "")));
        CHECK(!db.addTransaction(Transaction("income", " ", 100, date, "")));
        CHECK(!db.addTransaction(Transaction("expense", "Test", 0, date, "")));
        CHECK(!db.addTransaction(Transaction("expense", "Test", -1, date, "")));
        CHECK(!db.addTransaction(Transaction("income", "Test", 100, QDate(), "")));
        CHECK(db.addTransaction(Transaction("income", "Work", 8000050, date, "")));
        CHECK(db.addTransaction(Transaction("expense", "Food", 3250025, date.addDays(1), "a;\"b")));
        CHECK(db.getTotalIncome() == 8000050);
        CHECK(db.getTotalExpense() == 3250025);
        CHECK(db.getBalance() == 4750025);
        auto rows = db.getTransactions();
        CHECK(rows.size() == 2);
        CHECK(rows.first().type == "expense");
        CHECK(rows.first().description == "a;\"b");
        auto edited = rows.first();
        edited.amount = 100;
        CHECK(db.updateTransaction(edited));
        CHECK(db.getTotalExpense() == 100);
        CHECK(db.getBalance() == 7999950);
        CHECK(db.deleteTransaction(edited.id));
        CHECK(!db.deleteTransaction(edited.id));
        CHECK(db.getTotalExpense() == 0);
    }
    {
        Database db(path);
        CHECK(db.connect());
        CHECK(db.createTables());
        CHECK(db.getTransactions().size() == 1);
        CHECK(db.getBalance() == 8000050);
    }
    qInfo() << "FinUrs database checks passed";
    return 0;
}
