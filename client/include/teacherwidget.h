#ifndef TEACHERWIDGET_H
#define TEACHERWIDGET_H

#include <QWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include "networkmanager.h"

class DiscussionWidget;

class TeacherWidget : public QWidget
{
    Q_OBJECT
public:
    explicit TeacherWidget(NetworkManager *net, QWidget *parent = nullptr);

    void setUserInfo(int userId, const QString &username, int cls);
    void switchToTab(const QString &name);

signals:
    void logoutRequested();

private slots:
    void onUploadVideo();
    void refreshMyVideos();
    void onRefreshStudents();
    void onResetPassword();
    void onDeleteStudent();

private:
    NetworkManager *m_net;
    int m_userId = 0;
    QString m_username;
    int m_class = 0;

    // UI
    QLabel      *m_infoLabel;
    QTabWidget  *m_tabs;
    DiscussionWidget *m_discussion;

    // ---- 上传视频 ----
    QLineEdit   *m_courseEdit;
    QLineEdit   *m_teacherEdit;
    QLineEdit   *m_videoFilePath;
    QPushButton *m_browseVidBtn;
    QPushButton *m_uploadVidBtn;
    QLabel      *m_uploadStatus;

    // ---- 已上传视频列表 ----
    QTableWidget *m_myVideoTable;

    // ---- 学生管理 ----
    QTableWidget *m_studentTable;
    QLabel       *m_classLabel;
    QPushButton  *m_refreshStuBtn;
    QPushButton  *m_resetPwdBtn;
    QPushButton  *m_deleteBtn;
};

#endif // TEACHERWIDGET_H
