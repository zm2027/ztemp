#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStackedWidget>
#include <QHBoxLayout>
#include "networkmanager.h"
#include "sidebarwidget.h"
#include "loginwidget.h"
#include "registerwidget.h"
#include "profilewidget.h"
#include "teacherwidget.h"
#include "studentwidget.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onLoginSuccess(int userId, const QString &username, const QString &role, int cls);
    void onLogout();
    void onSidebarNavigate(int pageIndex);

private:
    void showLoginStack(bool show);

    QHBoxLayout    *m_rootLayout;
    SidebarWidget  *m_sidebar;
    QStackedWidget *m_contentStack;
    NetworkManager *m_net;
    LoginWidget    *m_loginWidget;
    RegisterWidget *m_registerWidget;
    ProfileWidget  *m_profileWidget;
    TeacherWidget  *m_teacherWidget;
    StudentWidget  *m_studentWidget;
    QString         m_currentRole;
};

#endif // MAINWINDOW_H
