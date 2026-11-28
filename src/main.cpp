#include <QApplication>
#include <QMessageBox>
#include "data/database.h"
#include "ui/main_window.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QString error;
    if (!Database::connect(error)) {
        QMessageBox::critical(nullptr, "Ошибка подключения к базе данных", error);
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}