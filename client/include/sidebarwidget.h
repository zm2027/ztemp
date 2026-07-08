#ifndef SIDEBARWIDGET_H
#define SIDEBARWIDGET_H

#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QStackedWidget>

class SidebarWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SidebarWidget(QWidget *parent = nullptr);

    void setUserInfo(const QString &username, const QString &role, int cls);
    void setActiveIndex(int index);
    void setLoggedIn(bool loggedIn);

signals:
    void navigateTo(int pageIndex);   // 0=个人中心, 1=视频, 2=资源, 3=讨论
    void logoutRequested();

private:
    void buildUi();
    QPushButton *makeNavBtn(const QString &text, const QString &emoji);
    void updateActiveStyle();

    QLabel       *m_avatarLabel;
    QLabel       *m_userLabel;
    QPushButton  *m_btnProfile;
    QPushButton  *m_btnVideos;
    QPushButton  *m_btnResources;
    QPushButton  *m_btnDiscussion;
    QPushButton  *m_btnLogout;
    QWidget      *m_navContainer;
    QWidget      *m_topSection;

    QList<QPushButton*> m_btns;
    int m_activeIndex = -1;
};

#endif // SIDEBARWIDGET_H
