#include "teacherwidget.h"
#include "discussionwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QGroupBox>
#include <QFormLayout>
#include <QFileDialog>
#include <QHeaderView>
#include <QMessageBox>
#include <QDesktopServices>
#include <QUrl>

TeacherWidget::TeacherWidget(NetworkManager *net, QWidget *parent)
    : QWidget(parent), m_net(net)
{
    auto *mainLayout = new QVBoxLayout(this);

    // ---- 顶部信息栏 ----
    auto *topBar = new QHBoxLayout;
    m_infoLabel = new QLabel;
    topBar->addWidget(m_infoLabel);
    topBar->addStretch();
    auto *logoutBtn = new QPushButton("退出登录");
    connect(logoutBtn, &QPushButton::clicked, this, &TeacherWidget::logoutRequested);
    topBar->addWidget(logoutBtn);
    mainLayout->addLayout(topBar);

    // ---- 选项卡 ----
    m_tabs = new QTabWidget;

    // ========== 选项卡1：上传视频 ==========
    auto *uploadTab = new QWidget;
    auto *uploadLayout = new QVBoxLayout(uploadTab);

    auto *videoGroup = new QGroupBox("上传课程视频");
    auto *vgLayout = new QFormLayout(videoGroup);

    m_courseEdit = new QLineEdit;
    m_courseEdit->setPlaceholderText("例如：高等数学");
    vgLayout->addRow("课程名称：", m_courseEdit);

    m_teacherEdit = new QLineEdit;
    m_teacherEdit->setPlaceholderText("授课教师");
    vgLayout->addRow("授课教师：", m_teacherEdit);

    auto *fileLayout = new QHBoxLayout;
    m_videoFilePath = new QLineEdit;
    m_videoFilePath->setReadOnly(true);
    m_videoFilePath->setPlaceholderText("选择视频文件...");
    m_browseVidBtn = new QPushButton("浏览...");
    fileLayout->addWidget(m_videoFilePath);
    fileLayout->addWidget(m_browseVidBtn);
    vgLayout->addRow("视频文件：", fileLayout);

    m_uploadVidBtn = new QPushButton("上传视频");
    vgLayout->addRow("", m_uploadVidBtn);

    m_uploadStatus = new QLabel;
    m_uploadStatus->setStyleSheet("color: blue;");
    vgLayout->addRow("", m_uploadStatus);

    uploadLayout->addWidget(videoGroup);
    uploadLayout->addStretch();

    connect(m_browseVidBtn, &QPushButton::clicked, this, [this]() {
        QString path = QFileDialog::getOpenFileName(this, "选择视频文件", "",
                                                    "视频文件 (*.mp4 *.avi *.mkv *.mov)");
        if (!path.isEmpty())
            m_videoFilePath->setText(path);
    });
    connect(m_uploadVidBtn, &QPushButton::clicked, this, &TeacherWidget::onUploadVideo);

    {   auto *s = new QScrollArea; s->setWidget(uploadTab); s->setWidgetResizable(true); s->setFrameShape(QFrame::NoFrame); m_tabs->addTab(s, "上传视频"); }

    // ========== 选项卡2：已上传内容 ==========
    auto *myUploadsTab = new QWidget;
    auto *myUploadsLayout = new QVBoxLayout(myUploadsTab);

    auto *myVidGroup = new QGroupBox("我上传的视频");
    auto *myVidLayout = new QVBoxLayout(myVidGroup);

    m_myVideoTable = new QTableWidget;
    m_myVideoTable->setColumnCount(4);
    m_myVideoTable->setHorizontalHeaderLabels({"课程", "教师", "时间", "文件路径"});
    m_myVideoTable->horizontalHeader()->setStretchLastSection(true);
    m_myVideoTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_myVideoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    myVidLayout->addWidget(m_myVideoTable, 1);

    myUploadsLayout->addWidget(myVidGroup, 1);

    {   auto *s = new QScrollArea; s->setWidget(myUploadsTab); s->setWidgetResizable(true); s->setFrameShape(QFrame::NoFrame); m_tabs->addTab(s, "已上传内容"); }

    // ========== 选项卡3：学生管理 ==========
    auto *studentTab = new QWidget;
    auto *studentLayout = new QVBoxLayout(studentTab);

    m_classLabel = new QLabel;
    m_classLabel->setStyleSheet("font-weight: bold; font-size: 14px;");
    studentLayout->addWidget(m_classLabel);

    m_studentTable = new QTableWidget;
    m_studentTable->setColumnCount(3);
    m_studentTable->setHorizontalHeaderLabels({"用户ID", "用户名", "班级"});
    m_studentTable->horizontalHeader()->setStretchLastSection(true);
    m_studentTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_studentTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    studentLayout->addWidget(m_studentTable, 1);

    auto *actionLayout = new QHBoxLayout;
    m_refreshStuBtn = new QPushButton("刷新列表");
    m_resetPwdBtn = new QPushButton("重置密码");
    m_deleteBtn = new QPushButton("删除学生");
    actionLayout->addWidget(m_refreshStuBtn);
    actionLayout->addWidget(m_resetPwdBtn);
    actionLayout->addWidget(m_deleteBtn);
    actionLayout->addStretch();
    studentLayout->addLayout(actionLayout);

    connect(m_refreshStuBtn, &QPushButton::clicked, this, &TeacherWidget::onRefreshStudents);
    connect(m_resetPwdBtn, &QPushButton::clicked, this, &TeacherWidget::onResetPassword);
    connect(m_deleteBtn, &QPushButton::clicked, this, &TeacherWidget::onDeleteStudent);

    {   auto *s = new QScrollArea; s->setWidget(studentTab); s->setWidgetResizable(true); s->setFrameShape(QFrame::NoFrame); m_tabs->addTab(s, "学生管理"); }

    // ========== 选项卡4：讨论模块 ==========
    m_discussion = new DiscussionWidget(m_net, false);
    {   auto *s = new QScrollArea; s->setWidget(m_discussion); s->setWidgetResizable(true); s->setFrameShape(QFrame::NoFrame); m_tabs->addTab(s, "讨论模块"); }

    mainLayout->addWidget(m_tabs);
}

void TeacherWidget::setUserInfo(int userId, const QString &username, int cls)
{
    m_userId = userId;
    m_username = username;
    m_class = cls;
    m_infoLabel->setText(QString("<b>教师</b>：%1  &nbsp;  班级：%2（我管理的班级）")
                             .arg(username).arg(cls));
    m_teacherEdit->setText(username);

    // 学生管理：自动绑定到教师班级
    m_classLabel->setText(QString("📋 班级 %1 的学生列表").arg(cls));

    m_discussion->setUserInfo(userId, username, cls);
    onRefreshStudents();
    refreshMyVideos();
}

void TeacherWidget::onUploadVideo()
{
    QString course = m_courseEdit->text().trimmed();
    QString teacher = m_teacherEdit->text().trimmed();
    QString filePath = m_videoFilePath->text().trimmed();

    if (course.isEmpty() || teacher.isEmpty() || filePath.isEmpty()) {
        m_uploadStatus->setText("请填写完整信息并选择文件");
        return;
    }

    m_uploadVidBtn->setEnabled(false);
    m_uploadStatus->setText("上传中...");

    m_net->uploadCourse(course, teacher, m_class, filePath,
                        [this](int code, const QString &msg, const QJsonObject &) {
        m_uploadVidBtn->setEnabled(true);
        if (code == 0) {
            m_uploadStatus->setText("✅ 上传成功");
            m_courseEdit->clear();
            m_videoFilePath->clear();
            refreshMyVideos();   // 刷新已上传列表
        } else {
            m_uploadStatus->setText("❌ " + msg);
        }
    });
}

void TeacherWidget::refreshMyVideos()
{
    if (m_class == 0) return;

    QVariantMap params;
    params["class"] = m_class;
    params["teacher"] = m_username;

    m_net->fetchCourses(params, [this](int code, const QString &, const QJsonObject &data) {
        if (code != 0) return;
        QJsonArray items = data["items"].toArray();
        m_myVideoTable->setRowCount(items.size());
        for (int i = 0; i < items.size(); ++i) {
            auto obj = items[i].toObject();
            m_myVideoTable->setItem(i, 0, new QTableWidgetItem(obj["course"].toString()));
            m_myVideoTable->setItem(i, 1, new QTableWidgetItem(obj["teacher"].toString()));
            m_myVideoTable->setItem(i, 2, new QTableWidgetItem(obj["time"].toString()));
            m_myVideoTable->setItem(i, 3, new QTableWidgetItem(obj["file_path"].toString()));
        }
    });
}

void TeacherWidget::onRefreshStudents()
{
    if (m_class == 0) return;

    m_net->fetchStudents(m_class, [this](int code, const QString &, const QJsonObject &data) {
        if (code != 0) return;
        QJsonArray items = data["items"].toArray();
        m_studentTable->setRowCount(items.size());
        for (int i = 0; i < items.size(); ++i) {
            auto obj = items[i].toObject();
            m_studentTable->setItem(i, 0, new QTableWidgetItem(QString::number(obj["user_id"].toInt())));
            m_studentTable->setItem(i, 1, new QTableWidgetItem(obj["username"].toString()));
            m_studentTable->setItem(i, 2, new QTableWidgetItem(QString::number(obj["class"].toInt())));
        }
    });
}

void TeacherWidget::onResetPassword()
{
    int row = m_studentTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择一个学生");
        return;
    }
    int userId = m_studentTable->item(row, 0)->text().toInt();
    m_net->resetPassword(userId, [this](int code, const QString &msg, const QJsonObject &) {
        QMessageBox::information(this, code == 0 ? "成功" : "失败", msg);
    });
}

void TeacherWidget::onDeleteStudent()
{
    int row = m_studentTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "提示", "请先选择一个学生");
        return;
    }
    int userId = m_studentTable->item(row, 0)->text().toInt();
    auto ret = QMessageBox::question(this, "确认删除", "确定要删除该学生吗？");
    if (ret != QMessageBox::Yes) return;

    m_net->deleteStudent(userId, m_userId, [this](int code, const QString &msg, const QJsonObject &) {
        QMessageBox::information(this, code == 0 ? "成功" : "失败", msg);
        if (code == 0) onRefreshStudents();
    });
}

void TeacherWidget::switchToTab(const QString &name)
{
    // 选项卡索引: 0=上传视频, 1=已上传内容, 2=学生管理, 3=讨论模块
    if (name == "videos")       m_tabs->setCurrentIndex(0);
    else if (name == "discussion") m_tabs->setCurrentIndex(3);
}
