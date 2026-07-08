#ifndef REGISTERWIDGET_H
#define REGISTERWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include "networkmanager.h"

class RegisterWidget : public QWidget
{
    Q_OBJECT
public:
    explicit RegisterWidget(NetworkManager *net, QWidget *parent = nullptr);

signals:
    void backToLogin();
    void registered();

private slots:
    void onRegisterClicked();

private:
    NetworkManager *m_net;
    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QSpinBox  *m_classSpin;
    QComboBox *m_roleCombo;
    QLabel    *m_statusLabel;
    QPushButton *m_registerBtn;
};

#endif // REGISTERWIDGET_H
