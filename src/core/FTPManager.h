#ifndef FTPMANAGER_H
#define FTPMANAGER_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <curl/curl.h>
#include <memory>
#include <functional>

struct FTPConnection {
    QString host;
    int port = 21;
    QString username;
    QString password;
    QString protocol; // ftp, ftps, sftp
    bool connected = false;
};

struct FileInfo {
    QString name;
    QString path;
    qint64 size;
    QString modified;
    bool isDirectory;
    QString permissions;
};

// 用于传递进度回调的结构体
struct ProgressCallbackData {
    std::function<void(qint64, qint64)> callback;
};

class FTPManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY pathChanged)
    Q_PROPERTY(QString panelId READ panelId CONSTANT)

public:
    explicit FTPManager(const QString &panelId, QObject *parent = nullptr);
    ~FTPManager();

    bool isConnected() const { return m_connection.connected; }
    QString currentPath() const { return m_currentPath; }
    QString panelId() const { return m_panelId; }

public slots:
    // 连接管理
    bool connect(const QString &host, int port, const QString &username,
                 const QString &password, const QString &protocol = "ftp");
    void disconnect();

    // 目录操作
    QVariantList listDirectory(const QString &path = "");
    bool changeDirectory(const QString &path);
    bool createDirectory(const QString &name);

    // 文件操作
    bool uploadFile(const QString &localPath, const QString &remotePath,
                    const std::function<void(qint64, qint64)> &progressCallback = nullptr);
    bool downloadFile(const QString &remotePath, const QString &localPath,
                      const std::function<void(qint64, qint64)> &progressCallback = nullptr);
    bool downloadDirectory(const QString &remotePath, const QString &localPath,
                           const std::function<void(qint64, qint64)> &progressCallback = nullptr);
    qint64 calculateDirectorySize(const QString &remotePath);
    bool deleteFile(const QString &path);
    bool deleteDirectory(const QString &path);
    bool rename(const QString &oldPath, const QString &newPath);

    // 获取文件信息
    QVariantMap getFileInfo(const QString &path);

signals:
    void connectionChanged(bool connected);
    void pathChanged(const QString &path);
    void transferProgress(const QString &file, qint64 current, qint64 total);
    void errorOccurred(const QString &error);
    void operationCompleted(const QString &operation, bool success);

private:
    QString buildUrl(const QString &path = "") const;
    static size_t writeCallback(void *contents, size_t size, size_t nmemb, void *userp);
    static size_t fileWriteCallback(void *contents, size_t size, size_t nmemb, void *userp);
    static size_t readCallback(void *ptr, size_t size, size_t nmemb, void *userp);
    static size_t fileReadCallback(void *ptr, size_t size, size_t nmemb, void *userp);
    static int progressCallback(void *clientp, curl_off_t dltotal, curl_off_t dlnow,
                                curl_off_t ultotal, curl_off_t ulnow);
    QVariantList parseDirectoryListing(const QString &listing, const QString &basePath);
    bool downloadDirectoryRecursive(const QString &remotePath, const QString &localPath,
                                    qint64 totalSize, qint64 &downloadedSize,
                                    const std::function<void(qint64, qint64)> &progressCallback);

private:
    QString m_panelId;
    FTPConnection m_connection;
    QString m_currentPath;
    CURL *m_curl;
};

#endif // FTPMANAGER_H
