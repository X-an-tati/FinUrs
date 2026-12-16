
#include <QApplication>
#include <QMessageBox>
#include <QLocale>
#include <QStyleFactory>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileDialog>
#include <QStringList>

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

    // First-run migration: preserve the old file and let the user choose
    // when more than one legacy database exists.
    const QString target = Database::defaultPath();
    if (target.isEmpty()) {
        QMessageBox::critical(nullptr, "FinUrs",
            QStringLiteral("Не удалось определить папку для базы данных."));
        return 1;
    }
    if (!QFileInfo::exists(target)) {
        QStringList candidates;
        const QStringList locations = {
            QDir::currentPath(), app.applicationDirPath(),
            QDir(app.applicationDirPath()).absoluteFilePath("..")
        };
        for (const auto& location : locations) {
            const QFileInfo old(QDir(location).filePath("FinUrs.db"));
            const QString path = old.canonicalFilePath();
            if (old.isFile() && !path.isEmpty() && !candidates.contains(path))
                candidates.append(path);
        }
        if (!candidates.isEmpty()) {
            const auto choice = QMessageBox::question(nullptr, "FinUrs",
                QStringLiteral("Найдена прежняя база данных. Перенести её в постоянную "
                               "папку приложения? Исходный файл будет сохранён. "
                               "Перед переносом закройте другие экземпляры FinUrs."),
                QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel,
                QMessageBox::Yes);
            if (choice == QMessageBox::Cancel) return 0;
            if (choice == QMessageBox::Yes) {
                QString old = candidates.first();
                if (candidates.size() > 1) {
                    old = QFileDialog::getOpenFileName(nullptr,
                        QStringLiteral("Выберите базу FinUrs для переноса"),
                        QFileInfo(old).absolutePath(), "SQLite (*.db)");
                    if (old.isEmpty()) return 0;
                }
                if (QFileInfo::exists(old + "-wal") ||
                    QFileInfo::exists(old + "-journal") ||
                    QFileInfo::exists(old + "-shm") ||
                    !QDir().mkpath(QFileInfo(target).absolutePath()) ||
                    !QFile::copy(old, target)) {
                    QMessageBox::critical(nullptr, "FinUrs",
                        QStringLiteral("Не удалось безопасно скопировать прежнюю базу. "
                                       "Закройте другие экземпляры программы и повторите запуск. "
                                       "Исходная база не удалена."));
                    return 1;
                }
            }
        }
    }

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
