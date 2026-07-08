#include "studentwidget.h"
#include "discussionwidget.h"
#include "videoplayerwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>

StudentWidget::StudentWidget(NetworkManager *net, QWidget *parent)
    : QWidget(parent), m_net(net)
{
    auto *mainLayout = new QVBoxLayout(this);

    // ---- 顶部信息栏 ----
    auto *topBar = new QHBoxLayout;
    m_infoLabel = new QLabel;
    topBar->addWidget(m_infoLabel);
    topBar->addStretch();
    auto *logoutBtn = new QPushButton("退出登录");
    connect(logoutBtn, &QPushButton::clicked, this, &StudentWidget::logoutRequested);
    topBar->addWidget(logoutBtn);
    mainLayout->addLayout(topBar);

    // ---- 选项卡 ----
    m_tabs = new QTabWidget;

    // ========== 选项卡1：视频学习 ==========
    auto *videoTab = new QWidget;
    auto *videoLayout = new QVBoxLayout(videoTab);

    auto *searchGroup = new QGroupBox("搜索课程视频");
    auto *searchLayout = new QHBoxLayout(searchGroup);

    searchLayout->addWidget(new QLabel("关键词："));
    m_tagEdit = new QLineEdit;
    m_tagEdit->setPlaceholderText("课程名、标签");
    searchLayout->addWidget(m_tagEdit);

    searchLayout->addWidget(new QLabel("教师："));
    m_teacherEdit = new QLineEdit;
    m_teacherEdit->setPlaceholderText("授课教师");
    searchLayout->addWidget(m_teacherEdit);

    m_searchVidBtn = new QPushButton("搜索");
    searchLayout->addWidget(m_searchVidBtn);
    videoLayout->addWidget(searchGroup);

    m_courseTable = new QTableWidget;
    m_courseTable->setColumnCount(4);
    m_courseTable->setHorizontalHeaderLabels({"课程", "教师", "时间", "文件路径"});
    m_courseTable->horizontalHeader()->setStretchLastSection(true);
    m_courseTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_courseTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    videoLayout->addWidget(m_courseTable, 1);

    auto *actionLayout = new QHBoxLayout;
    m_playBtn = new QPushButton("在线播放");
    m_downloadVidBtn = new QPushButton("下载视频");
    actionLayout->addWidget(m_playBtn);
    actionLayout->addWidget(m_downloadVidBtn);
    actionLayout->addStretch();
    videoLayout->addLayout(actionLayout);

    m_player = new VideoPlayerWidget;
    m_player->setMinimumHeight(300);
    videoLayout->addWidget(m_player);

    connect(m_searchVidBtn, &QPushButton::clicked, this, &StudentWidget::onSearchCourses);
    connect(m_playBtn, &QPushButton::clicked, this, &StudentWidget::onPlayVideo);
    connect(m_downloadVidBtn, &QPushButton::clicked, this, &StudentWidget::onDownloadVideo);

    {   auto *s = new QScrollArea; s->setWidget(videoTab); s->setWidgetResizable(true); s->setFrameShape(QFrame::NoFrame); m_tabs->addTab(s, "视频学习"); }

    // ========== 选项卡2：课程资源 ==========
    auto *resTab = new QWidget;
    auto *resLayout = new QVBoxLayout(resTab);

    auto *resSearchGroup = new QGroupBox("搜索讨论区资源");
    auto *resSearchLayout = new QHBoxLayout(resSearchGroup);

    resSearchLayout->addWidget(new QLabel("课程名："));
    m_resCourseEdit = new QLineEdit;
    m_resCourseEdit->setPlaceholderText("按课程名称筛选（留空显示全部）");
    resSearchLayout->addWidget(m_resCourseEdit);

    m_searchResBtn = new QPushButton("搜索资源");
    resSearchLayout->addWidget(m_searchResBtn);
    resLayout->addWidget(resSearchGroup);

    m_resourceTable = new QTableWidget;
    m_resourceTable->setColumnCount(4);
    m_resourceTable->setHorizontalHeaderLabels({"上传者", "课程", "时间", "文件路径"});
    m_resourceTable->horizontalHeader()->setStretchLastSection(true);
    m_resourceTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_resourceTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    resLayout->addWidget(m_resourceTable, 1);

    auto *resActionLayout = new QHBoxLayout;
    m_downloadResBtn = new QPushButton("下载选中资源");
    resActionLayout->addWidget(m_downloadResBtn);
    resActionLayout->addStretch();
    resLayout->addLayout(resActionLayout);

    connect(m_searchResBtn, &QPushButton::clicked, this, &StudentWidget::onSearchResources);
    connect(m_downloadResBtn, &QPushButton::clicked, this, &StudentWidget::onDownloadResource);

    {   auto *s = new QScrollArea; s->setWidget(resTab); s->setWidgetResizable(true); s->setFrameShape(QFrame::NoFrame); m_tabs->addTab(s, "课程资源"); }

    // ========== 选项卡3：讨论模块 ==========
    m_discussion = new DiscussionWidget(m_net, true);
    {   auto *s = new QScrollArea; s->setWidget(m_discussion); s->setWidgetResizable(true); s->setFrameShape(QFrame::NoFrame); m_tabs->addTab(s, "讨论模块"); }

    mainLayout->addWidget(m_tabs);
}

void StudentWidget::setUserInfo(int userId, const QString &username, int cls)
{
    m_userId = userId;
    m_username = username;
    m_class = cls;
    m_infoLabel->setText(QString("<b>学生</b>：%1  &nbsp;  班级：%2")
                             .arg(username).arg(cls));
    m_discussion->setUserInfo(userId, username, cls);
    onSearchCourses();
    onSearchResources();
}

// ---------------------------------------------------------------------------
// 视频搜索
// ---------------------------------------------------------------------------
void StudentWidget::onSearchCourses()
{
    QVariantMap params;
    params["class"] = m_class;

    QString tag = m_tagEdit->text().trimmed();
    if (!tag.isEmpty()) params["tag"] = tag;

    QString teacher = m_teacherEdit->text().trimmed();
    if (!teacher.isEmpty()) params["teacher"] = teacher;

    m_net->fetchCourses(params, [this](int code, const QString &, const QJsonObject &data) {
        if (code != 0) return;
        QJsonArray items = data["items"].toArray();
        m_courseTable->setRowCount(items.size());
        for (int i = 0; i < items.size(); ++i) {
            auto obj = items[i].toObject();
            m_courseTable->setItem(i, 0, new QTableWidgetItem(obj["course"].toString()));
            m_courseTable->setItem(i, 1, new QTableWidgetItem(obj["teacher"].toString()));
            m_courseTable->setItem(i, 2, new QTableWidgetItem(obj["time"].toString()));
            m_courseTable->setItem(i, 3, new QTableWidgetItem(obj["file_path"].toString()));
        }
    });
}

void StudentWidget::onPlayVideo()
{
    int row = m_courseTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择一门课程");
        return;
    }

    QString filePath = m_courseTable->item(row, 3)->text();
    QString url = m_net->baseUrl() + "/api/files/" + filePath;
    m_player->playFile(url);
}

void StudentWidget::onDownloadVideo()
{
    int row = m_courseTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择一门课程");
        return;
    }

    QString filePath = m_courseTable->item(row, 3)->text();
    QString url = m_net->baseUrl() + "/api/files/" + filePath;
    QDesktopServices::openUrl(QUrl(url));
}

// ---------------------------------------------------------------------------
// 资源搜索
// ---------------------------------------------------------------------------
void StudentWidget::onSearchResources()
{
    if (m_class == 0) return;

    QVariantMap params;
    params["class"] = m_class;

    QString course = m_resCourseEdit->text().trimmed();
    if (!course.isEmpty()) params["course"] = course;

    m_net->fetchResources(params, [this](int code, const QString &, const QJsonObject &data) {
        if (code != 0) {
            // 可能是空数据
            m_resourceTable->setRowCount(0);
            return;
        }
        QJsonArray items = data["items"].toArray();
        m_resourceTable->setRowCount(items.size());
        for (int i = 0; i < items.size(); ++i) {
            auto obj = items[i].toObject();
            m_resourceTable->setItem(i, 0, new QTableWidgetItem(obj["uploader"].toString()));
            m_resourceTable->setItem(i, 1, new QTableWidgetItem(obj["course"].toString()));
            m_resourceTable->setItem(i, 2, new QTableWidgetItem(obj["time"].toString()));
            m_resourceTable->setItem(i, 3, new QTableWidgetItem(obj["file_path"].toString()));
        }
    });
}

void StudentWidget::onDownloadResource()
{
    int row = m_resourceTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择一个资源");
        return;
    }

    QString filePath = m_resourceTable->item(row, 3)->text();
    QString url = m_net->baseUrl() + "/api/files/" + filePath;
    QDesktopServices::openUrl(QUrl(url));
}

void StudentWidget::switchToTab(const QString &name)
{
    if (name == "videos")       m_tabs->setCurrentIndex(0);
    else if (name == "resources") m_tabs->setCurrentIndex(1);
    else if (name == "discussion") m_tabs->setCurrentIndex(2);
}
