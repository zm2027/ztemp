#ifndef DISCUSSIONWIDGET_H
#define DISCUSSIONWIDGET_H

#include <QWidget>
#include <QTreeWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QLabel>
#include <QSplitter>
#include "networkmanager.h"

class DiscussionWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DiscussionWidget(NetworkManager *net, bool isStudent,
                              QWidget *parent = nullptr);
    void setUserInfo(int userId, const QString &username, int cls);

private slots:
    void uploadResource();
    void refreshResources();
    void downloadResource();

    void publishQuestion();
    void replyToQuestion();
    void refreshQuestions();
    void onTreeItemClicked(QTreeWidgetItem *item, int column);
    void onTreeItemDoubleClicked(QTreeWidgetItem *item, int column);

private:
    NetworkManager *m_net;
    bool m_isStudent;
    int m_userId = 0;
    QString m_username;
    int m_class = 0;

    QSplitter *m_splitter;

    // ---------- 资源 ----------
    QLineEdit    *m_resCourseEdit;
    QLineEdit    *m_resFileEdit;
    QPushButton  *m_browseResBtn;
    QPushButton  *m_uploadResBtn;
    QLabel       *m_resStatus;
    QTableWidget *m_resTable;
    QPushButton  *m_resRefreshBtn;
    QPushButton  *m_resDownloadBtn;

    // ---------- 问答 ----------
    QLabel       *m_qaTitleLabel;
    QComboBox    *m_qaCourseCombo;
    QPushButton  *m_qaRefreshBtn;
    QTreeWidget  *m_qaTree;
    QLabel       *m_qaSelectedLabel;
    QLineEdit    *m_qaInputEdit;
    QPushButton  *m_qaSubmitBtn;

    int m_selectedPostId = 0;   // 0 = 新问题, >0 = 回复该帖
};

#endif // DISCUSSIONWIDGET_H
