#include <QApplication>
#include <QMessageBox>
#include <exception>

#include "data/database.h"
#include "services/auth_service.h"
#include "ui/login_dialog.h"
#include "ui/main_window.h"
#include "data/node_repository.h"
#include "services/audit_service.h"

int main(int argc, char *argv[]){
    QApplication app(argc, argv);

    QString error;

    if (!Database::connect(error)){
        QMessageBox::critical(
            nullptr,
            "Ошибка подключения к базе данных",
            error
        );

        return 1;
    }

    NodeRepository repository;
    repository.initializeNodeHashes();

    try {
        AuthService auth;

        if (!auth.authorExists()){
            LoginDialog registration(true);

            if (registration.exec() != QDialog::Accepted){
                Database::disconnect();
                return 0;
            }
        }

        LoginDialog login(false);

        if (login.exec() != QDialog::Accepted){
            Database::disconnect();
            return 0;
        }

        if (login.role() == UserRole::Reader){
            if (!Database::connectReader(error)){
                QMessageBox::critical(
                    nullptr,
                    "Ошибка подключения читателя",
                    error
                );

                Database::disconnect();
                return 1;
            }
        }

        int result;

        {
            MainWindow window(
                login.role(),
                login.login()
            );
            window.show();

            result = app.exec();
        }

        if (login.role() == UserRole::Author){
            AuditService audit;

            audit.log(
                login.login(),
                "LOGOUT",
                "SUCCESS"
            );
        }

        Database::disconnect();

        return result;
    }
    catch (const std::exception& e){
        QMessageBox::critical(
            nullptr,
            "Ошибка приложения",
            QString::fromUtf8(e.what())
        );

        Database::disconnect();

        return 1;
    }
}