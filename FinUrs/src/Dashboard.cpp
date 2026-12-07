
#include "Dashboard.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMap>
#include <QProgressBar>
#include <QLocale>
#include <QAbstractItemView>
#include <algorithm>

Dashboard::Dashboard(
    Database& database,
    QWidget* parent
)
    : QWidget(parent),
      database(database)
{
    auto* layout = new QVBoxLayout(this);

    layout->setContentsMargins(25, 25, 25, 25);
    layout->setSpacing(20);

    auto* title = new QLabel(
        QStringLiteral("Обзор финансов")
    );

    title->setObjectName("title");

    layout->addWidget(title);

    auto* subtitle = new QLabel(
        QStringLiteral("Статистика ваших доходов и расходов")
    );

    subtitle->setObjectName("subtitle");

    layout->addWidget(subtitle);

    auto* cards = new QHBoxLayout();

    cards->setSpacing(15);

    auto createCard = [&](
        const QString& name,
        QLabel*& value,
        const QString& color
    ) {
        auto* card = new QWidget();

        card->setObjectName("card");

        auto* cardLayout = new QVBoxLayout(card);

        cardLayout->setContentsMargins(18, 18, 18, 18);

        auto* label = new QLabel(name);

        label->setStyleSheet(
            "color: #94a3b8;"
        );

        value = new QLabel("0");

        value->setStyleSheet(
            "font-size: 25px;"
            "font-weight: bold;"
            "color: " + color + ";"
        );

        cardLayout->addWidget(label);
        cardLayout->addWidget(value);

        cards->addWidget(card);
    };

    createCard(
        QStringLiteral("Общий баланс"),
        balanceLabel,
        "#818cf8"
    );

    createCard(
        QStringLiteral("Доходы"),
        incomeLabel,
        "#4ade80"
    );

    createCard(
        QStringLiteral("Расходы"),
        expenseLabel,
        "#f87171"
    );

    layout->addLayout(cards);

    countLabel = new QLabel();

    countLabel->setObjectName("subtitle");

    layout->addWidget(countLabel);

    auto* categoryTitle = new QLabel(
        QStringLiteral("Расходы по категориям")
    );

    categoryTitle->setObjectName("sectionTitle");

    layout->addWidget(categoryTitle);

    categoryTable = new QTableWidget();

    categoryTable->setColumnCount(3);

    categoryTable->setHorizontalHeaderLabels({
        QStringLiteral("Категория"),
        QStringLiteral("Сумма"),
        QStringLiteral("Доля расходов")
    });

    categoryTable->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    categoryTable->verticalHeader()->hide();

    categoryTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    categoryTable->setSelectionMode(
        QAbstractItemView::NoSelection
    );

    categoryTable->setAlternatingRowColors(true);

    categoryTable->setShowGrid(false);

    layout->addWidget(categoryTable, 1);

    refreshData();
}

QString Dashboard::formatMoney(qint64 amount) const {
    QLocale locale(
        QLocale::Russian,
        QLocale::Kazakhstan
    );

    qint64 whole = amount / 100;
    qint64 fraction = amount % 100;

    if (fraction < 0) {
        fraction = -fraction;
    }

    QString result = locale.toString(whole);

    if (amount < 0 && whole == 0) {
        result.prepend('-');
    }

    return result
        + ","
        + QString::number(fraction).rightJustified(2, '0')
        + QStringLiteral(" ₸");
}

void Dashboard::refreshData() {
    qint64 income = database.getTotalIncome();
    qint64 expense = database.getTotalExpense();
    qint64 balance = income - expense;

    balanceLabel->setText(formatMoney(balance));

    incomeLabel->setText(formatMoney(income));

    expenseLabel->setText(formatMoney(expense));

    balanceLabel->setStyleSheet(
        balance < 0
            ? "font-size: 25px;"
              "font-weight: bold;"
              "color: #f87171;"
            : "font-size: 25px;"
              "font-weight: bold;"
              "color: #818cf8;"
    );

    auto transactions = database.getTransactions();

    countLabel->setText(
        QStringLiteral("Всего операций: %1")
            .arg(transactions.size())
    );

    QMap<QString, qint64> categories;

    for (const Transaction& t : transactions) {
        if (t.type == "expense") {
            categories[t.category] += t.amount;
        }
    }

    auto keys = categories.keys();

    std::sort(
        keys.begin(),
        keys.end(),
        [&](const QString& a, const QString& b) {
            return categories.value(a)
                > categories.value(b);
        }
    );

    categoryTable->setRowCount(0);

    categoryTable->setRowCount(keys.size());

    int row = 0;

    for (const QString& category : keys) {
        qint64 amount = categories.value(category);

        double percent = expense > 0
            ? static_cast<double>(amount) / expense * 100
            : 0;

        categoryTable->setItem(
            row, 0,
            new QTableWidgetItem(category)
        );

        categoryTable->setItem(
            row, 1,
            new QTableWidgetItem(formatMoney(amount))
        );

        auto* progress = new QProgressBar();

        progress->setRange(0, 1000);

        progress->setValue(
            qBound(0, qRound(percent * 10), 1000)
        );

        progress->setFormat(
            QString::number(percent, 'f', 1) + "%"
        );

        progress->setAlignment(Qt::AlignCenter);

        progress->setStyleSheet(R"(
            QProgressBar {
                background: #334155;
                border: none;
                border-radius: 7px;
                color: white;
                text-align: center;
                min-height: 24px;
            }

            QProgressBar::chunk {
                background: #4f46e5;
                border-radius: 7px;
            }
        )");

        categoryTable->setCellWidget(
            row, 2, progress
        );

        categoryTable->setRowHeight(row, 48);

        ++row;
    }
}
