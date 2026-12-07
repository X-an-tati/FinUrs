#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <QString>
#include <QDate>
#include <QtGlobal>

class Transaction {
public:
    int id = 0;
    QString type;
    QString category;
    qint64 amount = 0;
    QDate date;
    QString description;

    Transaction() = default;

    Transaction(
        const QString& type,
        const QString& category,
        qint64 amount,
        const QDate& date,
        const QString& description
    );

    bool isValid() const;
};

#endif