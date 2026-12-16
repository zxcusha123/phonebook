#include "phonebook/AppConfig.h"
#include "phonebook/PostgresStorage.h"
#include "phonebook/qt/MainWindow.h"
#include <QApplication>
#include <QMessageBox>
#include <string>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    phonebook::DbConfig dbCfg;
    std::string cfgErr;
    const std::string cfgPath = (argc > 1) ? argv[1] : "config/app.conf";
    phonebook::AppConfig::loadFromFile(cfgPath, dbCfg, cfgErr);
    phonebook::AppConfig::applyEnvironmentOverrides(dbCfg);

    phonebook::PostgresStorage storage(dbCfg);
    if (!storage.open()) {
        QMessageBox::critical(
            nullptr,
            QStringLiteral("Ошибка подключения к PostgreSQL"),
            QString::fromStdString(storage.lastError().empty() ? cfgErr : storage.lastError())
        );
        return 1;
    }

    phonebook::qtgui::MainWindow win(storage);
    win.show();

    const int code = app.exec();
    storage.close();
    return code;
}
