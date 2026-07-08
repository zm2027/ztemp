#include "sidebarwidget.h"
#include <QPainter>
#include <QPixmap>
#include <QFrame>

static QPixmap makeSmallAvatar(const QString &name, int size)
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    uint h = qHash(name);
    QColor bg = QColor::fromHsl(h % 360, 160, 150);
    p.setBrush(bg);
    p.setPen(QPen(Qt::white, 2));
    p.drawEllipse(1, 1, size-2, size-2);
    p.setPen(Qt::white);
    QFont f;
    f.setPixelSize(size * 2 / 5);
    f.setBold(true);
    p.setFont(f);
    p.drawText(QRect(0, 0, size, size), Qt::AlignCenter,
               name.isEmpty() ? "?" : name.left(1).toUpper());
    p.end();
    return pm;
}

SidebarWidget::SidebarWidget(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
}

void SidebarWidget::setUserInfo(const QString &username, const QString &role, int cls)
{
    m_avatarLabel->setPixmap(makeSmallAvatar(username, 56));
    QString roleCn = (role == "teacher") ? "教师" : "学生";
    m_userLabel->setText(
        QString("<b style='font-size:15px;color:white;'>%1</b><br>"
                "<span style='font-size:12px;color:#B0C4DE;'>%2  |  班级 %3</span>")
            .arg(username, roleCn).arg(cls));
}

void SidebarWidget::setActiveIndex(int index)
{
    m_activeIndex = index;
    updateActiveStyle();
}

void SidebarWidget::setLoggedIn(bool loggedIn)
{
    setVisible(loggedIn);
}

// ---------- 导航按钮 ----------
QPushButton *SidebarWidget::makeNavBtn(const QString &text, const QString &emoji)
{
    auto *btn = new QPushButton(emoji + "  " + text);
    btn->setFixedHeight(46);
    btn->setCursor(Qt::PointingHandCursor);
    btn->setCheckable(true);
    btn->setStyleSheet(
        "QPushButton {"
        "  background: transparent; border: none; border-radius: 8px;"
        "  font-size: 14px; color: #C8D6E5; text-align: left;"
        "  padding-left: 18px; margin: 2px 8px;"
        "}"
        "QPushButton:hover {"
        "  background: rgba(255,255,255,0.10); color: #FFFFFF;"
        "}"
        "QPushButton:checked {"
        "  background: rgba(255,255,255,0.18); color: #FFFFFF;"
        "  font-weight: bold;"
        "  border-left: 3px solid #64B5F6;"
        "}"
    );
    return btn;
}

void SidebarWidget::updateActiveStyle()
{
    for (int i = 0; i < m_btns.size(); ++i)
        m_btns[i]->setChecked(i == m_activeIndex);
}

// ---------- 布局 ----------
void SidebarWidget::buildUi()
{
    setFixedWidth(220);
    setStyleSheet("background: #1A2A3A;");

    auto *mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(0, 0, 0, 0);
    mainLay->setSpacing(0);

    // ===== 顶部用户区 =====
    m_topSection = new QWidget;
    m_topSection->setStyleSheet("background: #1F3348;");
    auto *topLay = new QVBoxLayout(m_topSection);
    topLay->setContentsMargins(16, 24, 16, 20);
    topLay->setAlignment(Qt::AlignCenter);

    auto *logoLabel = new QLabel("📚  EduPlatform");
    logoLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #64B5F6;"
                             " padding-bottom: 6px;");
    logoLabel->setAlignment(Qt::AlignCenter);
    topLay->addWidget(logoLabel);

    auto *sep1 = new QFrame;
    sep1->setFrameShape(QFrame::HLine);
    sep1->setStyleSheet("color: rgba(255,255,255,0.10);");
    topLay->addWidget(sep1);
    topLay->addSpacing(8);

    m_avatarLabel = new QLabel;
    m_avatarLabel->setFixedSize(56, 56);
    m_avatarLabel->setAlignment(Qt::AlignCenter);
    m_avatarLabel->setPixmap(makeSmallAvatar("?", 56));
    topLay->addWidget(m_avatarLabel, 0, Qt::AlignCenter);
    topLay->addSpacing(8);

    m_userLabel = new QLabel("未登录");
    m_userLabel->setAlignment(Qt::AlignCenter);
    m_userLabel->setStyleSheet("color: #B0C4DE; font-size: 13px;");
    topLay->addWidget(m_userLabel);

    mainLay->addWidget(m_topSection);

    // ===== 导航按钮区 =====
    auto *sep2 = new QFrame;
    sep2->setFrameShape(QFrame::HLine);
    sep2->setStyleSheet("color: rgba(255,255,255,0.06);");
    mainLay->addWidget(sep2);

    m_navContainer = new QWidget;
    auto *navLay = new QVBoxLayout(m_navContainer);
    navLay->setContentsMargins(0, 8, 0, 8);
    navLay->setSpacing(2);

    auto *navTitle = new QLabel("  导航菜单");
    navTitle->setStyleSheet("font-size: 11px; color: #5A7A9A; padding: 4px 16px;"
                            " font-weight: bold; letter-spacing: 1px;");
    navLay->addWidget(navTitle);

    m_btnProfile    = makeNavBtn("个人中心",    "🏠");
    m_btnVideos     = makeNavBtn("视频学习",    "📹");
    m_btnResources  = makeNavBtn("课程资源",    "📁");
    m_btnDiscussion = makeNavBtn("讨论模块",    "💬");

    navLay->addWidget(m_btnProfile);
    navLay->addWidget(m_btnVideos);
    navLay->addWidget(m_btnResources);
    navLay->addWidget(m_btnDiscussion);

    m_btns = {m_btnProfile, m_btnVideos, m_btnResources, m_btnDiscussion};

    mainLay->addWidget(m_navContainer, 1);

    // ===== 底部退出 =====
    auto *sep3 = new QFrame;
    sep3->setFrameShape(QFrame::HLine);
    sep3->setStyleSheet("color: rgba(255,255,255,0.06);");
    mainLay->addWidget(sep3);

    m_btnLogout = new QPushButton("🚪  退出登录");
    m_btnLogout->setFixedHeight(46);
    m_btnLogout->setCursor(Qt::PointingHandCursor);
    m_btnLogout->setStyleSheet(
        "QPushButton { background: transparent; border: none;"
        "  font-size: 14px; color: #E57373; text-align: left;"
        "  padding-left: 18px; margin: 4px 8px; border-radius: 8px;"
        "}"
        "QPushButton:hover { background: rgba(229,115,115,0.12); }"
    );
    mainLay->addWidget(m_btnLogout);
    mainLay->addSpacing(12);

    // ---- 信号 ----
    connect(m_btnProfile,    &QPushButton::clicked, this, [this]() { emit navigateTo(0); });
    connect(m_btnVideos,     &QPushButton::clicked, this, [this]() { emit navigateTo(1); });
    connect(m_btnResources,  &QPushButton::clicked, this, [this]() { emit navigateTo(2); });
    connect(m_btnDiscussion, &QPushButton::clicked, this, [this]() { emit navigateTo(3); });
    connect(m_btnLogout,     &QPushButton::clicked, this, &SidebarWidget::logoutRequested);

    setLoggedIn(false);
}
