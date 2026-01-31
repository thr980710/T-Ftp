#ifndef WEBBRIDGE_H
#define WEBBRIDGE_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class FTPManager;
class LocalFileManager;
class ConfigManager;
class TransferQueue;

class WebBridge : public QObject
{
    Q_OBJECT

public:
    explicit WebBridge(FTPManager *ftpLeft, FTPManager *ftpRight,
                       LocalFileManager *localManager, ConfigManager *configManager,
                       TransferQueue *transferQueue, QObject *parent = nullptr);
    ~WebBridge() = default;

public slots:
    // FTP 操作 - 左侧面板
    bool connectLeft(const QString &host, int port, const QString &username,
                     const QString &password, const QString &protocol);
    void disconnectLeft();
    QVariantList listDirectoryLeft(const QString &path);
    bool changeDirectoryLeft(const QString &path);
    bool createDirectoryLeft(const QString &name);
    bool deleteFileLeft(const QString &path);
    bool deleteDirectoryLeft(const QString &path);
    bool renameLeft(const QString &oldPath, const QString &newPath);
    QString getCurrentPathLeft();
    bool isConnectedLeft();

    // FTP 操作 - 右侧面板
    bool connectRight(const QString &host, int port, const QString &username,
                      const QString &password, const QString &protocol);
    void disconnectRight();
    QVariantList listDirectoryRight(const QString &path);
    bool changeDirectoryRight(const QString &path);
    bool createDirectoryRight(const QString &name);
    bool deleteFileRight(const QString &path);
    bool deleteDirectoryRight(const QString &path);
    bool renameRight(const QString &oldPath, const QString &newPath);
    QString getCurrentPathRight();
    bool isConnectedRight();

    // 本地文件操作
    QVariantList listLocalDirectory(const QString &path);
    bool changeLocalDirectory(const QString &path);
    bool createLocalDirectory(const QString &name);
    bool deleteLocalFile(const QString &path);
    bool deleteLocalDirectory(const QString &path);
    bool renameLocal(const QString &oldPath, const QString &newPath);
    bool openLocalFile(const QString &path);
    QString getLocalCurrentPath();
    QString getHomeDirectory();
    QVariantList getDrives();

    // 传输操作
    QString uploadToLeft(const QString &localPath, const QString &remotePath);
    QString uploadToRight(const QString &localPath, const QString &remotePath);
    QString downloadFromLeft(const QString &remotePath, const QString &localPath, bool isDirectory = false);
    QString downloadFromRight(const QString &remotePath, const QString &localPath, bool isDirectory = false);
    QString transferLeftToRight(const QString &sourcePath, const QString &destPath);
    QString transferRightToLeft(const QString &sourcePath, const QString &destPath);

    // 传输队列管理
    QVariantList getTransferTasks();
    bool pauseTransfer(const QString &taskId);
    bool resumeTransfer(const QString &taskId);
    bool cancelTransfer(const QString &taskId);
    void pauseAllTransfers();
    void resumeAllTransfers();
    void cancelAllTransfers();
    void clearCompletedTransfers();

    // 服务器配置
    QVariantList getServers();
    bool saveServer(const QVariantMap &server);
    bool deleteServer(const QString &id);
    QVariantMap getServer(const QString &id);

    // 应用设置
    QVariantMap getSettings();
    bool saveSettings(const QVariantMap &settings);

    // 最近连接
    QVariantList getRecentConnections();
    void addRecentConnection(const QVariantMap &connection);
    void clearRecentConnections();

signals:
    // FTP 信号
    void leftConnectionChanged(bool connected);
    void rightConnectionChanged(bool connected);
    void leftPathChanged(const QString &path);
    void rightPathChanged(const QString &path);
    void leftError(const QString &error);
    void rightError(const QString &error);

    // 本地文件信号
    void localPathChanged(const QString &path);
    void localError(const QString &error);

    // 传输信号
    void transferAdded(const QVariantMap &task);
    void transferProgress(const QString &taskId, double progress, qint64 current, qint64 total);
    void transferStatusChanged(const QString &taskId, const QString &status);
    void transferCompleted(const QString &taskId, bool success);
    void transferError(const QString &taskId, const QString &error);

    // 配置信号
    void serversChanged();
    void settingsChanged();

private:
    void connectSignals();

private:
    FTPManager *m_ftpLeft;
    FTPManager *m_ftpRight;
    LocalFileManager *m_localManager;
    ConfigManager *m_configManager;
    TransferQueue *m_transferQueue;
};

#endif // WEBBRIDGE_H
