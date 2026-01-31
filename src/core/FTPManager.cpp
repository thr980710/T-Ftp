#include "FTPManager.h"
#include <QDebug>
#include <QRegularExpression>
#include <QDateTime>
#include <QFile>
#include <QUrl>
#include <QDir>

FTPManager::FTPManager(const QString &panelId, QObject *parent)
    : QObject(parent)
    , m_panelId(panelId)
    , m_currentPath("/")
    , m_curl(nullptr)
{
    curl_global_init(CURL_GLOBAL_DEFAULT);
    m_curl = curl_easy_init();
}

FTPManager::~FTPManager()
{
    disconnect();
    if (m_curl) {
        curl_easy_cleanup(m_curl);
    }
    curl_global_cleanup();
}

bool FTPManager::connect(const QString &host, int port, const QString &username,
                         const QString &password, const QString &protocol)
{
    if (m_connection.connected) {
        disconnect();
    }

    m_connection.host = host;
    m_connection.port = port;
    m_connection.username = username;
    m_connection.password = password;
    m_connection.protocol = protocol;

    // 测试连接
    QString url = buildUrl("/");
    curl_easy_setopt(m_curl, CURLOPT_URL, url.toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_USERPWD,
                     QString("%1:%2").arg(username, password).toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 1L);
    curl_easy_setopt(m_curl, CURLOPT_CONNECTTIMEOUT, 10L);

    // SSL 设置 (FTPS/SFTP)
    if (protocol == "ftps") {
        curl_easy_setopt(m_curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);
        curl_easy_setopt(m_curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(m_curl, CURLOPT_SSL_VERIFYHOST, 0L);
    }

    CURLcode res = curl_easy_perform(m_curl);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 0L);

    if (res == CURLE_OK) {
        m_connection.connected = true;
        m_currentPath = "/";
        emit connectionChanged(true);
        emit pathChanged(m_currentPath);
        return true;
    } else {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        emit errorOccurred(QString("Connection failed: %1").arg(error));
        return false;
    }
}

void FTPManager::disconnect()
{
    if (m_connection.connected) {
        m_connection.connected = false;
        m_connection = FTPConnection();
        m_currentPath = "/";
        emit connectionChanged(false);
    }
}

QString FTPManager::buildUrl(const QString &path) const
{
    QString protocol = m_connection.protocol;
    if (protocol == "ftps") {
        protocol = "ftps";
    } else if (protocol == "sftp") {
        protocol = "sftp";
    } else {
        protocol = "ftp";
    }

    QString fullPath = path.isEmpty() ? m_currentPath : path;
    if (!fullPath.startsWith("/")) {
        fullPath = "/" + fullPath;
    }

    // 使用 QUrl 正确编码路径（处理中文等特殊字符）
    QUrl url;
    url.setScheme(protocol);
    url.setHost(m_connection.host);
    url.setPort(m_connection.port);
    url.setPath(fullPath);

    // 使用 FullyEncoded 确保空格和中文字符被正确编码
    return url.toString(QUrl::FullyEncoded);
}

size_t FTPManager::writeCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
    QString *str = static_cast<QString*>(userp);
    str->append(QString::fromUtf8(static_cast<char*>(contents), size * nmemb));
    return size * nmemb;
}

size_t FTPManager::fileWriteCallback(void *contents, size_t size, size_t nmemb, void *userp)
{
    QFile *file = static_cast<QFile*>(userp);
    qint64 written = file->write(static_cast<char*>(contents), size * nmemb);
    return (written >= 0) ? static_cast<size_t>(written) : 0;
}

size_t FTPManager::fileReadCallback(void *ptr, size_t size, size_t nmemb, void *userp)
{
    QFile *file = static_cast<QFile*>(userp);
    qint64 bytesRead = file->read(static_cast<char*>(ptr), size * nmemb);
    return (bytesRead >= 0) ? static_cast<size_t>(bytesRead) : CURL_READFUNC_ABORT;
}

QVariantList FTPManager::listDirectory(const QString &path)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return QVariantList();
    }

    QString targetPath = path.isEmpty() ? m_currentPath : path;
    QString url = buildUrl(targetPath);
    if (!url.endsWith("/")) {
        url += "/";
    }

    QString response;
    curl_easy_setopt(m_curl, CURLOPT_URL, url.toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_USERPWD,
                     QString("%1:%2").arg(m_connection.username, m_connection.password)
                         .toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(m_curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(m_curl, CURLOPT_DIRLISTONLY, 0L);

    CURLcode res = curl_easy_perform(m_curl);

    if (res == CURLE_OK) {
        return parseDirectoryListing(response, targetPath);
    } else {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        emit errorOccurred(QString("List directory failed: %1").arg(error));
        return QVariantList();
    }
}

QVariantList FTPManager::parseDirectoryListing(const QString &listing, const QString &basePath)
{
    QVariantList files;
    QStringList lines = listing.split('\n', Qt::SkipEmptyParts);

    qDebug() << "parseDirectoryListing: basePath=" << basePath << ", lines count=" << lines.size();

    // Unix 风格目录列表解析
    // drwxr-xr-x    2 user group     4096 Jan 01 12:00 dirname
    // -rw-r--r--    1 user group     1234 Jan 01 12:00 filename
    QRegularExpression re(
        R"(^([d\-l])([rwx\-]{9})\s+\d+\s+\S+\s+\S+\s+(\d+)\s+(\w+\s+\d+\s+[\d:]+)\s+(.+)$)"
    );

    for (const QString &line : lines) {
        QRegularExpressionMatch match = re.match(line.trimmed());
        if (!match.hasMatch()) {
            qDebug() << "parseDirectoryListing: line not matched:" << line.trimmed();
        }
        if (match.hasMatch()) {
            QVariantMap file;
            bool isDir = (match.captured(1) == "d");
            file["isDirectory"] = isDir;
            file["permissions"] = match.captured(2);
            file["size"] = match.captured(3).toLongLong();
            file["modified"] = match.captured(4);
            file["name"] = match.captured(5);
            // 使用传入的 basePath 构建路径，而不是 m_currentPath
            QString fileName = match.captured(5);
            if (basePath == "/") {
                file["path"] = "/" + fileName;
            } else {
                file["path"] = basePath + "/" + fileName;
            }

            // 调试：输出每个文件的 isDirectory 值
            if (fileName == "2024JNBW" || isDir) {
                qDebug() << "parseDirectoryListing: file=" << fileName << "isDirectory=" << isDir << "type=" << match.captured(1);
            }

            files.append(file);
        }
    }

    return files;
}

bool FTPManager::changeDirectory(const QString &path)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return false;
    }

    QString newPath = path;
    if (path == "..") {
        // 返回上级目录
        int lastSlash = m_currentPath.lastIndexOf('/');
        if (lastSlash > 0) {
            newPath = m_currentPath.left(lastSlash);
        } else {
            newPath = "/";
        }
    } else if (!path.startsWith("/")) {
        // 相对路径
        newPath = m_currentPath + "/" + path;
    }

    // 验证目录存在
    QString url = buildUrl(newPath);
    if (!url.endsWith("/")) {
        url += "/";
    }

    curl_easy_setopt(m_curl, CURLOPT_URL, url.toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 1L);

    CURLcode res = curl_easy_perform(m_curl);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 0L);

    if (res == CURLE_OK) {
        m_currentPath = newPath;
        emit pathChanged(m_currentPath);
        return true;
    } else {
        emit errorOccurred("Directory not found");
        return false;
    }
}

bool FTPManager::createDirectory(const QString &name)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return false;
    }

    QString url = buildUrl(m_currentPath + "/" + name);
    curl_easy_setopt(m_curl, CURLOPT_URL, url.toUtf8().constData());

    struct curl_slist *commands = nullptr;
    commands = curl_slist_append(commands, QString("MKD %1").arg(name).toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_QUOTE, commands);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 1L);

    CURLcode res = curl_easy_perform(m_curl);

    curl_slist_free_all(commands);
    curl_easy_setopt(m_curl, CURLOPT_QUOTE, nullptr);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 0L);

    if (res == CURLE_OK) {
        emit operationCompleted("createDirectory", true);
        return true;
    } else {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        emit errorOccurred(QString("Create directory failed: %1").arg(error));
        return false;
    }
}

bool FTPManager::uploadFile(const QString &localPath, const QString &remotePath,
                            const std::function<void(qint64, qint64)> &progressCallback)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return false;
    }

    qDebug() << "FTPManager::uploadFile - localPath:" << localPath;
    qDebug() << "FTPManager::uploadFile - remotePath:" << remotePath;

    QFile file(localPath);
    if (!file.open(QIODevice::ReadOnly)) {
        QString errorMsg = QString("Cannot open local file: %1 (Error: %2)")
            .arg(localPath, file.errorString());
        qDebug() << "FTPManager::uploadFile - open failed:" << errorMsg;
        emit errorOccurred(errorMsg);
        return false;
    }

    qDebug() << "FTPManager::uploadFile - file opened, size:" << file.size();

    // 为上传创建独立的 curl 句柄，避免多线程并发问题
    CURL *curl = curl_easy_init();
    if (!curl) {
        emit errorOccurred("Failed to initialize curl");
        file.close();
        return false;
    }

    QString url = buildUrl(remotePath);
    qDebug() << "FTPManager::uploadFile - generated URL:" << url;
    curl_easy_setopt(curl, CURLOPT_URL, url.toUtf8().constData());
    curl_easy_setopt(curl, CURLOPT_USERPWD,
                     QString("%1:%2").arg(m_connection.username, m_connection.password)
                         .toUtf8().constData());
    curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);
    curl_easy_setopt(curl, CURLOPT_READFUNCTION, fileReadCallback);
    curl_easy_setopt(curl, CURLOPT_READDATA, &file);
    curl_easy_setopt(curl, CURLOPT_INFILESIZE_LARGE, (curl_off_t)file.size());
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 30L);

    // SSL 设置
    if (m_connection.protocol == "ftps") {
        curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    }

    // 进度回调数据
    ProgressCallbackData progressData;
    progressData.callback = progressCallback;

    if (progressCallback) {
        curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, FTPManager::progressCallback);
        curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &progressData);
    }

    CURLcode res = curl_easy_perform(curl);

    curl_easy_cleanup(curl);
    file.close();

    if (res == CURLE_OK) {
        emit operationCompleted("upload", true);
        return true;
    } else {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        qWarning() << "FTPManager::uploadFile - curl failed, code:" << res << "error:" << error;
        qWarning() << "FTPManager::uploadFile - URL was:" << url;
        emit errorOccurred(QString("Upload failed: %1").arg(error));
        return false;
    }
}

bool FTPManager::downloadFile(const QString &remotePath, const QString &localPath,
                              const std::function<void(qint64, qint64)> &progressCallback)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return false;
    }

    QFile file(localPath);
    if (!file.open(QIODevice::WriteOnly)) {
        emit errorOccurred("Cannot create local file");
        return false;
    }

    // 为下载创建独立的 curl 句柄，避免多线程并发问题
    CURL *curl = curl_easy_init();
    if (!curl) {
        emit errorOccurred("Failed to initialize curl");
        file.close();
        file.remove();
        return false;
    }

    QString url = buildUrl(remotePath);
    curl_easy_setopt(curl, CURLOPT_URL, url.toUtf8().constData());
    curl_easy_setopt(curl, CURLOPT_USERPWD,
                     QString("%1:%2").arg(m_connection.username, m_connection.password)
                         .toUtf8().constData());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, fileWriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &file);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 30L);

    // SSL 设置
    if (m_connection.protocol == "ftps") {
        curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    }

    // 进度回调数据
    ProgressCallbackData progressData;
    progressData.callback = progressCallback;

    if (progressCallback) {
        curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, FTPManager::progressCallback);
        curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &progressData);
    }

    CURLcode res = curl_easy_perform(curl);

    curl_easy_cleanup(curl);
    file.close();

    if (res == CURLE_OK) {
        emit operationCompleted("download", true);
        return true;
    } else {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        emit errorOccurred(QString("Download failed: %1").arg(error));
        file.remove();
        return false;
    }
}

bool FTPManager::downloadDirectory(const QString &remotePath, const QString &localPath,
                                   const std::function<void(qint64, qint64)> &progressCallback)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return false;
    }

    // 先计算目录总大小
    qint64 totalSize = calculateDirectorySize(remotePath);
    qDebug() << "Total directory size:" << totalSize << "bytes";

    // 累积已下载字节数
    qint64 downloadedSize = 0;

    // 调用递归下载方法
    return downloadDirectoryRecursive(remotePath, localPath, totalSize, downloadedSize, progressCallback);
}

bool FTPManager::downloadDirectoryRecursive(const QString &remotePath, const QString &localPath,
                                            qint64 totalSize, qint64 &downloadedSize,
                                            const std::function<void(qint64, qint64)> &progressCallback)
{
    // 创建本地目录
    QDir localDir(localPath);
    if (!localDir.exists()) {
        if (!localDir.mkpath(".")) {
            emit errorOccurred("Cannot create local directory");
            return false;
        }
    }

    // 为目录列表创建独立的 curl 句柄
    CURL *curl = curl_easy_init();
    if (!curl) {
        emit errorOccurred("Failed to initialize curl for directory listing");
        return false;
    }

    QString url = buildUrl(remotePath);
    if (!url.endsWith("/")) {
        url += "/";
    }

    QString response;
    curl_easy_setopt(curl, CURLOPT_URL, url.toUtf8().constData());
    curl_easy_setopt(curl, CURLOPT_USERPWD,
                     QString("%1:%2").arg(m_connection.username, m_connection.password)
                         .toUtf8().constData());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_DIRLISTONLY, 0L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 30L);

    if (m_connection.protocol == "ftps") {
        curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    }

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        emit errorOccurred(QString("List directory failed: %1").arg(error));
        return false;
    }

    QVariantList files = parseDirectoryListing(response, remotePath);

    if (files.isEmpty() && !response.trimmed().isEmpty()) {
        emit errorOccurred(QString("Failed to parse directory listing"));
        return false;
    }

    bool allSuccess = true;
    for (const QVariant &item : files) {
        QVariantMap fileInfo = item.toMap();
        QString fileName = fileInfo["name"].toString();
        QString filePath = fileInfo["path"].toString();
        bool isDir = fileInfo["isDirectory"].toBool();
        qint64 fileSize = fileInfo["size"].toLongLong();

        QString localFilePath = localPath + "/" + fileName;

        if (isDir) {
            // 递归下载子目录
            if (!downloadDirectoryRecursive(filePath, localFilePath, totalSize, downloadedSize, progressCallback)) {
                allSuccess = false;
            }
        } else {
            // 下载文件，使用累积进度回调
            qint64 fileStartSize = downloadedSize;
            bool success = downloadFile(filePath, localFilePath,
                [&downloadedSize, fileStartSize, totalSize, &progressCallback](qint64 current, qint64 total) {
                    qint64 cumulative = fileStartSize + current;
                    if (progressCallback) {
                        progressCallback(cumulative, totalSize);
                    }
                });

            if (success) {
                downloadedSize = fileStartSize + fileSize;
                if (progressCallback) {
                    progressCallback(downloadedSize, totalSize);
                }
            } else {
                allSuccess = false;
            }
        }
    }

    return allSuccess;
}

bool FTPManager::deleteFile(const QString &path)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return false;
    }

    QString url = buildUrl(path);
    curl_easy_setopt(m_curl, CURLOPT_URL, url.toUtf8().constData());

    struct curl_slist *commands = nullptr;
    commands = curl_slist_append(commands, QString("DELE %1").arg(path).toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_QUOTE, commands);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 1L);

    CURLcode res = curl_easy_perform(m_curl);

    curl_slist_free_all(commands);
    curl_easy_setopt(m_curl, CURLOPT_QUOTE, nullptr);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 0L);

    if (res == CURLE_OK) {
        emit operationCompleted("delete", true);
        return true;
    } else {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        emit errorOccurred(QString("Delete failed: %1").arg(error));
        return false;
    }
}

bool FTPManager::deleteDirectory(const QString &path)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return false;
    }

    QString url = buildUrl(path);
    curl_easy_setopt(m_curl, CURLOPT_URL, url.toUtf8().constData());

    struct curl_slist *commands = nullptr;
    commands = curl_slist_append(commands, QString("RMD %1").arg(path).toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_QUOTE, commands);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 1L);

    CURLcode res = curl_easy_perform(m_curl);

    curl_slist_free_all(commands);
    curl_easy_setopt(m_curl, CURLOPT_QUOTE, nullptr);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 0L);

    if (res == CURLE_OK) {
        emit operationCompleted("deleteDirectory", true);
        return true;
    } else {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        emit errorOccurred(QString("Delete directory failed: %1").arg(error));
        return false;
    }
}

bool FTPManager::rename(const QString &oldPath, const QString &newPath)
{
    if (!m_connection.connected) {
        emit errorOccurred("Not connected");
        return false;
    }

    QString url = buildUrl(oldPath);
    curl_easy_setopt(m_curl, CURLOPT_URL, url.toUtf8().constData());

    struct curl_slist *commands = nullptr;
    commands = curl_slist_append(commands, QString("RNFR %1").arg(oldPath).toUtf8().constData());
    commands = curl_slist_append(commands, QString("RNTO %1").arg(newPath).toUtf8().constData());
    curl_easy_setopt(m_curl, CURLOPT_QUOTE, commands);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 1L);

    CURLcode res = curl_easy_perform(m_curl);

    curl_slist_free_all(commands);
    curl_easy_setopt(m_curl, CURLOPT_QUOTE, nullptr);
    curl_easy_setopt(m_curl, CURLOPT_NOBODY, 0L);

    if (res == CURLE_OK) {
        emit operationCompleted("rename", true);
        return true;
    } else {
        QString error = QString::fromUtf8(curl_easy_strerror(res));
        emit errorOccurred(QString("Rename failed: %1").arg(error));
        return false;
    }
}

QVariantMap FTPManager::getFileInfo(const QString &path)
{
    QVariantMap info;
    // 实现获取单个文件信息
    return info;
}

qint64 FTPManager::calculateDirectorySize(const QString &remotePath)
{
    if (!m_connection.connected) {
        return 0;
    }

    // 为目录列表创建独立的 curl 句柄
    CURL *curl = curl_easy_init();
    if (!curl) {
        return 0;
    }

    QString url = buildUrl(remotePath);
    if (!url.endsWith("/")) {
        url += "/";
    }

    QString response;
    curl_easy_setopt(curl, CURLOPT_URL, url.toUtf8().constData());
    curl_easy_setopt(curl, CURLOPT_USERPWD,
                     QString("%1:%2").arg(m_connection.username, m_connection.password)
                         .toUtf8().constData());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_DIRLISTONLY, 0L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 30L);

    if (m_connection.protocol == "ftps") {
        curl_easy_setopt(curl, CURLOPT_USE_SSL, CURLUSESSL_ALL);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
    }

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        qDebug() << "calculateDirectorySize: curl failed for" << remotePath
                 << "error:" << curl_easy_strerror(res);
        return 0;
    }

    qDebug() << "calculateDirectorySize: response for" << remotePath
             << "length=" << response.length();

    QVariantList files = parseDirectoryListing(response, remotePath);
    qDebug() << "calculateDirectorySize: parsed" << files.size() << "files for" << remotePath;

    qint64 totalSize = 0;

    for (const QVariant &item : files) {
        QVariantMap fileInfo = item.toMap();
        bool isDir = fileInfo["isDirectory"].toBool();
        QString filePath = fileInfo["path"].toString();

        if (isDir) {
            totalSize += calculateDirectorySize(filePath);
        } else {
            totalSize += fileInfo["size"].toLongLong();
        }
    }

    return totalSize;
}

int FTPManager::progressCallback(void *clientp, curl_off_t dltotal, curl_off_t dlnow,
                                 curl_off_t ultotal, curl_off_t ulnow)
{
    ProgressCallbackData *data = static_cast<ProgressCallbackData*>(clientp);
    if (data && data->callback) {
        if (dltotal > 0) {
            data->callback(dlnow, dltotal);
        } else if (ultotal > 0) {
            data->callback(ulnow, ultotal);
        }
    }
    return 0;
}
