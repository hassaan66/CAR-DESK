#include <QApplication>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>
#include <QDir>
#include <QCoreApplication>
#include <QFileInfo>
#include "mainwindow.h"
#include "backend/showroom_backend.h"

namespace {
QString findDbFile() {
    QStringList candidates = {
        QDir(QCoreApplication::applicationDirPath()).filePath("data/showroom.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../data/showroom.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../data/showroom.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../../data/showroom.db"),
        QDir(QCoreApplication::applicationDirPath()).filePath("../../../../data/showroom.db"),
        QDir::current().filePath("data/showroom.db")
    };
    for (const QString &p : candidates) {
        if (QFileInfo::exists(p)) return QDir::cleanPath(p);
    }
    QString dir = QDir(QCoreApplication::applicationDirPath()).filePath("data");
    QDir().mkpath(dir);
    return QDir::cleanPath(QDir(dir).filePath("showroom.db"));
}

bool promptLogin(QString &userOut, QString &roleOut, QWidget *parent = nullptr) {
    QDialog dlg(parent);
    dlg.setWindowTitle("CAR-DESK • Login");
    dlg.setFixedWidth(360);
    dlg.setStyleSheet(
        "QDialog { background-color: #0F172A; color: #F8FAFC; }"
        "QLabel { color: #E2E8F0; font-size: 13px; }"
        "QLineEdit { background-color: #1E293B; color: #F8FAFC; border: 1px solid #334155; border-radius: 6px; padding: 8px; }"
        "QPushButton { background-color: #2563EB; color: #FFFFFF; border: none; border-radius: 6px; padding: 9px 16px; font-weight: 700; }"
        "QPushButton:hover { background-color: #3B82F6; }"
        );

    QVBoxLayout *layout = new QVBoxLayout(&dlg);
    layout->setContentsMargins(22, 20, 22, 20);
    layout->setSpacing(10);

    QLabel *title = new QLabel("Showroom Login", &dlg);
    title->setStyleSheet("font-size: 18px; font-weight: 700;");
    QLabel *hint = new QLabel("Admin: admin / admin123\nUser:  user / user123", &dlg);
    hint->setStyleSheet("color: #94A3B8; font-size: 12px;");

    QLineEdit *txtUser = new QLineEdit(&dlg);
    txtUser->setPlaceholderText("Username");

    QLineEdit *txtPass = new QLineEdit(&dlg);
    txtPass->setPlaceholderText("Password");
    txtPass->setEchoMode(QLineEdit::Password);

    QPushButton *btnLogin = new QPushButton("Sign In", &dlg);

    layout->addWidget(title);
    layout->addWidget(hint);
    layout->addWidget(txtUser);
    layout->addWidget(txtPass);
    layout->addWidget(btnLogin);

    QObject::connect(btnLogin, &QPushButton::clicked, [&]() {
        std::string u = trimText(txtUser->text().toStdString());
        std::string p = trimText(txtPass->text().toStdString());
        std::string role, err;
        if (authenticateUser(u, p, role, &err)) {
            userOut = QString::fromStdString(u);
            roleOut = QString::fromStdString(role);
            dlg.accept();
        } else if (!err.empty()) {
            QMessageBox::critical(&dlg, "Database Error", QString::fromStdString(err));
        } else {
            QMessageBox::warning(&dlg, "Login Failed", "Invalid username or password.");
        }
    });

    return dlg.exec() == QDialog::Accepted;
}
} // namespace

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    std::string dbErr;
    if (!openDatabase(findDbFile().toStdString(), &dbErr)) {
        QMessageBox::critical(nullptr, "Database Error", QString::fromStdString(dbErr));
        return 1;
    }

    while (true) {
        QString loggedUser, loggedRole;
        if (!promptLogin(loggedUser, loggedRole)) {
            break;
        }
        MainWindow w(loggedUser, loggedRole);
        w.show();
        app.exec();
        if (!w.logoutRequested()) {
            break;
        }
    }

    closeDatabase();
    return 0;
}