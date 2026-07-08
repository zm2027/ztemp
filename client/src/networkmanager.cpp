#include "networkmanager.h"
#include <QHttpMultiPart>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QUrlQuery>

NetworkManager::NetworkManager(QObject *parent)
    : QObject(parent)
    , m_mgr(new QNetworkAccessManager(this))
    , m_baseUrl("http://localhost:5000")
{
}

void NetworkManager::setBaseUrl(const QString &url) { m_baseUrl = url; }
QString NetworkManager::baseUrl() const { return m_baseUrl; }

// ---------------------------------------------------------------------------
// 内部 HTTP 辅助
// ---------------------------------------------------------------------------
void NetworkManager::get(const QString &path, const QVariantMap &params, Callback cb)
{
    QUrl url(m_baseUrl + path);
    if (!params.isEmpty()) {
        QUrlQuery q;
        for (auto it = params.begin(); it != params.end(); ++it)
            q.addQueryItem(it.key(), it.value().toString());
        url.setQuery(q);
    }

    auto *reply = m_mgr->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        if (reply->error() != QNetworkReply::NoError) {
            cb(1, reply->errorString(), {});
        } else {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto obj = doc.object();
            // data 可能是 object 或 array（服务端列表接口返回 array）
            QJsonObject dataObj;
            if (obj["data"].isObject())
                dataObj = obj["data"].toObject();
            else if (obj["data"].isArray())
                dataObj["items"] = obj["data"].toArray();
            cb(obj["code"].toInt(), obj["msg"].toString(), dataObj);
        }
        reply->deleteLater();
    });
}

void NetworkManager::postJson(const QString &path, const QJsonObject &body, Callback cb)
{
    QNetworkRequest req(QUrl(m_baseUrl + path));
    req.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    auto *reply = m_mgr->post(req, QJsonDocument(body).toJson());
    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        if (reply->error() != QNetworkReply::NoError) {
            cb(1, reply->errorString(), {});
        } else {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto obj = doc.object();
            // data 可能是 object 或 array
            QJsonObject dataObj;
            if (obj["data"].isObject())
                dataObj = obj["data"].toObject();
            else if (obj["data"].isArray())
                dataObj["items"] = obj["data"].toArray();
            cb(obj["code"].toInt(), obj["msg"].toString(), dataObj);
        }
        reply->deleteLater();
    });
}

void NetworkManager::postMultipart(const QString &path,
                                   const QMap<QString, QString> &fields,
                                   const QString &fileField,
                                   const QString &filePath,
                                   Callback cb)
{
    auto *multi = new QHttpMultiPart(QHttpMultiPart::FormDataType);

    for (auto it = fields.begin(); it != fields.end(); ++it) {
        auto *textPart = new QHttpPart;
        textPart->setHeader(QNetworkRequest::ContentDispositionHeader,
                            QString("form-data; name=\"%1\"").arg(it.key()));
        textPart->setBody(it.value().toUtf8());
        multi->append(*textPart);
    }

    if (!filePath.isEmpty()) {
        auto *file = new QFile(filePath);
        if (file->open(QIODevice::ReadOnly)) {
            auto *filePart = new QHttpPart;
            filePart->setHeader(QNetworkRequest::ContentTypeHeader, "application/octet-stream");
            filePart->setHeader(QNetworkRequest::ContentDispositionHeader,
                                QString("form-data; name=\"%1\"; filename=\"%2\"")
                                    .arg(fileField, QFileInfo(filePath).fileName()));
            filePart->setBodyDevice(file);
            file->setParent(multi);
            multi->append(*filePart);
        }
    }

    QNetworkRequest req(QUrl(m_baseUrl + path));
    auto *reply = m_mgr->post(req, multi);
    multi->setParent(reply);

    connect(reply, &QNetworkReply::finished, this, [reply, cb]() {
        if (reply->error() != QNetworkReply::NoError) {
            cb(1, reply->errorString(), {});
        } else {
            auto doc = QJsonDocument::fromJson(reply->readAll());
            auto obj = doc.object();
            cb(obj["code"].toInt(), obj["msg"].toString(), {});
        }
        reply->deleteLater();
    });
}

// ---------------------------------------------------------------------------
// 公开 API
// ---------------------------------------------------------------------------
void NetworkManager::registerUser(const QString &username, const QString &password,
                                  int cls, const QString &profession, Callback cb)
{
    QJsonObject body;
    body["username"] = username;
    body["password"] = password;
    body["class"] = cls;
    body["profession"] = profession;
    postJson("/api/auth/register", body, cb);
}

void NetworkManager::login(const QString &username, const QString &password, Callback cb)
{
    QJsonObject body;
    body["username"] = username;
    body["password"] = password;
    postJson("/api/auth/login", body, cb);
}

void NetworkManager::fetchCourses(const QVariantMap &params, Callback cb)
{
    get("/api/courses", params, cb);
}

void NetworkManager::uploadCourse(const QString &course, const QString &teacher,
                                  int cls, const QString &filePath, Callback cb)
{
    QMap<QString, QString> fields;
    fields["course"] = course;
    fields["teacher"] = teacher;
    fields["class"] = QString::number(cls);
    postMultipart("/api/courses/upload", fields, "file", filePath, cb);
}

void NetworkManager::fetchResources(const QVariantMap &params, Callback cb)
{
    get("/api/resources", params, cb);
}

void NetworkManager::uploadResource(const QString &uploader, int cls,
                                    const QString &course, const QString &filePath, Callback cb)
{
    QMap<QString, QString> fields;
    fields["uploader"] = uploader;
    fields["class"] = QString::number(cls);
    fields["course"] = course;
    postMultipart("/api/resources/upload", fields, "file", filePath, cb);
}

void NetworkManager::fetchQuestions(const QVariantMap &params, Callback cb)
{
    get("/api/questions", params, cb);
}

void NetworkManager::publishQuestion(const QString &uploader, const QString &course,
                                     const QString &content, int parentId, int cls, Callback cb)
{
    QJsonObject body;
    body["uploader"] = uploader;
    body["course"] = course;
    body["content"] = content;
    body["parent_id"] = parentId;
    body["class"] = cls;
    postJson("/api/questions/publish", body, cb);
}

void NetworkManager::fetchStudents(int cls, Callback cb)
{
    QVariantMap params;
    params["class"] = cls;
    get("/api/admin/students", params, cb);
}

void NetworkManager::resetPassword(int userId, Callback cb)
{
    QJsonObject body;
    body["user_id"] = userId;
    postJson("/api/admin/student/reset-pwd", body, cb);
}

void NetworkManager::deleteStudent(int userId, int operatorId, Callback cb)
{
    QJsonObject body;
    body["user_id"] = userId;
    body["operator_id"] = operatorId;
    postJson("/api/admin/student/delete", body, cb);
}

void NetworkManager::downloadFile(int fileId, Callback cb)
{
    get("/api/files/" + QString::number(fileId), {}, cb);
}

// ---------------------------------------------------------------------------
// 弹幕
// ---------------------------------------------------------------------------
void NetworkManager::fetchDanmakuInit(int videoId, Callback cb)
{
    QVariantMap p;
    p["video_id"] = videoId;
    get("/api/danmaku/init", p, cb);
}

void NetworkManager::fetchDanmakuPoll(int videoId, int lastId, Callback cb)
{
    QVariantMap p;
    p["video_id"] = videoId;
    p["last_id"] = lastId;
    get("/api/danmaku/poll", p, cb);
}

void NetworkManager::sendDanmaku(int videoId, const QString &content, int playTime,
                                 const QString &sender, int cls, Callback cb)
{
    QJsonObject body;
    body["video_id"] = videoId;
    body["content"] = content;
    body["play_time"] = playTime;
    body["sender"] = sender;
    body["class"] = cls;
    postJson("/api/danmaku/send", body, cb);
}
