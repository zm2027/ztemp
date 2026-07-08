#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include "networkmanager.h"

class LoginWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LoginWidget(NetworkManager *net, QWidget *parent = nullptr);
    void clearFields();

signals:
    void registerRequested();
    void loginSuccess(int userId, const QString &username, const QString &role, int cls);

private slots:
    void onLoginClicked();

private:
    NetworkManager *m_net;
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QLabel    *m_statusLabel;
    QPushButton *m_loginBtn;
};

#endif // LOGINWIDGET_H
