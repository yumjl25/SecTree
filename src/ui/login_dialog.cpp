#include "login_dialog.h"

#include <QApplication>
#include <QEventLoop>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <exception>

LoginDialog::LoginDialog(bool registrationMode, QWidget* parent) : QDialog(parent), m_registrationMode(registrationMode){
    setWindowTitle(registrationMode ? "SecTree — создание автора" : "SecTree — вход");

    setMinimumWidth(420);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(26, 26, 26, 26);
    layout->setSpacing(12);
    auto* brand = new QLabel("SecTree");
    brand->setObjectName("loginBrand");
    brand->setAlignment(Qt::AlignCenter);
    layout->addWidget(brand);

    auto* heading = new QLabel(registrationMode ? "Создание учётной записи автора" : "Вход в базу знаний");

    heading->setAlignment(Qt::AlignCenter);

    layout->addWidget(heading);

    auto* form = new QFormLayout();

    m_loginEdit = new QLineEdit(this);
    m_loginEdit->setMaxLength(64);

    m_passwordEdit = new QLineEdit(this);
    m_passwordEdit->setEchoMode(QLineEdit::Password);

    form->addRow("Логин:", m_loginEdit);
    form->addRow("Пароль:", m_passwordEdit);

    if (registrationMode){
        m_confirmationEdit = new QLineEdit(this);

        m_confirmationEdit->setEchoMode(QLineEdit::Password);

        form->addRow("Повторите пароль:", m_confirmationEdit);
    }

    layout->addLayout(form);

    auto* submitButton = new QPushButton(registrationMode ? "Создать учётную запись" : "Войти", this);

    submitButton->setDefault(true);
    submitButton->setObjectName("primaryButton");

    layout->addWidget(submitButton);

    connect(submitButton, &QPushButton::clicked, this, &LoginDialog::onSubmit);

    if (!registrationMode){
        auto* guestButton = new QPushButton("Войти как читатель", this);

        layout->addWidget(guestButton);

        connect(guestButton, &QPushButton::clicked, this, &LoginDialog::onGuest);
    }

    auto* cancelButton = new QPushButton("Выход", this);

    layout->addWidget(cancelButton);

    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);

    m_loginEdit->setFocus();
}

UserRole LoginDialog::role() const{
    return m_role;
}

QString LoginDialog::login() const{
    return m_login;
}

void LoginDialog::onSubmit(){
    QString login = m_loginEdit->text().trimmed();
    QString password = m_passwordEdit->text();

    auto* submitButton = findChild<QPushButton*>("primaryButton");
    const QString buttonText = submitButton->text();
    submitButton->setText(m_registrationMode ? "Создание учётной записи..." : "Проверка пароля...");
    setEnabled(false);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QApplication::processEvents(QEventLoop::ExcludeUserInputEvents);

    bool waiting = true;
    auto finishWaiting = [&](){
        if (!waiting)
            return;

        QApplication::restoreOverrideCursor();
        setEnabled(true);
        submitButton->setText(buttonText);
        waiting = false;
    };

    try{
        if (m_registrationMode){
            m_auth.registerAuthor(login, password, m_confirmationEdit->text());
            finishWaiting();

            QMessageBox::information(this, "Регистрация", "Учётная запись автора создана");

            accept();
            return;
        }

        LoginResult result = m_auth.login(login, password);
        finishWaiting();

        if (result == LoginResult::Locked){
            QMessageBox::warning(this, "Ошибка входа", "Вход временно заблокирован");

            m_passwordEdit->clear();
            return;
        }

        if (result == LoginResult::InvalidCredentials){
            QMessageBox::warning(this, "Ошибка входа", "Неверный логин или пароль");

            m_passwordEdit->clear();
            m_passwordEdit->setFocus();
            return;
        }

        m_role = UserRole::Author;
        m_login = login;

        accept();
    }
    catch (const std::exception& e){
        finishWaiting();
        QMessageBox::critical(this, "Ошибка", QString::fromUtf8(e.what()));
    }
}

void LoginDialog::onGuest(){
    m_role = UserRole::Reader;
    m_login = "reader";

    accept();
}
