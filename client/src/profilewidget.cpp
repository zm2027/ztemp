#include "profilewidget.h"
#include <QHBoxLayout>
#include <QPainter>
#include <QPixmap>
#include <QFrame>
#include <QJsonArray>
#include <QJsonObject>
#include <QFont>
#include <QGraphicsDropShadowEffect>
#include <QScrollArea>

// ===========================================================================
// 辅助
// ===========================================================================
static QPixmap makeAvatar(const QString &name, int size)
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    uint h = qHash(name);
    QColor c1 = QColor::fromHsl(h % 360, 170, 155);
    QColor c2 = c1.darker(120);
    QRadialGradient rg(size/2, size/2, size/2);
    rg.setColorAt(0, c1.lighter(115));
    rg.setColorAt(1, c2);
    p.setBrush(rg);
    p.setPen(QPen(Qt::white, 3));
    p.drawEllipse(2, 2, size-4, size-4);
    p.setPen(Qt::white);
    QFont f;
    f.setPixelSize(size * 2 / 5);
    f.setBold(true);
    p.setFont(f);
    p.drawText(QRect(1, 0, size, size), Qt::AlignCenter,
               name.isEmpty() ? "?" : name.left(1).toUpper());
    p.end();
    return pm;
}

static void addShadow(QWidget *w, int r = 6, const QColor &c = QColor(0,0,0,20))
{
    auto *s = new QGraphicsDropShadowEffect;
    s->setBlurRadius(r); s->setColor(c); s->setOffset(0, 2);
    w->setGraphicsEffect(s);
}

// ---------- 带彩色标题的卡片 ----------
static QFrame *makeCard(const QString &title, const QString &emoji,
                        const QString &accent, const QString &bg)
{
    auto *card = new QFrame;
    card->setStyleSheet(QString(
        "QFrame { background: %2; border-radius: 10px;"
        "  border: 1px solid %1; }").arg(accent, bg));
    addShadow(card);
    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(14, 8, 10, 6);
    lay->setSpacing(4);
    auto *tl = new QLabel(QString("<b>%1 %2</b>").arg(emoji, title));
    tl->setStyleSheet(QString("font-size: 14px; color: %1; padding: 2px 0;").arg(accent));
    lay->addWidget(tl);
    return card;
}

static QListWidget *makeList()
{
    auto *w = new QListWidget;
    w->setMaximumHeight(82);
    w->setFrameShape(QFrame::NoFrame);
    w->setStyleSheet(
        "QListWidget { background: transparent; font-size: 13px; color: #3A4A5A; }"
        "QListWidget::item { padding: 2px 4px; border-bottom: 1px solid rgba(0,120,212,0.08); }"
        "QListWidget::item:hover { color: #0078D4; background: rgba(0,120,212,0.04); border-radius: 4px; }"
    );
    return w;
}

// ===========================================================================
// ProfileWidget
// ===========================================================================
ProfileWidget::ProfileWidget(NetworkManager *net, QWidget *parent)
    : QWidget(parent), m_net(net)
{
    buildUi();
}

void ProfileWidget::setUserInfo(int userId, const QString &username,
                                const QString &role, int cls)
{
    m_userId = userId;
    m_username = username;
    m_role = role;
    m_class = cls;
    m_avatarLabel->setPixmap(makeAvatar(username, 110));

    QString icon = (role == "teacher") ? "👨‍🏫" : "👩‍🎓";
    QString cn   = (role == "teacher") ? "教师" : "学生";
    m_infoLabel->setText(
        QString("<div style='line-height:1.9; font-size:14px; color:#2C3E50;'>"
                "<span style='font-size:20px; font-weight:bold; color:#1565C0;'>%1 %2</span><br>"
                "用户名: <b style='color:#1A2A3A;'>%3</b><br>"
                "班　级: <b style='color:#1A2A3A;'>%4</b>"
                "</div>").arg(icon, cn, username).arg(cls));
    refreshData();
}

void ProfileWidget::refreshData()
{
    fetchRecentVideos();
    fetchRecentQuestions();
    fetchRecentResources();
}

// ===========================================================================
// 布局 — 蓝色主题
// ===========================================================================
void ProfileWidget::buildUi()
{
    // 外层滚动
    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet("QScrollArea { background: #EEF2F7; border: none; }");

    auto *container = new QWidget;
    container->setStyleSheet("background: #EEF2F7;");
    auto *outer = new QVBoxLayout(container);
    outer->setContentsMargins(28, 20, 28, 20);

    // ---- 标题条 ----
    auto *titleBar = new QFrame;
    titleBar->setStyleSheet(
        "QFrame { background: qlineargradient(x1:0,y1:0,x2:1,y2:0,"
        "  stop:0 #1565C0, stop:1 #1976D2);"
        "  border-radius: 12px; }");
    addShadow(titleBar, 10, QColor(21,101,192,60));
    auto *titleLay = new QHBoxLayout(titleBar);
    auto *titleLbl = new QLabel("🏠  个人中心");
    titleLbl->setStyleSheet("font-size: 20px; font-weight: bold; color: white;"
                            " padding: 12px 20px;");
    titleLay->addWidget(titleLbl);
    titleLay->addStretch();
    outer->addWidget(titleBar);
    outer->addSpacing(18);

    // ---- 主体行 ----
    auto *bodyRow = new QHBoxLayout;
    bodyRow->setSpacing(18);

    // ===== 左栏：头像 + 信息 =====
    auto *leftPanel = new QFrame;
    leftPanel->setStyleSheet(
        "QFrame { background: #FFFFFF; border-radius: 14px;"
        "  border: 1px solid #D5DEE8; }");
    leftPanel->setFixedWidth(220);
    addShadow(leftPanel, 8);
    auto *leftLay = new QVBoxLayout(leftPanel);
    leftLay->setContentsMargins(18, 22, 18, 22);
    leftLay->setAlignment(Qt::AlignTop);
    leftLay->setSpacing(14);

    // 头像
    m_avatarLabel = new QLabel;
    m_avatarLabel->setFixedSize(110, 110);
    m_avatarLabel->setAlignment(Qt::AlignCenter);
    m_avatarLabel->setPixmap(makeAvatar("?", 110));
    leftLay->addWidget(m_avatarLabel, 0, Qt::AlignCenter);

    // 分割
    auto *sep = new QFrame;
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("color: #E0E6EE;");
    leftLay->addWidget(sep);

    // 信息卡片
    auto *infoCard = new QFrame;
    infoCard->setStyleSheet(
        "QFrame { background: #F4F8FD; border-radius: 10px;"
        "  border-left: 4px solid #1565C0; }");
    auto *infoLay = new QVBoxLayout(infoCard);
    infoLay->setContentsMargins(14, 12, 12, 12);
    m_infoLabel = new QLabel("加载中…");
    m_infoLabel->setWordWrap(true);
    infoLay->addWidget(m_infoLabel);
    leftLay->addWidget(infoCard);

    bodyRow->addWidget(leftPanel);

    // ===== 右区：三张蓝色调卡片 =====
    auto *rightArea = new QWidget;
    auto *rightLay = new QVBoxLayout(rightArea);
    rightLay->setContentsMargins(0, 0, 0, 0);
    rightLay->setSpacing(12);

    // 视频卡片 — 深蓝
    auto *vc = makeCard("最近视频", "📹", "#1565C0", "#F0F6FF");
    auto *vl = qobject_cast<QVBoxLayout*>(vc->layout());
    m_recentVideos = makeList();
    vl->addWidget(m_recentVideos);
    rightLay->addWidget(vc);

    // 讨论卡片 — 中蓝
    auto *qc = makeCard("最近讨论", "💬", "#1976D2", "#F3F8FF");
    auto *ql = qobject_cast<QVBoxLayout*>(qc->layout());
    m_recentQuestions = makeList();
    ql->addWidget(m_recentQuestions);
    rightLay->addWidget(qc);

    // 资料卡片 — 浅蓝
    auto *rc = makeCard("最近资料", "📁", "#42A5F5", "#F7FAFF");
    auto *rl = qobject_cast<QVBoxLayout*>(rc->layout());
    m_recentResources = makeList();
    rl->addWidget(m_recentResources);
    rightLay->addWidget(rc);

    bodyRow->addWidget(rightArea, 1);
    outer->addLayout(bodyRow, 1);

    // 放入滚动区
    auto *scrollLay = new QVBoxLayout(this);
    scrollLay->setContentsMargins(0,0,0,0);
    scroll->setWidget(container);
    scrollLay->addWidget(scroll);
}

// ===========================================================================
// 数据
// ===========================================================================
void ProfileWidget::fetchRecentVideos()
{
    if (m_class == 0) return;
    QVariantMap p; p["class"] = m_class;
    m_net->fetchCourses(p, [this](int code, const QString &, const QJsonObject &d) {
        m_recentVideos->clear();
        if (code != 0) { m_recentVideos->addItem("暂无数据"); return; }
        QJsonArray arr = d["items"].toArray();
        int n = qMin(arr.size(), 5);
        for (int i = 0; i < n; ++i) {
            auto o = arr[i].toObject();
            m_recentVideos->addItem("▶  " + o["course"].toString()
                                    + "  —  " + o["teacher"].toString());
        }
        if (n == 0) m_recentVideos->addItem("(暂无视频)");
    });
}

void ProfileWidget::fetchRecentResources()
{
    if (m_class == 0) return;
    QVariantMap p; p["class"] = m_class;
    m_net->fetchResources(p, [this](int code, const QString &, const QJsonObject &d) {
        m_recentResources->clear();
        if (code != 0) { m_recentResources->addItem("暂无数据"); return; }
        QJsonArray arr = d["items"].toArray();
        int n = qMin(arr.size(), 5);
        for (int i = 0; i < n; ++i) {
            auto o = arr[i].toObject();
            m_recentResources->addItem("📎  " + o["course"].toString()
                                       + "  —  " + o["uploader"].toString());
        }
        if (n == 0) m_recentResources->addItem("(暂无资料)");
    });
}

void ProfileWidget::fetchRecentQuestions()
{
    if (m_class == 0) return;
    QVariantMap p; p["class"] = m_class;
    m_net->fetchQuestions(p, [this](int code, const QString &, const QJsonObject &d) {
        m_recentQuestions->clear();
        if (code != 0) { m_recentQuestions->addItem("暂无数据"); return; }
        QJsonArray arr = d["items"].toArray();
        int n = 0;
        for (int i = 0; i < arr.size() && n < 5; ++i) {
            auto o = arr[i].toObject();
            if (o["parent_id"].toInt() == 0) {
                QString t = o["content"].toString();
                if (t.length() > 25) t = t.left(25) + "…";
                m_recentQuestions->addItem("💬  " + t + "  —  " + o["uploader"].toString());
                ++n;
            }
        }
        if (n == 0) m_recentQuestions->addItem("(暂无讨论)");
    });
}
