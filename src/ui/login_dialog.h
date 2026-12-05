#pragma once

#include <QDialog>
#include "services/auth_service.h"
#include "model/user_role.h"

class QLineEdit;

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(
        bool registrationMode,
        QWidget* parent = nullptr
    );

    UserRole role() const;
    QString login() const;

private slots:
    void onSubmit();
    void onGuest();

private:
    AuthService m_auth;

    bool m_registrationMode;

    UserRole m_role = UserRole::Reader;
    QString m_login;

    QLineEdit* m_loginEdit;
    QLineEdit* m_passwordEdit;
    QLineEdit* m_confirmationEdit = nullptr;
};