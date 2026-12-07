#include "Transaction.h"

Transaction::Transaction(
    const QString& type,
    const QString& category,
    qint64 amount,
    const QDate& date,
    const QString& description
)
    : type(type),
      category(category),
      amount(amount),
      date(date),
      description(description)
{
}

bool Transaction::isValid() const {
    return (type == "income" || type == "expense")
        && !category.trimmed().isEmpty()
        && amount > 0
        && date.isValid();
}
