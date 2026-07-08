#ifndef STUDENTWIDGET_H
#define STUDENTWIDGET_H

#include <QWidget>
#include <QTabWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QSpinBox>
#include "networkmanager.h"

class DiscussionWidget;
class VideoPlayerWidget;

class StudentWidget : public QWidget
{
    Q_OBJECT
public:
    explicit StudentWidget(NetworkManager *net, QWidget *parent = nullptr);
    void setUserInfo(int userId, const QString &username, int cls);
    void switchToTab(const QString &name);

signals:
    void logoutRequested();

private slots:
    void onSearchCourses();
    void onPlayVideo();
    void onDownloadVideo();

    void onSearchResources();
    void onDownloadResource();

private:
    NetworkManager *m_net;
    int m_userId = 0;
    QString m_username;
    int m_class = 0;

    QLabel      *m_infoLabel;
    QTabWidget  *m_tabs;

    // ---- 视频查找 ----
    QLineEdit    *m_tagEdit;
    QLineEdit    *m_teacherEdit;
    QTableWidget *m_courseTable;
    QPushButton  *m_searchVidBtn;
    QPushButton  *m_playBtn;
    QPushButton  *m_downloadVidBtn;
    VideoPlayerWidget *m_player;

    // ---- 资源浏览 ----
    QLineEdit    *m_resCourseEdit;
    QTableWidget *m_resourceTable;
    QPushButton  *m_searchResBtn;
    QPushButton  *m_downloadResBtn;

    // ---- 讨论 ----
    DiscussionWidget *m_discussion;
};

#endif // STUDENTWIDGET_H
