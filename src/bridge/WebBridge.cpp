#include "WebBridge.h"
#include "FTPManager.h"
#include "LocalFileManager.h"
#include "ConfigManager.h"
#include "TransferQueue.h"

WebBridge::WebBridge(FTPManager *ftpLeft, FTPManager *ftpRight,
                     LocalFileManager *localManager, ConfigManager *configManager,
                     TransferQueue *transferQueue, QObject *parent)
    : QObject(parent)
    , m_ftpLeft(ftpLeft)
    , m_ftpRight(ftpRight)
    , m_localManager(localManager)
    , m_configManager(configManager)
    , m_transferQueue(transferQueue)
{
    connectSignals();
}

void WebBridge::connectSignals()
{
    // FTP Left 信号
    connect(m_ftpLeft, &FTPManager::connectionChanged, this, &WebBridge::leftConnectionChanged);
    connect(m_ftpLeft, &FTPManager::pathChanged, this, &WebBridge::leftPathChanged);
    connect(m_ftpLeft, &FTPManager::errorOccurred, this, &WebBridge::leftError);

    // FTP Right 信号
    connect(m_ftpRight, &FTPManager::connectionChanged, this, &WebBridge::rightConnectionChanged);
    connect(m_ftpRight, &FTPManager::pathChanged, this, &WebBridge::rightPathChanged);
    connect(m_ftpRight, &FTPManager::errorOccurred, this, &WebBridge::rightError);

    // 本地文件信号
    connect(m_localManager, &LocalFileManager::pathChanged, this, &WebBridge::localPathChanged);
    connect(m_localManager, &LocalFileManager::errorOccurred, this, &WebBridge::localError);

    // 传输队列信号
    connect(m_transferQueue, &TransferQueue::taskAdded, this, &WebBridge::transferAdded);
    connect(m_transferQueue, &TransferQueue::taskStatusChanged, this, &WebBridge::transferStatusChanged);
    connect(m_transferQueue, &TransferQueue::taskCompleted, this, &WebBridge::transferCompleted);
    connect(m_transferQueue, &TransferQueue::errorOccurred, this, &WebBridge::transferError);
    connect(m_transferQueue, &TransferQueue::taskProgress, this,
            [this](const QString &taskId, qint64 current, qint64 total) {
                double progress = total > 0 ? (static_cast<double>(current) / total * 100) : 0;
                emit transferProgress(taskId, progress, current, total);
            });

    // 配置信号
    connect(m_configManager, &ConfigManager::serversChanged, this, &WebBridge::serversChanged);
    connect(m_configManager, &ConfigManager::settingsChanged, this, &WebBridge::settingsChanged);
}

// ==================== FTP Left ====================

bool WebBridge::connectLeft(const QString &host, int port, const QString &username,
                            const QString &password, const QString &protocol)
{
    return m_ftpLeft->connect(host, port, username, password, protocol);
}

void WebBridge::disconnectLeft()
{
    m_ftpLeft->disconnect();
}

QVariantList WebBridge::listDirectoryLeft(const QString &path)
{
    QVariantList files = m_ftpLeft->listDirectory(path);
    // 调试：输出所有文件的 isDirectory 值
    qDebug() << "WebBridge::listDirectoryLeft: total files =" << files.size();
    for (const QVariant &file : files) {
        QVariantMap fileMap = file.toMap();
        QString name = fileMap["name"].toString();
        bool isDir = fileMap["isDirectory"].toBool();
        // 只输出目录或特定文件
        if (isDir || name.contains("2024")) {
            qDebug() << "  -" << name << "isDirectory =" << isDir
                     << "raw value =" << fileMap["isDirectory"];
        }
    }
    return files;
}

bool WebBridge::changeDirectoryLeft(const QString &path)
{
    return m_ftpLeft->changeDirectory(path);
}

bool WebBridge::createDirectoryLeft(const QString &name)
{
    return m_ftpLeft->createDirectory(name);
}

bool WebBridge::deleteFileLeft(const QString &path)
{
    return m_ftpLeft->deleteFile(path);
}

bool WebBridge::deleteDirectoryLeft(const QString &path)
{
    return m_ftpLeft->deleteDirectory(path);
}

bool WebBridge::renameLeft(const QString &oldPath, const QString &newPath)
{
    return m_ftpLeft->rename(oldPath, newPath);
}

QString WebBridge::getCurrentPathLeft()
{
    return m_ftpLeft->currentPath();
}

bool WebBridge::isConnectedLeft()
{
    return m_ftpLeft->isConnected();
}

// ==================== FTP Right ====================

bool WebBridge::connectRight(const QString &host, int port, const QString &username,
                             const QString &password, const QString &protocol)
{
    return m_ftpRight->connect(host, port, username, password, protocol);
}

void WebBridge::disconnectRight()
{
    m_ftpRight->disconnect();
}

QVariantList WebBridge::listDirectoryRight(const QString &path)
{
    return m_ftpRight->listDirectory(path);
}

bool WebBridge::changeDirectoryRight(const QString &path)
{
    return m_ftpRight->changeDirectory(path);
}

bool WebBridge::createDirectoryRight(const QString &name)
{
    return m_ftpRight->createDirectory(name);
}

bool WebBridge::deleteFileRight(const QString &path)
{
    return m_ftpRight->deleteFile(path);
}

bool WebBridge::deleteDirectoryRight(const QString &path)
{
    return m_ftpRight->deleteDirectory(path);
}

bool WebBridge::renameRight(const QString &oldPath, const QString &newPath)
{
    return m_ftpRight->rename(oldPath, newPath);
}

QString WebBridge::getCurrentPathRight()
{
    return m_ftpRight->currentPath();
}

bool WebBridge::isConnectedRight()
{
    return m_ftpRight->isConnected();
}

// ==================== Local Files ====================

QVariantList WebBridge::listLocalDirectory(const QString &path)
{
    return m_localManager->listDirectory(path);
}

bool WebBridge::changeLocalDirectory(const QString &path)
{
    return m_localManager->changeDirectory(path);
}

bool WebBridge::createLocalDirectory(const QString &name)
{
    return m_localManager->createDirectory(name);
}

bool WebBridge::deleteLocalFile(const QString &path)
{
    return m_localManager->deleteFile(path);
}

bool WebBridge::deleteLocalDirectory(const QString &path)
{
    return m_localManager->deleteDirectory(path);
}

bool WebBridge::renameLocal(const QString &oldPath, const QString &newPath)
{
    return m_localManager->rename(oldPath, newPath);
}

bool WebBridge::openLocalFile(const QString &path)
{
    return m_localManager->openFile(path);
}

QString WebBridge::getLocalCurrentPath()
{
    return m_localManager->currentPath();
}

QString WebBridge::getHomeDirectory()
{
    return m_localManager->getHomeDirectory();
}

QVariantList WebBridge::getDrives()
{
    return m_localManager->getDrives();
}

// ==================== Transfer Operations ====================

QString WebBridge::uploadToLeft(const QString &localPath, const QString &remotePath)
{
    return m_transferQueue->addTask(localPath, remotePath, "local", "left", "upload");
}

QString WebBridge::uploadToRight(const QString &localPath, const QString &remotePath)
{
    return m_transferQueue->addTask(localPath, remotePath, "local", "right", "upload");
}

QString WebBridge::downloadFromLeft(const QString &remotePath, const QString &localPath, bool isDirectory)
{
    qDebug() << "WebBridge::downloadFromLeft" << remotePath << localPath << "isDirectory:" << isDirectory;
    return m_transferQueue->addTask(remotePath, localPath, "left", "local", "download", isDirectory);
}

QString WebBridge::downloadFromRight(const QString &remotePath, const QString &localPath, bool isDirectory)
{
    return m_transferQueue->addTask(remotePath, localPath, "right", "local", "download", isDirectory);
}

QString WebBridge::transferLeftToRight(const QString &sourcePath, const QString &destPath)
{
    return m_transferQueue->addTask(sourcePath, destPath, "left", "right", "transfer");
}

QString WebBridge::transferRightToLeft(const QString &sourcePath, const QString &destPath)
{
    return m_transferQueue->addTask(sourcePath, destPath, "right", "left", "transfer");
}

// ==================== Transfer Queue ====================

QVariantList WebBridge::getTransferTasks()
{
    return m_transferQueue->getAllTasks();
}

bool WebBridge::pauseTransfer(const QString &taskId)
{
    return m_transferQueue->pauseTask(taskId);
}

bool WebBridge::resumeTransfer(const QString &taskId)
{
    return m_transferQueue->resumeTask(taskId);
}

bool WebBridge::cancelTransfer(const QString &taskId)
{
    return m_transferQueue->cancelTask(taskId);
}

void WebBridge::pauseAllTransfers()
{
    m_transferQueue->pauseAll();
}

void WebBridge::resumeAllTransfers()
{
    m_transferQueue->resumeAll();
}

void WebBridge::cancelAllTransfers()
{
    m_transferQueue->cancelAll();
}

void WebBridge::clearCompletedTransfers()
{
    m_transferQueue->clearCompleted();
}

// ==================== Server Config ====================

QVariantList WebBridge::getServers()
{
    QVariantList servers = m_configManager->getServers();
    qDebug() << "WebBridge::getServers: count=" << servers.size();
    return servers;
}

bool WebBridge::saveServer(const QVariantMap &server)
{
    qDebug() << "WebBridge::saveServer:" << server;
    return m_configManager->saveServer(server);
}

bool WebBridge::deleteServer(const QString &id)
{
    return m_configManager->deleteServer(id);
}

QVariantMap WebBridge::getServer(const QString &id)
{
    return m_configManager->getServer(id);
}

// ==================== Settings ====================

QVariantMap WebBridge::getSettings()
{
    return m_configManager->getSettings();
}

bool WebBridge::saveSettings(const QVariantMap &settings)
{
    return m_configManager->saveSettings(settings);
}

// ==================== Recent Connections ====================

QVariantList WebBridge::getRecentConnections()
{
    return m_configManager->getRecentConnections();
}

void WebBridge::addRecentConnection(const QVariantMap &connection)
{
    m_configManager->addRecentConnection(connection);
}

void WebBridge::clearRecentConnections()
{
    m_configManager->clearRecentConnections();
}
