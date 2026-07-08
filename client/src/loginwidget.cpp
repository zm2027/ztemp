#include "loginwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QPainter>
#include <QMessageBox>

LoginWidget::LoginWidget(NetworkManager *net, QWidget *parent)
    : QWidget(parent), m_net(net)
{
    auto *layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignCenter);

    // 外层水平布局将表单推至中央
    auto *hLayout = new QHBoxLayout;
    hLayout->addStretch();

    auto *centerWidget = new QWidget;
    centerWidget->setFixedWidth(380);
    auto *formLayout = new QVBoxLayout(centerWidget);
    formLayout->setSpacing(12);

    auto *title = new QLabel("<h2>课程教育平台 — 登录</h2>");
    title->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(title);
    formLayout->addSpacing(8);

    auto *form = new QFormLayout;
    form->setSpacing(10);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_usernameEdit = new QLineEdit;
    m_usernameEdit->setPlaceholderText("请输入用户名");
    m_passwordEdit = new QLineEdit;
    m_passwordEdit->setPlaceholderText("请输入密码");
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    // 限制输入框最大宽度，避免过长
    m_usernameEdit->setMaximumWidth(260);
    m_passwordEdit->setMaximumWidth(220);

    form->addRow("用户名：", m_usernameEdit);

    // 密码行：输入框 + 眼睛按钮（按下显示，松开隐藏）
    auto *pwdRow = new QHBoxLayout;
    pwdRow->setSpacing(4);
    pwdRow->addWidget(m_passwordEdit);

    // 用 QPainter 绘制通用眼睛图标
    auto makeEyeIcon = []() {
        QPixmap pm(24, 24);
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing);
        // 外眼眶 — 扁椭圆
        p.setPen(QPen(QColor("#555555"), 2));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(2, 6, 20, 12);
        // 瞳孔 — 小实心圆
        p.setBrush(QColor("#555555"));
        p.drawEllipse(9, 10, 6, 6);
        // 高光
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

    // 按下显示密码，松开恢复隐藏
    connect(eyeBtn, &QPushButton::pressed, this, [this]() {
        m_passwordEdit->setEchoMode(QLineEdit::Normal);
    });
    connect(eyeBtn, &QPushButton::released, this, [this]() {
        m_passwordEdit->setEchoMode(QLineEdit::Password);
    });
    formLayout->addLayout(form);

    m_statusLabel = new QLabel;
    m_statusLabel->setStyleSheet("color: red;");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    formLayout->addWidget(m_statusLabel);

    m_loginBtn = new QPushButton("登  录");
    m_loginBtn->setFixedWidth(340);
    formLayout->addWidget(m_loginBtn, 0, Qt::AlignCenter);

    auto *registerBtn = new QPushButton("没有账号？去注册");
    registerBtn->setFlat(true);
    formLayout->addWidget(registerBtn, 0, Qt::AlignCenter);

    hLayout->addWidget(centerWidget);
    hLayout->addStretch();
    layout->addLayout(hLayout);

    connect(m_loginBtn, &QPushButton::clicked, this, &LoginWidget::onLoginClicked);
    connect(registerBtn, &QPushButton::clicked, this, &LoginWidget::registerRequested);
    connect(m_passwordEdit, &QLineEdit::returnPressed, this, &LoginWidget::onLoginClicked);
}

void LoginWidget::clearFields()
{
    m_usernameEdit->clear();
    m_passwordEdit->clear();
    m_statusLabel->clear();
}

void LoginWidget::onLoginClicked()
{
    QString username = m_usernameEdit->text().trimmed();
    QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty()) {
        m_statusLabel->setText("用户名和密码不能为空");
        return;
    }

    m_loginBtn->setEnabled(false);
    m_statusLabel->setText("登录中...");

    m_net->login(username, password, [this](int code, const QString &msg, const QJsonObject &data) {
        m_loginBtn->setEnabled(true);
        if (code == 0) {
            int userId = data["user_id"].toInt();
            QString role = data["role"].toString();
            int cls = data["class"].toInt();
            emit loginSuccess(userId, data["username"].toString(), role, cls);
        } else {
            m_statusLabel->setText(msg);
        }
    });
}
