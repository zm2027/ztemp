#include "mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("课程教育平台");
    resize(1100, 720);

    m_net = new NetworkManager(this);

    // ===== 根布局：侧边栏 + 内容区 =====
    auto *central = new QWidget(this);
    m_rootLayout = new QHBoxLayout(central);
    m_rootLayout->setContentsMargins(0, 0, 0, 0);
    m_rootLayout->setSpacing(0);

    // ---- 侧边栏 ----
    m_sidebar = new SidebarWidget;
    m_rootLayout->addWidget(m_sidebar);

    // ---- 内容区 ----
    m_contentStack = new QStackedWidget;
    m_rootLayout->addWidget(m_contentStack, 1);

    setCentralWidget(central);

    // ---- 页面 ----
    m_loginWidget    = new LoginWidget(m_net);
    m_registerWidget = new RegisterWidget(m_net);
    m_profileWidget  = new ProfileWidget(m_net);
    m_teacherWidget  = new TeacherWidget(m_net);
    m_studentWidget  = new StudentWidget(m_net);

    // 内容栈索引: 0=登录, 1=注册, 2=个人中心, 3=教师端, 4=学生端
    m_contentStack->addWidget(m_loginWidget);       // 0
    m_contentStack->addWidget(m_registerWidget);    // 1
    m_contentStack->addWidget(m_profileWidget);     // 2
    m_contentStack->addWidget(m_teacherWidget);     // 3
    m_contentStack->addWidget(m_studentWidget);     // 4

    m_contentStack->setCurrentIndex(0);
    showLoginStack(true);

    // ---- 登录注册信号 ----
    connect(m_loginWidget, &LoginWidget::registerRequested, this, [this]() {
        m_contentStack->setCurrentIndex(1);
    });
    connect(m_registerWidget, &RegisterWidget::backToLogin, this, [this]() {
        m_contentStack->setCurrentIndex(0);
    });
    connect(m_loginWidget, &LoginWidget::loginSuccess, this, &MainWindow::onLoginSuccess);

    // ---- 侧边栏导航 ----
    connect(m_sidebar, &SidebarWidget::navigateTo, this, &MainWindow::onSidebarNavigate);
    connect(m_sidebar, &SidebarWidget::logoutRequested, this, &MainWindow::onLogout);

    // ---- 各页面退出 ----
    connect(m_teacherWidget, &TeacherWidget::logoutRequested, this, &MainWindow::onLogout);
    connect(m_studentWidget, &StudentWidget::logoutRequested, this, &MainWindow::onLogout);
}

// ===========================================================================
// 登录成功
// ===========================================================================
void MainWindow::onLoginSuccess(int userId, const QString &username,
                                const QString &role, int cls)
{
    m_currentRole = role;

    m_sidebar->setUserInfo(username, role, cls);
    m_profileWidget->setUserInfo(userId, username, role, cls);

    if (role == "teacher")
        m_teacherWidget->setUserInfo(userId, username, cls);
    else
        m_studentWidget->setUserInfo(userId, username, cls);

    showLoginStack(false);
    m_contentStack->setCurrentIndex(2);   // 先进个人中心
    m_sidebar->setActiveIndex(0);
}

// ===========================================================================
// 退出
// ===========================================================================
void MainWindow::onLogout()
{
    showLoginStack(true);
    m_contentStack->setCurrentIndex(0);
    m_loginWidget->clearFields();
    m_sidebar->setActiveIndex(-1);
}

// ===========================================================================
// 侧边栏导航
// ===========================================================================
void MainWindow::onSidebarNavigate(int pageIndex)
{
    // pageIndex: 0=个人中心, 1=视频, 2=资源, 3=讨论
    switch (pageIndex) {
    case 0: // 个人中心
        m_contentStack->setCurrentIndex(2);
        m_sidebar->setActiveIndex(0);
        break;
    case 1: // 视频
        if (m_currentRole == "teacher") {
            m_contentStack->setCurrentIndex(3);
            m_teacherWidget->switchToTab("videos");
        } else {
            m_contentStack->setCurrentIndex(4);
            m_studentWidget->switchToTab("videos");
        }
        m_sidebar->setActiveIndex(1);
        break;
    case 2: // 资源
        m_contentStack->setCurrentIndex(4);
        m_studentWidget->switchToTab("resources");
        m_sidebar->setActiveIndex(2);
        break;
    case 3: // 讨论
        if (m_currentRole == "teacher") {
            m_contentStack->setCurrentIndex(3);
            m_teacherWidget->switchToTab("discussion");
        } else {
            m_contentStack->setCurrentIndex(4);
            m_studentWidget->switchToTab("discussion");
        }
        m_sidebar->setActiveIndex(3);
        break;
    }
}

// ===========================================================================
// 登录/非登录状态切换
// ===========================================================================
void MainWindow::showLoginStack(bool show)
{
    m_sidebar->setLoggedIn(!show);
}
