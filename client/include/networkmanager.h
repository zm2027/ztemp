#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonObject>
#include <QJsonArray>
#include <functional>

class NetworkManager : public QObject
{
    Q_OBJECT
public:
    explicit NetworkManager(QObject *parent = nullptr);

    void setBaseUrl(const QString &url);
    QString baseUrl() const;

    using Callback = std::function<void(int code, const QString &msg, const QJsonObject &data)>;

    // ---------- 认证 ----------
    void registerUser(const QString &username, const QString &password,
                      int cls, const QString &profession, Callback cb);
    void login(const QString &username, const QString &password, Callback cb);

    // ---------- 课程 ----------
    void fetchCourses(const QVariantMap &params, Callback cb);
    void uploadCourse(const QString &course, const QString &teacher,
                      int cls, const QString &filePath, Callback cb);

    // ---------- 资源 ----------
    void fetchResources(const QVariantMap &params, Callback cb);
    void uploadResource(const QString &uploader, int cls,
                        const QString &course, const QString &filePath, Callback cb);

    // ---------- 问答 ----------
    void fetchQuestions(const QVariantMap &params, Callback cb);
    void publishQuestion(const QString &uploader, const QString &course,
                         const QString &content, int parentId, int cls, Callback cb);

    // ---------- 管理 ----------
    void fetchStudents(int cls, Callback cb);
    void resetPassword(int userId, Callback cb);
    void deleteStudent(int userId, int operatorId, Callback cb);

    // ---------- 文件下载（按 file_id） ----------
    void downloadFile(int fileId, Callback cb);

    // ---------- 弹幕 ----------
    void fetchDanmakuInit(int videoId, Callback cb);
    void fetchDanmakuPoll(int videoId, int lastId, Callback cb);
    void sendDanmaku(int videoId, const QString &content, int playTime,
                     const QString &sender, int cls, Callback cb);

private:
    QNetworkAccessManager *m_mgr;
    QString m_baseUrl;

    void get(const QString &path, const QVariantMap &params, Callback cb);
    void postJson(const QString &path, const QJsonObject &body, Callback cb);
    void postMultipart(const QString &path, const QMap<QString, QString> &fields,
                       const QString &fileField, const QString &filePath, Callback cb);
};

#endif // NETWORKMANAGER_H
