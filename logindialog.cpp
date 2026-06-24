#include "logindialog.h"

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Login Sistem Nilai Mahasiswa");
    setFixedSize(300, 150);

    QLabel *labelUser = new QLabel("Username:");
    QLabel *labelPass = new QLabel("Password:");
    editUsername = new QLineEdit;
    editPassword = new QLineEdit;
    editPassword->setEchoMode(QLineEdit::Password);

    btnLogin = new QPushButton("Login");
    btnCancel = new QPushButton("Batal");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QHBoxLayout *row1 = new QHBoxLayout;
    row1->addWidget(labelUser);
    row1->addWidget(editUsername);
    QHBoxLayout *row2 = new QHBoxLayout;
    row2->addWidget(labelPass);
    row2->addWidget(editPassword);
    QHBoxLayout *row3 = new QHBoxLayout;
    row3->addStretch();
    row3->addWidget(btnLogin);
    row3->addWidget(btnCancel);

    mainLayout->addLayout(row1);
    mainLayout->addLayout(row2);
    mainLayout->addLayout(row3);

    connect(btnLogin, &QPushButton::clicked, this, &LoginDialog::onLoginClicked);
    connect(btnCancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(editPassword, &QLineEdit::returnPressed, this, &LoginDialog::onLoginClicked);
}

void LoginDialog::onLoginClicked()
{
    QString user = editUsername->text().trimmed();
    QString pass = editPassword->text().trimmed();

    if (user == "admin" && pass == "password") {
        username = user;
        role = "Administrator";
        accept();
    } else if (user == "dosen" && pass == "dosen123") {
        username = user;
        role = "Dosen";
        accept();
    } else {
        QMessageBox::warning(this, "Login Gagal", "Username atau password salah!");
        editPassword->clear();
        editPassword->setFocus();
    }
}

QString LoginDialog::getUsername() const
{
    return username;
}

QString LoginDialog::getRole() const
{
    return role;
}