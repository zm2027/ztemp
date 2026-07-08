#ifndef PROFILEWIDGET_H
#define PROFILEWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include "networkmanager.h"

class ProfileWidget : public QWidget
{
    Q_OBJECT
public:
    explicit ProfileWidget(NetworkManager *net, QWidget *parent = nullptr);

    void setUserInfo(int userId, const QString &username, const QString &role, int cls);
    void refreshData();

signals:
    void navigateToVideos();
    void navigateToResources();
    void navigateToDiscussion();

private:
    void buildUi();
    void fetchRecentVideos();
    void fetchRecentResources();
    void fetchRecentQuestions();

    NetworkManager *m_net;
    int m_userId = 0;
    QString m_username;
    QString m_role;
    int m_class = 0;

    // 头像
    QLabel *m_avatarLabel;
    // 信息
    QLabel *m_infoLabel;
    // 最近浏览
    QListWidget *m_recentVideos;
    QListWidget *m_recentQuestions;
    QListWidget *m_recentResources;
};

#endif // PROFILEWIDGET_H
