
#include "MainWindow.h"
#include "FinanceChart.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QMessageBox>
#include <QRegularExpression>
#include <QButtonGroup>
#include <QSignalBlocker>
#include <QFileDialog>
#include <QSaveFile>
#include <QTextStream>
#include <QStringConverter>
#include <QApplication>
#include <QAbstractItemView>
#include <QBrush>
#include <QColor>
#include <QLocale>
#include <QSet>
#include <QVariant>
#include <QFrame>
#include <QScrollArea>
#include <QSizePolicy>

#include <algorithm>

namespace {

bool parseMoney(QString text, qint64& result) {
    text = text.trimmed();

    text.replace(',', '.');

    QRegularExpression pattern(
        R"(^[0-9]{1,12}(\.[0-9]{1,2})?$)"
    );

    if (!pattern.match(text).hasMatch()) {
        return false;
    }

    QStringList parts = text.split('.');

    qint64 whole = parts[0].toLongLong();

    qint64 fraction = parts.size() == 2
        ? parts[1].leftJustified(2, '0').toLongLong()
        : 0;

    result = whole * 100 + fraction;

    return true;
}

QString moneyInput(qint64 amount) {
    return QString::number(amount / 100)
        + "."
        + QString::number(amount % 100)
            .rightJustified(2, '0');
}

QDate firstDay(const QDate& date) {
    return QDate(date.year(), date.month(), 1);
}

QDate lastDay(const QDate& date) {
    return QDate(
        date.year(),
        date.month(),
        date.daysInMonth()
    );
}

QLabel* pageTitle(const QString& text) {
    auto* label = new QLabel(text);
    label->setObjectName("title");
    return label;
}

QLabel* subtitle(const QString& text) {
    auto* label = new QLabel(text);
    label->setObjectName("subtitle");
    label->setWordWrap(true);
    return label;
}

QPushButton* button(
    const QString& text,
    const QString& name = ""
) {
    auto* result = new QPushButton(text);

    result->setObjectName(name);

    result->setCursor(Qt::PointingHandCursor);

    return result;
}

QString csvEscape(QString value) {
    // Защита текстовых полей от формул Excel.
    QString trimmed = value.trimmed();

    if (trimmed.startsWith('=') ||
        trimmed.startsWith('+') ||
        trimmed.startsWith('-') ||
        trimmed.startsWith('@')) {
        value.prepend('\'');
    }

    value.replace("\"", "\"\"");

    return "\"" + value + "\"";
}

bool transactionDialog(
    QWidget* parent,
    Transaction& t
) {
    QDialog dialog(parent);

    dialog.setWindowTitle(
        QStringLiteral("Финансовая операция")
    );

    dialog.setMinimumWidth(450);

    QFormLayout layout(&dialog);

    layout.setSpacing(14);

    QComboBox type;

    type.addItem(QStringLiteral("Доход"), "income");
    type.addItem(QStringLiteral("Расход"), "expense");

    type.setCurrentIndex(
        t.type == "income" ? 0 : 1
    );

    QComboBox category;

    category.setEditable(true);

    auto updateCategories = [&]() {
        category.clear();

        if (type.currentData().toString() == "income") {
            category.addItems({
                QStringLiteral("Зарплата"),
                QStringLiteral("Стипендия"),
                QStringLiteral("Подработка"),
                QStringLiteral("Подарки"),
                QStringLiteral("Прочее")
            });
        } else {
            category.addItems({
                QStringLiteral("Продукты"),
                QStringLiteral("Транспорт"),
                QStringLiteral("Образование"),
                QStringLiteral("Развлечения"),
                QStringLiteral("Покупки"),
                QStringLiteral("Здоровье"),
                QStringLiteral("Жильё"),
                QStringLiteral("Связь"),
                QStringLiteral("Спорт"),
                QStringLiteral("Подарки"),
                QStringLiteral("Прочее")
            });
        }
    };

    updateCategories();

    if (!t.category.isEmpty()) {
        category.setCurrentText(t.category);
    }

    QObject::connect(
        &type,
        &QComboBox::currentIndexChanged,
        &dialog,
        [&](int) {
            updateCategories();
        }
    );

    QLineEdit amount;

    amount.setPlaceholderText("1500.50");

    if (t.amount > 0) {
        amount.setText(moneyInput(t.amount));
    }

    QDateEdit date(
        t.date.isValid()
            ? t.date
            : QDate::currentDate()
    );

    date.setCalendarPopup(true);
    date.setDisplayFormat("dd.MM.yyyy");

    QLineEdit description(t.description);

    description.setMaxLength(500);

    layout.addRow(QStringLiteral("Тип:"), &type);
    layout.addRow(QStringLiteral("Категория:"), &category);
    layout.addRow(QStringLiteral("Сумма (₸):"), &amount);
    layout.addRow(QStringLiteral("Дата:"), &date);
    layout.addRow(QStringLiteral("Описание:"), &description);

    QDialogButtonBox buttons(
        QDialogButtonBox::Ok |
        QDialogButtonBox::Cancel
    );

    buttons.button(QDialogButtonBox::Ok)
        ->setText(QStringLiteral("Сохранить"));

    buttons.button(QDialogButtonBox::Cancel)
        ->setText(QStringLiteral("Отмена"));

    layout.addRow(&buttons);

    QObject::connect(
        &buttons,
        &QDialogButtonBox::rejected,
        &dialog,
        &QDialog::reject
    );

    QObject::connect(
        &buttons,
        &QDialogButtonBox::accepted,
        &dialog,
        [&]() {
            qint64 value = 0;

            if (!parseMoney(amount.text(), value)
                || value <= 0) {
                QMessageBox::warning(
                    &dialog,
                    "FinUrs",
                    QStringLiteral(
                        "Введите корректную сумму больше нуля."
                    )
                );

                return;
            }

            Transaction candidate = t;

            candidate.type =
                type.currentData().toString();

            candidate.category =
                category.currentText().trimmed();

            candidate.amount = value;

            candidate.date = date.date();

            candidate.description =
                description.text().trimmed();

            if (!candidate.isValid()) {
                QMessageBox::warning(
                    &dialog,
                    "FinUrs",
                    QStringLiteral("Проверьте данные.")
                );

                return;
            }

            t = candidate;

            dialog.accept();
        }
    );

    return dialog.exec() == QDialog::Accepted;
}

}


// ========================================
// CONSTRUCTOR
// ========================================

MainWindow::MainWindow(
    Database& database,
    QWidget* parent
)
    : QMainWindow(parent),
      database(database),
      settings("FinUrs", "FinUrs")
{
    darkTheme =
        settings.value("darkTheme", true).toBool();

    setupUI();
    setupStyles();
    loadBudget();
    refreshData();
}


// ========================================
// MAIN INTERFACE
// ========================================

void MainWindow::setupUI() {
    setWindowTitle(
        QStringLiteral("FinUrs — Личные финансы")
    );

    resize(1350, 850);

    setMinimumSize(1050, 720);

    auto* central = new QWidget(this);

    setCentralWidget(central);

    auto* root = new QHBoxLayout(central);

    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto* sidebar = new QWidget();

    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(205);

    auto* menu = new QVBoxLayout(sidebar);

    menu->setContentsMargins(15, 25, 15, 20);
    menu->setSpacing(10);

    menu->addWidget(pageTitle("FinUrs"));

    menu->addWidget(
        subtitle("PERSONAL FINANCE")
    );

    menu->addSpacing(25);

    pages = new QStackedWidget();

    pages->addWidget(createDashboardPage());
    pages->addWidget(createTransactionsPage());
    pages->addWidget(createAnalyticsPage());
    pages->addWidget(createBudgetPage());
    pages->addWidget(createReportsPage());
    pages->addWidget(createSettingsPage());

    auto* group = new QButtonGroup(this);

    group->setExclusive(true);

    QStringList names = {
        QStringLiteral("Главная"),
        QStringLiteral("Операции"),
        QStringLiteral("Аналитика"),
        QStringLiteral("Бюджет"),
        QStringLiteral("Отчёты"),
        QStringLiteral("Настройки")
    };

    for (int i = 0; i < names.size(); ++i) {
        auto* item = button(
            names[i],
            "menuButton"
        );

        item->setCheckable(true);

        group->addButton(item, i);

        menu->addWidget(item);

        connect(
            item,
            &QPushButton::clicked,
            this,
            [this, i]() {
                pages->setCurrentIndex(i);
                refreshData();
            }
        );

        if (i == 0) {
            item->setChecked(true);
        }
    }

    menu->addStretch();

    menu->addWidget(
        subtitle("FinUrs v3.0")
    );

    menu->addWidget(
        subtitle("C++ / Qt / SQLite")
    );

    root->addWidget(sidebar);

    root->addWidget(pages, 1);
}


// ========================================
// COMMON WIDGETS
// ========================================

QWidget* MainWindow::createCard(
    const QString& title,
    QLabel*& value,
    const QString& color
) {
    auto* card = new QWidget();

    card->setObjectName("card");

    auto* layout = new QVBoxLayout(card);

    layout->setContentsMargins(18, 16, 18, 16);

    layout->addWidget(subtitle(title));

    value = new QLabel("0");

    value->setStyleSheet(
        "font-size: 23px;"
        "font-weight: bold;"
        "color: " + color + ";"
    );

    layout->addWidget(value);

    return card;
}

QTableWidget* MainWindow::createTransactionTable() {
    auto* table = new QTableWidget();

    table->setColumnCount(6);

    table->setHorizontalHeaderLabels({
        "ID",
        QStringLiteral("Тип"),
        QStringLiteral("Категория"),
        QStringLiteral("Сумма"),
        QStringLiteral("Дата"),
        QStringLiteral("Описание")
    });

    table->setColumnHidden(0, true);

    table->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    table->horizontalHeader()
        ->setHighlightSections(false);

    table->verticalHeader()->hide();

    table->setSelectionBehavior(
        QAbstractItemView::SelectRows
    );

    table->setSelectionMode(
        QAbstractItemView::SingleSelection
    );

    table->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    table->setAlternatingRowColors(true);

    table->setShowGrid(false);

    return table;
}

void MainWindow::fillTable(
    QTableWidget* table,
    const QList<Transaction>& transactions
) {
    table->setRowCount(0);

    table->setRowCount(transactions.size());

    for (int row = 0;
         row < transactions.size(); ++row) {

        const Transaction& t = transactions[row];

        bool income = t.type == "income";

        auto* id = new QTableWidgetItem(
            QString::number(t.id)
        );

        auto* type = new QTableWidgetItem(
            income
                ? QStringLiteral("Доход")
                : QStringLiteral("Расход")
        );

        auto* amount = new QTableWidgetItem(
            (income ? "+" : "")
            + formatMoney(
                income ? t.amount : -t.amount
            )
        );

        QColor color = income
            ? QColor(darkTheme ? "#4ade80" : "#15803d")
            : QColor(darkTheme ? "#f87171" : "#b91c1c");

        type->setForeground(QBrush(color));

        amount->setForeground(QBrush(color));

        amount->setTextAlignment(
            Qt::AlignRight | Qt::AlignVCenter
        );

        table->setItem(row, 0, id);

        table->setItem(row, 1, type);

        table->setItem(
            row, 2,
            new QTableWidgetItem(t.category)
        );

        table->setItem(row, 3, amount);

        table->setItem(
            row, 4,
            new QTableWidgetItem(
                t.date.toString("dd.MM.yyyy")
            )
        );

        table->setItem(
            row, 5,
            new QTableWidgetItem(t.description)
        );

        table->setRowHeight(row, 42);
    }

    table->clearSelection();

    table->setCurrentItem(nullptr);
}


// ========================================
// DASHBOARD PAGE
// ========================================

QWidget* MainWindow::createDashboardPage() {
    auto* page = new QWidget();

    auto* layout = new QVBoxLayout(page);

    layout->setContentsMargins(25, 25, 25, 25);
    layout->setSpacing(18);

    layout->addWidget(
        pageTitle(QStringLiteral("Обзор финансов"))
    );

    layout->addWidget(
        subtitle(
            QStringLiteral(
                "Контролируйте доходы, расходы и накопления"
            )
        )
    );

    auto* cards = new QHBoxLayout();

    cards->addWidget(
        createCard(
            QStringLiteral("Общий баланс"),
            balanceLabel,
            "#818cf8"
        )
    );

    cards->addWidget(
        createCard(
            QStringLiteral("Доходы"),
            incomeLabel,
            "#22c55e"
        )
    );

    cards->addWidget(
        createCard(
            QStringLiteral("Расходы"),
            expenseLabel,
            "#ef4444"
        )
    );

    layout->addLayout(cards);

    countLabel = subtitle("");

    layout->addWidget(countLabel);

    auto* actions = new QHBoxLayout();

    auto* add = button(
        QStringLiteral("+ Новая операция"),
        "primaryButton"
    );

    auto* refresh = button(
        QStringLiteral("Обновить")
    );

    actions->addWidget(add);

    actions->addWidget(refresh);

    actions->addStretch();

    layout->addLayout(actions);

    auto* recentTitle = new QLabel(
        QStringLiteral("Последние операции")
    );

    recentTitle->setObjectName("sectionTitle");

    layout->addWidget(recentTitle);

    recentTable = createTransactionTable();

    layout->addWidget(recentTable, 1);

    connect(
        add,
        &QPushButton::clicked,
        this,
        &MainWindow::addTransaction
    );

    connect(
        refresh,
        &QPushButton::clicked,
        this,
        &MainWindow::refreshData
    );

    return page;
}


// ========================================
// TRANSACTIONS PAGE
// ========================================

QWidget* MainWindow::createTransactionsPage() {
    auto* page = new QWidget();

    auto* layout = new QVBoxLayout(page);

    layout->setContentsMargins(25, 25, 25, 25);
    layout->setSpacing(14);

    layout->addWidget(
        pageTitle(
            QStringLiteral("Финансовые операции")
        )
    );

    auto* filters = new QHBoxLayout();

    searchInput = new QLineEdit();

    searchInput->setPlaceholderText(
        QStringLiteral("Поиск операций...")
    );

    searchInput->setClearButtonEnabled(true);

    typeFilter = new QComboBox();

    typeFilter->addItem(
        QStringLiteral("Все типы"), ""
    );

    typeFilter->addItem(
        QStringLiteral("Доходы"), "income"
    );

    typeFilter->addItem(
        QStringLiteral("Расходы"), "expense"
    );

    categoryFilter = new QComboBox();

    categoryFilter->addItem(
        QStringLiteral("Все категории"), ""
    );

    filters->addWidget(searchInput, 1);
    filters->addWidget(typeFilter);
    filters->addWidget(categoryFilter);

    layout->addLayout(filters);

    auto* dates = new QHBoxLayout();

    dateFilter = new QCheckBox(
        QStringLiteral("По датам")
    );

    dateFrom = new QDateEdit(
        firstDay(QDate::currentDate())
    );

    dateTo = new QDateEdit(
        QDate::currentDate()
    );

    dateFrom->setCalendarPopup(true);
    dateTo->setCalendarPopup(true);

    dateFrom->setDisplayFormat("dd.MM.yyyy");
    dateTo->setDisplayFormat("dd.MM.yyyy");

    dateFrom->setEnabled(false);
    dateTo->setEnabled(false);

    auto* reset = button(
        QStringLiteral("Сбросить")
    );

    dates->addWidget(dateFilter);
    dates->addWidget(new QLabel(QStringLiteral("С:")));
    dates->addWidget(dateFrom);
    dates->addWidget(new QLabel(QStringLiteral("По:")));
    dates->addWidget(dateTo);
    dates->addStretch();
    dates->addWidget(reset);

    layout->addLayout(dates);

    transactionTable = createTransactionTable();

    layout->addWidget(transactionTable, 1);

    filteredTotal = subtitle("");

    layout->addWidget(filteredTotal);

    auto* actions = new QHBoxLayout();

    auto* add = button(
        QStringLiteral("+ Добавить"),
        "primaryButton"
    );

    auto* edit = button(
        QStringLiteral("Редактировать")
    );

    auto* remove = button(
        QStringLiteral("Удалить"),
        "dangerButton"
    );

    auto* refresh = button(
        QStringLiteral("Обновить")
    );

    actions->addWidget(add);
    actions->addWidget(edit);
    actions->addWidget(remove);
    actions->addStretch();
    actions->addWidget(refresh);

    layout->addLayout(actions);

    connect(
        add,
        &QPushButton::clicked,
        this,
        &MainWindow::addTransaction
    );

    connect(
        edit,
        &QPushButton::clicked,
        this,
        &MainWindow::editTransaction
    );

    connect(
        remove,
        &QPushButton::clicked,
        this,
        &MainWindow::deleteTransaction
    );

    connect(
        refresh,
        &QPushButton::clicked,
        this,
        &MainWindow::refreshData
    );

    connect(
        searchInput,
        &QLineEdit::textChanged,
        this,
        &MainWindow::applyFilters
    );

    connect(
        typeFilter,
        &QComboBox::currentIndexChanged,
        this,
        &MainWindow::applyFilters
    );

    connect(
        categoryFilter,
        &QComboBox::currentIndexChanged,
        this,
        &MainWindow::applyFilters
    );

    connect(
        dateFilter,
        &QCheckBox::toggled,
        this,
        [this](bool enabled) {
            dateFrom->setEnabled(enabled);
            dateTo->setEnabled(enabled);
            applyFilters();
        }
    );

    connect(
        dateFrom,
        &QDateEdit::dateChanged,
        this,
        [this](const QDate& date) {
            if (date > dateTo->date()) {
                QSignalBlocker blocker(dateTo);
                dateTo->setDate(date);
            }

            applyFilters();
        }
    );

    connect(
        dateTo,
        &QDateEdit::dateChanged,
        this,
        [this](const QDate& date) {
            if (date < dateFrom->date()) {
                QSignalBlocker blocker(dateFrom);
                dateFrom->setDate(date);
            }

            applyFilters();
        }
    );

    connect(
        reset,
        &QPushButton::clicked,
        this,
        [this]() {
            searchInput->clear();

            typeFilter->setCurrentIndex(0);

            categoryFilter->setCurrentIndex(0);

            dateFilter->setChecked(false);

            dateFrom->setDate(
                firstDay(QDate::currentDate())
            );

            dateTo->setDate(QDate::currentDate());

            applyFilters();
        }
    );

    connect(
        transactionTable,
        &QTableWidget::cellDoubleClicked,
        this,
        [this](int, int) {
            editTransaction();
        }
    );

    return page;
}


// ========================================
// ANALYTICS PAGE
// ========================================

QWidget* MainWindow::createAnalyticsPage() {
    auto* page = new QWidget();

    auto* layout = new QVBoxLayout(page);

    layout->setContentsMargins(25, 25, 25, 25);
    layout->setSpacing(14);

    layout->addWidget(
        pageTitle(QStringLiteral("Аналитика"))
    );

    auto* controls = new QHBoxLayout();

    analyticsMonth = new QDateEdit(
        QDate::currentDate()
    );

    analyticsMonth->setDisplayFormat("MMMM yyyy");

    analyticsMonth->setLocale(
        QLocale(QLocale::Russian)
    );

    controls->addWidget(
        new QLabel(QStringLiteral("Период:"))
    );

    controls->addWidget(analyticsMonth);

    controls->addStretch();

    layout->addLayout(controls);

    auto* cards = new QGridLayout();

    cards->addWidget(
        createCard(
            QStringLiteral("Доходы за месяц"),
            analyticsIncome,
            "#22c55e"
        ),
        0, 0
    );

    cards->addWidget(
        createCard(
            QStringLiteral("Расходы за месяц"),
            analyticsExpense,
            "#ef4444"
        ),
        0, 1
    );

    cards->addWidget(
        createCard(
            QStringLiteral("Доля сбережений"),
            analyticsSavings,
            "#818cf8"
        ),
        1, 0
    );

    cards->addWidget(
        createCard(
            QStringLiteral("Средний расход в день"),
            analyticsAverage,
            "#d97706"
        ),
        1, 1
    );

    layout->addLayout(cards);

    auto* charts = new QHBoxLayout();

    pieChart = new FinanceChart(
        FinanceChart::Pie
    );

    barChart = new FinanceChart(
        FinanceChart::Bar
    );

    charts->addWidget(pieChart, 1);

    charts->addWidget(barChart, 1);

    layout->addLayout(charts, 1);

    topCategory = subtitle("");

    layout->addWidget(topCategory);

    connect(
        analyticsMonth,
        &QDateEdit::dateChanged,
        this,
        &MainWindow::refreshAnalytics
    );

    return page;
}


// ========================================
// BUDGET PAGE
// ========================================

QWidget* MainWindow::createBudgetPage() {
    auto* page = new QWidget();

    auto* layout = new QVBoxLayout(page);

    layout->setContentsMargins(25, 25, 25, 25);
    layout->setSpacing(20);

    layout->addWidget(
        pageTitle(QStringLiteral("Месячный бюджет"))
    );

    layout->addWidget(
        subtitle(
            QStringLiteral(
                "Установите лимит расходов на выбранный месяц"
            )
        )
    );

    auto* card = new QWidget();

    card->setObjectName("card");

    auto* form = new QFormLayout(card);

    form->setContentsMargins(25, 25, 25, 25);

    budgetMonth = new QDateEdit(
        QDate::currentDate()
    );

    budgetMonth->setDisplayFormat("MMMM yyyy");

    budgetMonth->setLocale(
        QLocale(QLocale::Russian)
    );

    budgetInput = new QLineEdit();

    budgetInput->setPlaceholderText("100000");

    auto* save = button(
        QStringLiteral("Сохранить бюджет"),
        "primaryButton"
    );

    form->addRow(
        QStringLiteral("Месяц:"),
        budgetMonth
    );

    form->addRow(
        QStringLiteral("Лимит (₸):"),
        budgetInput
    );

    form->addRow(save);

    layout->addWidget(card);

    auto* cards = new QHBoxLayout();

    cards->addWidget(
        createCard(
            QStringLiteral("Потрачено"),
            budgetSpent,
            "#ef4444"
        )
    );

    cards->addWidget(
        createCard(
            QStringLiteral("Остаток бюджета"),
            budgetRemaining,
            "#22c55e"
        )
    );

    layout->addLayout(cards);

    budgetProgress = new QProgressBar();

    budgetProgress->setRange(0, 100);

    budgetProgress->setMinimumHeight(35);

    budgetProgress->setAlignment(Qt::AlignCenter);

    layout->addWidget(budgetProgress);

    budgetStatus = new QLabel();

    budgetStatus->setWordWrap(true);

    budgetStatus->setObjectName("sectionTitle");

    layout->addWidget(budgetStatus);

    layout->addStretch();

    connect(
        save,
        &QPushButton::clicked,
        this,
        &MainWindow::saveBudget
    );

    connect(
        budgetMonth,
        &QDateEdit::dateChanged,
        this,
        &MainWindow::loadBudget
    );

    return page;
}


// ========================================
// REPORTS PAGE
// ========================================

QWidget* MainWindow::createReportsPage() {
    auto* page = new QWidget();

    auto* layout = new QVBoxLayout(page);

    layout->setContentsMargins(25, 25, 25, 25);
    layout->setSpacing(15);

    layout->addWidget(
        pageTitle(QStringLiteral("Финансовые отчёты"))
    );

    layout->addWidget(
        subtitle(
            QStringLiteral(
                "Формирование отчёта за выбранный период"
            )
        )
    );

    auto* controls = new QHBoxLayout();

    reportFrom = new QDateEdit(
        firstDay(QDate::currentDate())
    );

    reportTo = new QDateEdit(
        QDate::currentDate()
    );

    reportFrom->setCalendarPopup(true);
    reportTo->setCalendarPopup(true);

    reportFrom->setDisplayFormat("dd.MM.yyyy");
    reportTo->setDisplayFormat("dd.MM.yyyy");

    auto* generate = button(
        QStringLiteral("Сформировать"),
        "primaryButton"
    );

    controls->addWidget(
        new QLabel(QStringLiteral("С:"))
    );

    controls->addWidget(reportFrom);

    controls->addWidget(
        new QLabel(QStringLiteral("По:"))
    );

    controls->addWidget(reportTo);

    controls->addStretch();

    controls->addWidget(generate);

    layout->addLayout(controls);

    reportSummary = subtitle("");

    layout->addWidget(reportSummary);

    reportTable = createTransactionTable();

    layout->addWidget(reportTable, 1);

    auto* exportButton = button(
        QStringLiteral("Экспорт в CSV / Excel"),
        "primaryButton"
    );

    layout->addWidget(exportButton);

    connect(
        generate,
        &QPushButton::clicked,
        this,
        &MainWindow::generateReport
    );

    connect(
        exportButton,
        &QPushButton::clicked,
        this,
        &MainWindow::exportCSV
    );

    connect(
        reportFrom,
        &QDateEdit::dateChanged,
        this,
        [this](const QDate& date) {
            if (date > reportTo->date()) {
                QSignalBlocker blocker(reportTo);
                reportTo->setDate(date);
            }

            generateReport();
        }
    );

    connect(
        reportTo,
        &QDateEdit::dateChanged,
        this,
        [this](const QDate& date) {
            if (date < reportFrom->date()) {
                QSignalBlocker blocker(reportFrom);
                reportFrom->setDate(date);
            }

            generateReport();
        }
    );

    return page;
}


// ========================================
// SETTINGS PAGE
// ========================================

QWidget* MainWindow::createSettingsPage() {
    auto* page = new QWidget();
    auto* layout = new QVBoxLayout(page);

    layout->setContentsMargins(25, 25, 25, 25);
    layout->setSpacing(20);

    layout->addWidget(
        pageTitle(QStringLiteral("Настройки"))
    );

    auto* card = new QWidget();
    card->setObjectName("card");

    auto* form = new QFormLayout(card);
    form->setContentsMargins(25, 25, 25, 25);

    themeSelector = new QComboBox();

    themeSelector->addItem(QStringLiteral("Тёмная"));
    themeSelector->addItem(QStringLiteral("Светлая"));

    themeSelector->setCurrentIndex(darkTheme ? 0 : 1);

    form->addRow(
        QStringLiteral("Тема приложения:"),
        themeSelector
    );

    form->addRow(
        QStringLiteral("Валюта:"),
        new QLabel(QStringLiteral("KZT — Тенге"))
    );

    form->addRow(
        QStringLiteral("Язык:"),
        new QLabel(QStringLiteral("Русский"))
    );

    layout->addWidget(card);

    auto* about = new QWidget();
    about->setObjectName("card");

    auto* aboutLayout = new QVBoxLayout(about);
    aboutLayout->setContentsMargins(25, 25, 25, 25);
    aboutLayout->setSpacing(12);

    aboutLayout->addWidget(
        pageTitle(QStringLiteral("О программе"))
    );

    aboutLayout->addWidget(
        subtitle("FinUrs v3.0")
    );

    aboutLayout->addWidget(
        subtitle(QStringLiteral(
            "Приложение для расчёта личных финансов, "
            "учёта расходов и построения отчётов."
        ))
    );

    aboutLayout->addWidget(
        subtitle("C++17 | Qt 6 | SQLite | CMake")
    );

    layout->addWidget(about);

    auto* author = new QWidget();
    author->setObjectName("card");

    auto* authorLayout = new QVBoxLayout(author);
    authorLayout->setContentsMargins(25, 25, 25, 25);
    authorLayout->setSpacing(12);

    authorLayout->addWidget(
        pageTitle(QStringLiteral("О нас"))
    );

    auto* name = new QLabel(
        QStringLiteral("Океш Алихан")
    );

    name->setStyleSheet(
        "font-size: 24px;"
        "font-weight: bold;"
        "color: #818cf8;"
    );

    authorLayout->addWidget(name);

    authorLayout->addWidget(
        subtitle(QStringLiteral("Разработчик приложения"))
    );

    authorLayout->addWidget(
        new QLabel(QStringLiteral("Группа: DSr252"))
    );

    authorLayout->addWidget(
        new QLabel(QStringLiteral("Курс: 2"))
    );

    authorLayout->addWidget(
        new QLabel(QStringLiteral("Курсовой проект"))
    );

    authorLayout->addWidget(
        new QLabel(QStringLiteral("2026 год"))
    );

    authorLayout->addSpacing(10);

    authorLayout->addWidget(
        subtitle(QStringLiteral(
            "© 2026 FinUrs — Океш Алихан"
        ))
    );

    layout->addWidget(author);

    auto* coursework = new QWidget();
    coursework->setObjectName("card");
    auto* courseworkLayout = new QVBoxLayout(coursework);
    courseworkLayout->setContentsMargins(25, 25, 25, 25);
    courseworkLayout->setSpacing(12);
    courseworkLayout->addWidget(pageTitle(QStringLiteral("О курсовом проекте")));

    auto addSection = [courseworkLayout](const QString& title, const QString& body) {
        auto* line = new QFrame();
        line->setFrameShape(QFrame::HLine);
        line->setFrameShadow(QFrame::Plain);
        courseworkLayout->addWidget(line);

        auto* heading = new QLabel(title);
        heading->setStyleSheet("font-size: 16px; font-weight: bold;");
        heading->setWordWrap(true);
        courseworkLayout->addWidget(heading);

        auto* text = new QLabel(body);
        text->setTextFormat(Qt::PlainText);
        text->setWordWrap(true);
        text->setTextInteractionFlags(Qt::TextSelectableByMouse);
        text->setStyleSheet("font-size: 14px;");
        text->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
        courseworkLayout->addWidget(text);
        courseworkLayout->addSpacing(6);
    };

    addSection(QStringLiteral("Тема курсовой работы"),
               QStringLiteral("Разработка приложения для расчёта личных финансов и учёта расходов с построением простых отчётов."));

    addSection(QStringLiteral("Цель проекта"),
               QStringLiteral("Создать настольное приложение для учёта доходов и расходов, анализа финансовых операций, планирования месячного бюджета и формирования отчётов."));

    addSection(QStringLiteral("Задачи проекта"),
               QStringLiteral("1. Проанализировать способы учёта личных финансов.\n2. Спроектировать интерфейс и структуру базы данных.\n3. Реализовать добавление, изменение, удаление и фильтрацию операций.\n4. Автоматизировать финансовые расчёты и визуализацию.\n5. Реализовать бюджет и экспорт отчётов в CSV.\n6. Проверить работу приложения и подготовить сборку."));

    addSection(QStringLiteral("Актуальность"),
               QStringLiteral("Ручной учёт денежных операций требует времени и может приводить к ошибкам. FinUrs объединяет записи, расчёты и анализ в одном приложении, позволяя контролировать расходы без обязательного подключения к интернету."));

    addSection(QStringLiteral("Объект исследования"),
               QStringLiteral("Процесс управления личными финансами пользователя."));

    addSection(QStringLiteral("Предмет исследования"),
               QStringLiteral("Методы и программные средства автоматизации хранения, обработки и анализа финансовых операций, планирования бюджета и формирования отчётов."));

    addSection(QStringLiteral("Область применения"),
               QStringLiteral("Учёт личного и домашнего бюджета, повседневных покупок, стипендии, заработка и других денежных операций."));

    addSection(QStringLiteral("Практическая значимость"),
               QStringLiteral("Сокращение времени на финансовые расчёты, систематизация операций, наглядное представление расходов и контроль месячного лимита."));

    addSection(QStringLiteral("Технологии разработки"),
               QStringLiteral("C++17, Qt 6 (Widgets, SQL), SQLite, QPainter, QSettings, CMake, Ninja и Git."));

    addSection(QStringLiteral("Название FinUrs"),
               QStringLiteral("Finance + Yours — «Твои финансы». Your Finance, Your Control."));

    layout->addWidget(coursework);
    layout->addStretch();

    connect(
        themeSelector,
        &QComboBox::currentIndexChanged,
        this,
        [this](int index) {
            darkTheme = index == 0;
            settings.setValue("darkTheme", darkTheme);
            settings.sync();
            setupStyles();
            refreshData();
        }
    );

    auto* scroll = new QScrollArea();
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setWidget(page);
    return scroll;
}


// ========================================
// MONEY
// ========================================

QString MainWindow::formatMoney(qint64 amount) const {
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
        + QString::number(fraction)
            .rightJustified(2, '0')
        + QStringLiteral(" ₸");
}


// ========================================
// REFRESH
// ========================================

void MainWindow::refreshData() {
    refreshDashboard();

    refreshCategories();

    applyFilters();

    refreshAnalytics();

    refreshBudget();

    generateReport();
}

void MainWindow::refreshDashboard() {
    qint64 income = database.getTotalIncome();

    qint64 expense = database.getTotalExpense();

    qint64 balance = income - expense;

    balanceLabel->setText(formatMoney(balance));

    incomeLabel->setText(formatMoney(income));

    expenseLabel->setText(formatMoney(expense));

    balanceLabel->setStyleSheet(
        balance < 0
            ? "font-size:23px;font-weight:bold;color:#ef4444;"
            : "font-size:23px;font-weight:bold;color:#818cf8;"
    );

    auto transactions = database.getTransactions();

    countLabel->setText(
        QStringLiteral("Всего операций: %1")
            .arg(transactions.size())
    );

    fillTable(
        recentTable,
        transactions.mid(0, 10)
    );
}

void MainWindow::refreshCategories() {
    QString current =
        categoryFilter->currentData().toString();

    QSignalBlocker blocker(categoryFilter);

    QSet<QString> unique;

    for (const auto& t : database.getTransactions()) {
        unique.insert(t.category);
    }

    QStringList categories = unique.values();

    categories.sort(Qt::CaseInsensitive);

    categoryFilter->clear();

    categoryFilter->addItem(
        QStringLiteral("Все категории"), ""
    );

    for (const QString& category : categories) {
        categoryFilter->addItem(category, category);
    }

    int index = categoryFilter->findData(current);

    categoryFilter->setCurrentIndex(
        index >= 0 ? index : 0
    );
}


// ========================================
// FILTERS
// ========================================

void MainWindow::applyFilters() {
    QString search = searchInput->text().trimmed();

    QString type =
        typeFilter->currentData().toString();

    QString category =
        categoryFilter->currentData().toString();

    QList<Transaction> filtered;

    qint64 income = 0;
    qint64 expense = 0;

    for (const auto& t : database.getTransactions()) {
        if (!type.isEmpty() && t.type != type) {
            continue;
        }

        if (!category.isEmpty()
            && t.category != category) {
            continue;
        }

        if (!search.isEmpty()
            && !t.category.contains(
                search, Qt::CaseInsensitive
            )
            && !t.description.contains(
                search, Qt::CaseInsensitive
            )) {
            continue;
        }

        if (dateFilter->isChecked()
            && (t.date < dateFrom->date()
                || t.date > dateTo->date())) {
            continue;
        }

        filtered.append(t);

        if (t.type == "income") {
            income += t.amount;
        } else {
            expense += t.amount;
        }
    }

    fillTable(transactionTable, filtered);

    filteredTotal->setText(
        QStringLiteral(
            "Операций: %1 | Доходы: %2 | "
            "Расходы: %3 | Итого: %4"
        )
        .arg(filtered.size())
        .arg(formatMoney(income))
        .arg(formatMoney(expense))
        .arg(formatMoney(income - expense))
    );
}


// ========================================
// CRUD
// ========================================

void MainWindow::addTransaction() {
    Transaction t;

    t.type = "expense";

    t.date = QDate::currentDate();

    if (!transactionDialog(this, t)) {
        return;
    }

    if (!database.addTransaction(t)) {
        QMessageBox::critical(
            this,
            "FinUrs",
            QStringLiteral("Ошибка добавления операции.")
        );

        return;
    }

    refreshData();
}

void MainWindow::editTransaction() {
    int row = transactionTable->currentRow();

    if (row < 0
        || !transactionTable->item(row, 0)) {
        QMessageBox::warning(
            this,
            "FinUrs",
            QStringLiteral("Выберите операцию.")
        );

        return;
    }

    int id = transactionTable->item(row, 0)
        ->text().toInt();

    for (Transaction t : database.getTransactions()) {
        if (t.id != id) {
            continue;
        }

        if (!transactionDialog(this, t)) {
            return;
        }

        if (!database.updateTransaction(t)) {
            QMessageBox::critical(
                this,
                "FinUrs",
                QStringLiteral("Ошибка редактирования.")
            );

            return;
        }

        refreshData();

        return;
    }

    QMessageBox::warning(
        this,
        "FinUrs",
        QStringLiteral("Операция не найдена.")
    );

    refreshData();
}

void MainWindow::deleteTransaction() {
    int row = transactionTable->currentRow();

    if (row < 0
        || !transactionTable->item(row, 0)) {
        QMessageBox::warning(
            this,
            "FinUrs",
            QStringLiteral("Выберите операцию.")
        );

        return;
    }

    int id = transactionTable->item(row, 0)
        ->text().toInt();

    QMessageBox confirmation(this);

    confirmation.setWindowTitle("FinUrs");

    confirmation.setIcon(QMessageBox::Question);

    confirmation.setText(
        QStringLiteral("Удалить выбранную операцию?")
    );

    confirmation.setStandardButtons(
        QMessageBox::Yes | QMessageBox::No
    );

    confirmation.setDefaultButton(QMessageBox::No);

    confirmation.button(QMessageBox::Yes)
        ->setText(QStringLiteral("Удалить"));

    confirmation.button(QMessageBox::No)
        ->setText(QStringLiteral("Отмена"));

    if (confirmation.exec() != QMessageBox::Yes) {
        return;
    }

    if (!database.deleteTransaction(id)) {
        QMessageBox::critical(
            this,
            "FinUrs",
            QStringLiteral("Ошибка удаления.")
        );

        return;
    }

    refreshData();
}


// ========================================
// ANALYTICS
// ========================================

void MainWindow::refreshAnalytics() {
    QDate selected = analyticsMonth->date();

    QDate start = firstDay(selected);

    QDate end = lastDay(selected);

    qint64 income = 0;
    qint64 expense = 0;

    QMap<QString, qint64> categories;

    auto transactions = database.getTransactions();

    for (const auto& t : transactions) {
        if (t.date < start || t.date > end) {
            continue;
        }

        if (t.type == "income") {
            income += t.amount;
        } else {
            expense += t.amount;
            categories[t.category] += t.amount;
        }
    }

    analyticsIncome->setText(formatMoney(income));

    analyticsExpense->setText(formatMoney(expense));

    if (income > 0) {
        double savings =
            static_cast<double>(income - expense)
            / income * 100;

        analyticsSavings->setText(
            QString::number(savings, 'f', 1) + "%"
        );
    } else {
        analyticsSavings->setText(
            QStringLiteral("Нет доходов")
        );
    }

    int days = selected.daysInMonth();

    if (start == firstDay(QDate::currentDate())) {
        days = QDate::currentDate().day();
    }

    analyticsAverage->setText(
        formatMoney(expense / qMax(1, days))
    );

    QString largestCategory;

    qint64 largestAmount = 0;

    for (auto it = categories.begin();
         it != categories.end(); ++it) {

        if (it.value() > largestAmount) {
            largestAmount = it.value();

            largestCategory = it.key();
        }
    }

    if (largestCategory.isEmpty()) {
        topCategory->setText(
            QStringLiteral("Нет расходов за месяц")
        );
    } else {
        topCategory->setText(
            QStringLiteral(
                "Самая затратная категория: %1 — %2"
            )
            .arg(largestCategory)
            .arg(formatMoney(largestAmount))
        );
    }

    pieChart->setCategories(categories);

    QList<MonthlyFinance> monthly;

    QLocale locale(QLocale::Russian);

    for (int i = 5; i >= 0; --i) {
        QDate month = start.addMonths(-i);

        MonthlyFinance data;

        data.month = locale.toString(
            month,
            "MMM yy"
        );

        for (const auto& t : transactions) {
            if (t.date.year() != month.year()
                || t.date.month() != month.month()) {
                continue;
            }

            if (t.type == "income") {
                data.income += t.amount;
            } else {
                data.expense += t.amount;
            }
        }

        monthly.append(data);
    }

    barChart->setMonthlyData(monthly);
}


// ========================================
// BUDGET
// ========================================

QString MainWindow::budgetKey() const {
    return "budgets/"
        + budgetMonth->date().toString("yyyy-MM");
}

void MainWindow::saveBudget() {
    qint64 amount = 0;

    if (!parseMoney(budgetInput->text(), amount)) {
        QMessageBox::warning(
            this,
            "FinUrs",
            QStringLiteral("Введите корректную сумму.")
        );

        return;
    }

    settings.setValue(budgetKey(), amount);

    settings.sync();

    if (settings.status() != QSettings::NoError) {
        QMessageBox::critical(
            this,
            "FinUrs",
            QStringLiteral("Не удалось сохранить бюджет.")
        );

        return;
    }

    refreshBudget();

    QMessageBox::information(
        this,
        "FinUrs",
        QStringLiteral("Бюджет сохранён.")
    );
}

void MainWindow::loadBudget() {
    qint64 amount =
        settings.value(budgetKey(), 0).toLongLong();

    budgetInput->setText(moneyInput(amount));

    refreshBudget();
}

void MainWindow::refreshBudget() {
    qint64 limit =
        settings.value(budgetKey(), 0).toLongLong();

    QDate selected = budgetMonth->date();

    qint64 spent = 0;

    for (const auto& t : database.getTransactions()) {
        if (t.type == "expense"
            && t.date.year() == selected.year()
            && t.date.month() == selected.month()) {
            spent += t.amount;
        }
    }

    budgetSpent->setText(formatMoney(spent));

    if (limit <= 0) {
        budgetRemaining->setText("—");

        budgetProgress->setValue(0);

        budgetProgress->setFormat(
            QStringLiteral("Бюджет не установлен")
        );

        budgetStatus->setText(
            QStringLiteral("Установите месячный лимит.")
        );

        return;
    }

    qint64 remaining = limit - spent;

    budgetRemaining->setText(
        formatMoney(remaining)
    );

    double percent =
        static_cast<double>(spent) / limit * 100;

    budgetProgress->setValue(
        qRound(qBound(0.0, percent, 100.0))
    );

    budgetProgress->setFormat(
        QString::number(percent, 'f', 1) + "%"
    );

    QString color;

    if (percent >= 100) {
        color = "#ef4444";

        budgetStatus->setText(
            remaining < 0
                ? QStringLiteral(
                    "Бюджет превышен на %1"
                  ).arg(formatMoney(-remaining))
                : QStringLiteral(
                    "Бюджет полностью использован."
                  )
        );
    } else if (percent >= 80) {
        color = "#f59e0b";

        budgetStatus->setText(
            QStringLiteral(
                "Использовано более 80% бюджета."
            )
        );
    } else {
        color = "#22c55e";

        budgetStatus->setText(
            QStringLiteral(
                "Расходы находятся в пределах бюджета."
            )
        );
    }

    budgetProgress->setStyleSheet(
        "QProgressBar {"
        "border:1px solid #64748b;"
        "border-radius:8px;"
        "text-align:center;"
        "}"
        "QProgressBar::chunk {"
        "border-radius:7px;"
        "background:" + color + ";"
        "}"
    );

    budgetRemaining->setStyleSheet(
        "font-size:23px;font-weight:bold;color:"
        + QString(remaining < 0 ? "#ef4444" : "#22c55e")
        + ";"
    );
}


// ========================================
// REPORTS
// ========================================

QList<Transaction>
MainWindow::getReportTransactions() const {
    QList<Transaction> result;

    for (const auto& t : database.getTransactions()) {
        if (t.date >= reportFrom->date()
            && t.date <= reportTo->date()) {
            result.append(t);
        }
    }

    return result;
}

void MainWindow::generateReport() {
    auto transactions = getReportTransactions();

    qint64 income = 0;
    qint64 expense = 0;

    for (const auto& t : transactions) {
        if (t.type == "income") {
            income += t.amount;
        } else {
            expense += t.amount;
        }
    }

    fillTable(reportTable, transactions);

    reportSummary->setText(
        QStringLiteral(
            "Операций: %1 | Доходы: %2 | "
            "Расходы: %3 | Баланс периода: %4"
        )
        .arg(transactions.size())
        .arg(formatMoney(income))
        .arg(formatMoney(expense))
        .arg(formatMoney(income - expense))
    );
}

void MainWindow::exportCSV() {
    QString filename = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Сохранить финансовый отчёт"),
        "FinUrs_Report_"
            + QDate::currentDate().toString("yyyy-MM-dd")
            + ".csv",
        "CSV (*.csv)"
    );

    if (filename.isEmpty()) {
        return;
    }

    if (!filename.endsWith(
        ".csv", Qt::CaseInsensitive
    )) {
        filename += ".csv";
    }

    QSaveFile file(filename);

    if (!file.open(
        QIODevice::WriteOnly | QIODevice::Text
    )) {
        QMessageBox::critical(
            this,
            "FinUrs",
            QStringLiteral("Не удалось создать файл.")
        );

        return;
    }

    QTextStream out(&file);

    out.setEncoding(QStringConverter::Utf8);

    out.setGenerateByteOrderMark(true);

    out << QStringLiteral(
        "ID;Тип;Категория;Сумма KZT;Дата;Описание\n"
    );

    auto transactions = getReportTransactions();

    qint64 income = 0;
    qint64 expense = 0;

    for (const auto& t : transactions) {
        bool isIncome = t.type == "income";

        if (isIncome) {
            income += t.amount;
        } else {
            expense += t.amount;
        }

        QString amount = moneyInput(t.amount);

        amount.replace('.', ',');

        out << t.id << ";";

        out << (
            isIncome
                ? QStringLiteral("Доход")
                : QStringLiteral("Расход")
        ) << ";";

        out << csvEscape(t.category) << ";";

        out << amount << ";";

        out << t.date.toString("dd.MM.yyyy") << ";";

        out << csvEscape(t.description) << "\n";
    }

    auto csvMoney = [](qint64 value) {
        bool negative = value < 0;

        QString result = moneyInput(
            negative ? -value : value
        );

        result.replace('.', ',');

        return negative ? "-" + result : result;
    };

    out << "\n";

    out << QStringLiteral("Итого доходы;;;")
        << csvMoney(income) << ";;\n";

    out << QStringLiteral("Итого расходы;;;")
        << csvMoney(expense) << ";;\n";

    out << QStringLiteral("Баланс;;;")
        << csvMoney(income - expense) << ";;\n";

    out.flush();

    if (out.status() != QTextStream::Ok) {
        file.cancelWriting();

        QMessageBox::critical(
            this,
            "FinUrs",
            QStringLiteral("Ошибка записи отчёта.")
        );

        return;
    }

    if (!file.commit()) {
        QMessageBox::critical(
            this,
            "FinUrs",
            QStringLiteral("Ошибка сохранения файла.")
        );

        return;
    }

    QMessageBox::information(
        this,
        "FinUrs",
        QStringLiteral("Отчёт успешно сохранён:\n")
            + filename
    );
}


// ========================================
// STYLES
// ========================================

void MainWindow::setupStyles() {
    QString background = darkTheme
        ? "#0f172a" : "#f1f5f9";

    QString surface = darkTheme
        ? "#1e293b" : "#ffffff";

    QString border = darkTheme
        ? "#334155" : "#cbd5e1";

    QString foreground = darkTheme
        ? "#e2e8f0" : "#1e293b";

    QString muted = darkTheme
        ? "#94a3b8" : "#64748b";

    QString hover = darkTheme
        ? "#475569" : "#e2e8f0";

    QString alternate = darkTheme
        ? "#263449" : "#f8fafc";

    QString accent = darkTheme
        ? "#818cf8" : "#4f46e5";

    QString style = R"(

        QWidget {
            background-color: @BG@;
            color: @TEXT@;
            font-family: "Segoe UI";
            font-size: 14px;
        }

        QLabel#title {
            font-size: 30px;
            font-weight: bold;
            color: @ACCENT@;
        }

        QLabel#subtitle {
            color: @MUTED@;
            font-size: 13px;
        }

        QLabel#sectionTitle {
            font-size: 18px;
            font-weight: bold;
        }

        QWidget#sidebar {
            background: @SURFACE@;
            border-right: 1px solid @BORDER@;
        }

        QWidget#sidebar QLabel {
            background: transparent;
        }

        QWidget#card {
            background: @SURFACE@;
            border: 1px solid @BORDER@;
            border-radius: 14px;
        }

        QWidget#card QLabel {
            background: transparent;
        }

        QPushButton {
            background: @SURFACE@;
            color: @TEXT@;
            border: 1px solid @BORDER@;
            border-radius: 8px;
            padding: 11px 18px;
            font-weight: bold;
        }

        QPushButton:hover {
            background: @HOVER@;
        }

        QPushButton#primaryButton {
            background: #4f46e5;
            color: white;
            border: none;
        }

        QPushButton#primaryButton:hover {
            background: #6366f1;
        }

        QPushButton#dangerButton {
            background: #b91c1c;
            color: white;
            border: none;
        }

        QPushButton#dangerButton:hover {
            background: #dc2626;
        }

        QPushButton#menuButton {
            background: transparent;
            border: none;
            color: @MUTED@;
            text-align: left;
            padding: 15px;
            font-size: 15px;
        }

        QPushButton#menuButton:hover {
            background: @HOVER@;
            color: @TEXT@;
        }

        QPushButton#menuButton:checked {
            background: #4f46e5;
            color: white;
        }

        QTableWidget {
            background: @SURFACE@;
            alternate-background-color: @ALT@;
            border: 1px solid @BORDER@;
            border-radius: 8px;
            selection-background-color: #4f46e5;
            selection-color: white;
            outline: none;
        }

        QTableWidget::item {
            padding: 8px;
            border: none;
        }

        QTableWidget::item:selected {
            background: #4f46e5;
            color: white;
        }

        QHeaderView::section {
            background: @HOVER@;
            color: @TEXT@;
            padding: 12px;
            border: none;
            font-weight: bold;
        }

        QLineEdit, QComboBox, QDateEdit {
            background: @SURFACE@;
            color: @TEXT@;
            border: 1px solid @BORDER@;
            border-radius: 7px;
            padding: 8px;
            min-height: 20px;
            selection-background-color: #4f46e5;
            selection-color: white;
        }

        QLineEdit:focus,
        QComboBox:focus,
        QDateEdit:focus {
            border: 1px solid #818cf8;
        }

        QComboBox QAbstractItemView {
            background: @SURFACE@;
            color: @TEXT@;
            selection-background-color: #4f46e5;
            selection-color: white;
            border: 1px solid @BORDER@;
        }

        QDateEdit:disabled {
            color: @MUTED@;
        }

        QCheckBox {
            spacing: 8px;
        }

        QCheckBox::indicator {
            width: 18px;
            height: 18px;
            border: 1px solid @MUTED@;
            border-radius: 4px;
            background: @SURFACE@;
        }

        QCheckBox::indicator:checked {
            background: #4f46e5;
            border: 2px solid #818cf8;
        }

        QScrollBar:vertical {
            background: @BG@;
            width: 10px;
            border: none;
        }

        QScrollBar::handle:vertical {
            background: @MUTED@;
            border-radius: 5px;
            min-height: 30px;
        }

        QScrollBar::add-line:vertical,
        QScrollBar::sub-line:vertical {
            height: 0px;
        }

        QScrollBar:horizontal {
            background: @BG@;
            height: 10px;
            border: none;
        }

        QScrollBar::handle:horizontal {
            background: @MUTED@;
            border-radius: 5px;
            min-width: 30px;
        }

        QScrollBar::add-line:horizontal,
        QScrollBar::sub-line:horizontal {
            width: 0px;
        }

        QProgressBar {
            border: 1px solid @BORDER@;
            border-radius: 8px;
            text-align: center;
            background: @SURFACE@;
        }

        QProgressBar::chunk {
            background: #4f46e5;
            border-radius: 7px;
        }

        QToolTip {
            background: @SURFACE@;
            color: @TEXT@;
            border: 1px solid @BORDER@;
        }

    )";

    style.replace("@BG@", background);
    style.replace("@SURFACE@", surface);
    style.replace("@BORDER@", border);
    style.replace("@TEXT@", foreground);
    style.replace("@MUTED@", muted);
    style.replace("@HOVER@", hover);
    style.replace("@ALT@", alternate);
    style.replace("@ACCENT@", accent);

    qApp->setStyleSheet(style);

    pieChart->setDarkTheme(darkTheme);

    barChart->setDarkTheme(darkTheme);
}
