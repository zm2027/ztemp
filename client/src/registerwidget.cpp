#include "registerwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QPainter>
#include <QMessageBox>

RegisterWidget::RegisterWidget(NetworkManager *net, QWidget *parent)
    : QWidget(parent), m_net(net)
{
    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);

    // 水平居中容器
    auto *hLayout = new QHBoxLayout;
    hLayout->addStretch();

    auto *centerWidget = new QWidget;
    centerWidget->setFixedWidth(420);
    auto *formLayout = new QVBoxLayout(centerWidget);
    formLayout->setSpacing(12);

    auto *title = new QLabel("<h2>注册新账号</h2>");
    title->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(title);
    formLayout->addSpacing(8);

    auto *form = new QFormLayout;
    form->setSpacing(10);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_usernameEdit = new QLineEdit;
    m_usernameEdit->setPlaceholderText("请输入用户名");
    m_usernameEdit->setMaximumWidth(280);
    form->addRow("用户名：", m_usernameEdit);

    m_passwordEdit = new QLineEdit;
    m_passwordEdit->setPlaceholderText("6-18位，需含大小写字母、数字、特殊字符");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setMaximumWidth(240);

    // 密码行：输入框 + 眼睛按钮
    auto *pwdRow = new QHBoxLayout;
    pwdRow->setSpacing(4);
    pwdRow->addWidget(m_passwordEdit);

    auto makeEyeIcon = []() {
        QPixmap pm(24, 24);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#555555"), 2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(2, 6, 20, 12);
        p.setBrush(QColor("#555555"));
        p.drawEllipse(9, 10, 6, 6);
        p.setBrush(Qt::white);
        p.drawEllipse(11, 11, 3, 3);
        p.end();
        return QIcon(pm);
    };

    auto *eyeBtn = new QPushButton;
    eyeBtn->setIcon(makeEyeIcon());
    eyeBtn->setIconSize(QSize(22, 22));
    eyeBtn->setFixedSize(36, 32);
    eyeBtn->setToolTip("按住显示密码，松开隐藏");
    eyeBtn->setStyleSheet(
        "QPushButton { background: #F0F4F8; border: 1px solid #D0D0D0; "
        "border-radius: 5px; padding: 0; }"
        "QPushButton:hover { background: #E0E8F0; border: 1px solid #0078D4; }"
        "QPushButton:pressed { background: #D0E0F0; }"
    );
    pwdRow->addWidget(eyeBtn);
    form->addRow("密  码：", pwdRow);

    connect(eyeBtn, &QPushButton::pressed, this, [this]() {
        m_passwordEdit->setEchoMode(QLineEdit::Normal);
    });
    connect(eyeBtn, &QPushButton::released, this, [this]() {
        m_passwordEdit->setEchoMode(QLineEdit::Password);
    });

    m_classSpin = new QSpinBox;
    m_classSpin->setRange(1, 99);
    m_classSpin->setValue(1);
    m_classSpin->setMaximumWidth(120);
    form->addRow("班级号：", m_classSpin);

    m_roleCombo = new QComboBox;
    m_roleCombo->addItem("学生", "student");
    m_roleCombo->addItem("教师", "teacher");
    m_roleCombo->setMaximumWidth(120);
    form->addRow("角色：", m_roleCombo);

    formLayout->addLayout(form);

    m_statusLabel = new QLabel;
    m_statusLabel->setStyleSheet("color: red;");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(m_statusLabel);

    m_registerBtn = new QPushButton("注  册");
    m_registerBtn->setFixedWidth(380);
    formLayout->addWidget(m_registerBtn, 0, Qt::AlignCenter);

    auto *backBtn = new QPushButton("返回登录");
    backBtn->setFlat(true);
    formLayout->addWidget(backBtn, 0, Qt::AlignCenter);

    hLayout->addWidget(centerWidget);
    hLayout->addStretch();
    layout->addLayout(hLayout);

    connect(m_registerBtn, &QPushButton::clicked, this, &RegisterWidget::onRegisterClicked);
    connect(backBtn, &QPushButton::clicked, this, &RegisterWidget::backToLogin);
}

void RegisterWidget::onRegisterClicked()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();
    int cls = m_classSpin->value();
    QString profession = m_roleCombo->currentData().toString();

    if (username.isEmpty() || password.isEmpty()) {
        m_statusLabel->setText("用户名和密码不能为空");
        return;
    }

    m_registerBtn->setEnabled(false);
    m_statusLabel->setText("注册中...");

    m_net->registerUser(username, password, cls, profession,
                        [this](int code, const QString &msg, const QJsonObject &) {
        m_registerBtn->setEnabled(true);
        if (code == 0) {
            QMessageBox::information(this, "注册成功", "账号注册成功，请返回登录。");
            emit backToLogin();
        } else {
            m_statusLabel->setText(msg);
        }
    });
}
