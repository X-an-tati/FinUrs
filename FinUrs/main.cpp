
#include <QApplication>
#include <QMessageBox>
#include <QLocale>
#include <QStyleFactory>

#include "Database.h"
#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    app.setApplicationName("FinUrs");

    app.setOrganizationName("FinUrs");

    app.setApplicationVersion("3.0.0");

    app.setStyle(
        QStyleFactory::create("Fusion")
    );

    QLocale::setDefault(
        QLocale(
            QLocale::Russian,
            QLocale::Kazakhstan
        )
    );

    Database database;

    if (!database.connect()) {
        QMessageBox::critical(
            nullptr,
            "FinUrs",
            QStringLiteral(
                "Не удалось подключиться к базе данных."
            )
        );

        return 1;
    }

    if (!database.createTables()) {
        QMessageBox::critical(
            nullptr,
            "FinUrs",
            QStringLiteral(
                "Не удалось создать таблицы базы данных."
            )
        );

        return 1;
    }

    MainWindow window(database);

    window.show();

    return app.exec();
}
