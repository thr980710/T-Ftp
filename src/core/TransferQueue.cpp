#include "TransferQueue.h"
#include "FTPManager.h"
#include <QUuid>
#include <QFileInfo>
#include <QMutexLocker>
#include <QtConcurrent>

TransferQueue::TransferQueue(QObject *parent)
    : QObject(parent)
    , m_maxConcurrent(3)
    , m_activeCount(0)
    , m_ftpLeft(nullptr)
    , m_ftpRight(nullptr)
{
}

TransferQueue::~TransferQueue()
{
    cancelAll();
}

void TransferQueue::setFtpManagers(FTPManager *left, FTPManager *right)
{
    m_ftpLeft = left;
    m_ftpRight = right;
}

int TransferQueue::pendingCount() const
{
    int count = 0;
    for (const auto &task : m_tasks) {
        if (task.status == TransferStatus::Pending) {
            ++count;
        }
    }
    return count;
}

int TransferQueue::activeCount() const
{
    return m_activeCount;
}

QString TransferQueue::generateTaskId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QString TransferQueue::addTask(const QString &sourcePath, const QString &destPath,
                               const QString &sourcePanel, const QString &destPanel,
                               const QString &type, bool isDirectory)
{
    qDebug() << "TransferQueue::addTask - sourcePath:" << sourcePath;
    qDebug() << "TransferQueue::addTask - destPath:" << destPath;
    qDebug() << "TransferQueue::addTask - type:" << type << "isDirectory:" << isDirectory;
    QString taskId;
    QVariantMap taskInfo;

    {
        QMutexLocker locker(&m_mutex);

        TransferTask task;
        task.id = generateTaskId();
        task.sourcePath = sourcePath;
        task.destinationPath = destPath;
        task.sourcePanel = sourcePanel;
        task.destPanel = destPanel;
        task.type = (type == "upload") ? TransferType::Upload : TransferType::Download;
        task.status = TransferStatus::Pending;
        task.totalSize = 0;
        task.transferredSize = 0;
        task.fileName = QFileInfo(sourcePath).fileName();
        task.isDirectory = isDirectory;

        m_tasks.append(task);
        taskId = task.id;
        taskInfo = taskToVariant(task);
    }

    emit taskAdded(taskInfo);
    emit queueChanged();

    QMetaObject::invokeMethod(this, "processQueue", Qt::QueuedConnection);

    return taskId;
}

bool TransferQueue::removeTask(const QString &taskId)
{
    QMutexLocker locker(&m_mutex);

    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks[i].id == taskId) {
            if (m_tasks[i].status == TransferStatus::InProgress) {
                // 不能移除正在进行的任务
                return false;
            }
            m_tasks.removeAt(i);
            emit taskRemoved(taskId);
            emit queueChanged();
            return true;
        }
    }
    return false;
}

bool TransferQueue::pauseTask(const QString &taskId)
{
    QMutexLocker locker(&m_mutex);

    for (auto &task : m_tasks) {
        if (task.id == taskId) {
            if (task.status == TransferStatus::InProgress ||
                task.status == TransferStatus::Pending) {
                task.status = TransferStatus::Paused;
                emit taskStatusChanged(taskId, "paused");
                emit queueChanged();
                return true;
            }
            return false;
        }
    }
    return false;
}

bool TransferQueue::resumeTask(const QString &taskId)
{
    QMutexLocker locker(&m_mutex);

    for (auto &task : m_tasks) {
        if (task.id == taskId && task.status == TransferStatus::Paused) {
            task.status = TransferStatus::Pending;
            emit taskStatusChanged(taskId, "pending");
            emit queueChanged();
            QMetaObject::invokeMethod(this, "processQueue", Qt::QueuedConnection);
            return true;
        }
    }
    return false;
}

bool TransferQueue::cancelTask(const QString &taskId)
{
    QMutexLocker locker(&m_mutex);

    for (auto &task : m_tasks) {
        if (task.id == taskId) {
            task.status = TransferStatus::Cancelled;
            emit taskStatusChanged(taskId, "cancelled");
            emit queueChanged();
            return true;
        }
    }
    return false;
}

void TransferQueue::pauseAll()
{
    QMutexLocker locker(&m_mutex);

    for (auto &task : m_tasks) {
        if (task.status == TransferStatus::Pending ||
            task.status == TransferStatus::InProgress) {
            task.status = TransferStatus::Paused;
            emit taskStatusChanged(task.id, "paused");
        }
    }
    emit queueChanged();
}

void TransferQueue::resumeAll()
{
    QMutexLocker locker(&m_mutex);

    for (auto &task : m_tasks) {
        if (task.status == TransferStatus::Paused) {
            task.status = TransferStatus::Pending;
            emit taskStatusChanged(task.id, "pending");
        }
    }
    emit queueChanged();
    QMetaObject::invokeMethod(this, "processQueue", Qt::QueuedConnection);
}

void TransferQueue::cancelAll()
{
    QMutexLocker locker(&m_mutex);

    for (auto &task : m_tasks) {
        if (task.status != TransferStatus::Completed &&
            task.status != TransferStatus::Failed) {
            task.status = TransferStatus::Cancelled;
            emit taskStatusChanged(task.id, "cancelled");
        }
    }
    emit queueChanged();
}

void TransferQueue::clearCompleted()
{
    QMutexLocker locker(&m_mutex);

    for (int i = m_tasks.size() - 1; i >= 0; --i) {
        if (m_tasks[i].status == TransferStatus::Completed ||
            m_tasks[i].status == TransferStatus::Failed ||
            m_tasks[i].status == TransferStatus::Cancelled) {
            QString taskId = m_tasks[i].id;
            m_tasks.removeAt(i);
            emit taskRemoved(taskId);
        }
    }
    emit queueChanged();
}

QVariantList TransferQueue::getAllTasks()
{
    QMutexLocker locker(&m_mutex);
    QVariantList result;

    for (const auto &task : m_tasks) {
        result.append(taskToVariant(task));
    }

    return result;
}

QVariantMap TransferQueue::getTask(const QString &taskId)
{
    QMutexLocker locker(&m_mutex);

    for (const auto &task : m_tasks) {
        if (task.id == taskId) {
            return taskToVariant(task);
        }
    }

    return QVariantMap();
}

void TransferQueue::setMaxConcurrent(int max)
{
    m_maxConcurrent = qMax(1, max);
    QMetaObject::invokeMethod(this, "processQueue", Qt::QueuedConnection);
}

void TransferQueue::processQueue()
{
    QMutexLocker locker(&m_mutex);

    // 计算当前活动任务数
    int activeCount = 0;
    for (const auto &task : m_tasks) {
        if (task.status == TransferStatus::InProgress) {
            ++activeCount;
        }
    }
    m_activeCount = activeCount;

    // 启动新任务
    for (auto &task : m_tasks) {
        if (activeCount >= m_maxConcurrent) {
            break;
        }
        if (task.status == TransferStatus::Pending) {
            startTask(task);
            ++activeCount;
        }
    }

    m_activeCount = activeCount;
    emit queueChanged();
}

void TransferQueue::startTask(TransferTask &task)
{
    task.status = TransferStatus::InProgress;
    emit taskStatusChanged(task.id, "inProgress");

    // 在后台线程执行传输
    QString taskId = task.id;
    QtConcurrent::run([this, taskId]() {
        executeTransfer(taskId);
    });
}

void TransferQueue::executeTransfer(const QString &taskId)
{
    // 获取任务信息
    QString sourcePath, destPath, sourcePanel, destPanel;
    TransferType type;
    bool isDirectory = false;

    {
        QMutexLocker locker(&m_mutex);
        for (const auto &task : m_tasks) {
            if (task.id == taskId) {
                sourcePath = task.sourcePath;
                destPath = task.destinationPath;
                sourcePanel = task.sourcePanel;
                destPanel = task.destPanel;
                type = task.type;
                isDirectory = task.isDirectory;
                break;
            }
        }
    }

    bool success = false;
    QString error;

    qDebug() << "TransferQueue::executeTransfer - taskId:" << taskId;
    qDebug() << "TransferQueue::executeTransfer - sourcePath:" << sourcePath;
    qDebug() << "TransferQueue::executeTransfer - destPath:" << destPath;
    qDebug() << "TransferQueue::executeTransfer - type:" << (type == TransferType::Upload ? "upload" : "download");
    qDebug() << "TransferQueue::executeTransfer - isDirectory:" << isDirectory;

    // 执行传输
    if (type == TransferType::Download) {
        // 下载：从 FTP 到本地
        FTPManager *ftp = nullptr;
        if (sourcePanel == "left") {
            ftp = m_ftpLeft;
        } else if (sourcePanel == "right") {
            ftp = m_ftpRight;
        }

        if (ftp && ftp->isConnected()) {
            if (isDirectory) {
                // 下载文件夹
                success = ftp->downloadDirectory(sourcePath, destPath,
                    [this, taskId](qint64 current, qint64 total) {
                        QMetaObject::invokeMethod(this, [this, taskId, current, total]() {
                            onTaskProgress(taskId, current, total);
                        }, Qt::QueuedConnection);
                    });
            } else {
                // 下载文件
                success = ftp->downloadFile(sourcePath, destPath,
                    [this, taskId](qint64 current, qint64 total) {
                        QMetaObject::invokeMethod(this, [this, taskId, current, total]() {
                            onTaskProgress(taskId, current, total);
                        }, Qt::QueuedConnection);
                    });
            }
            if (!success) {
                error = "Download failed";
            }
        } else {
            error = "FTP not connected";
        }
    } else if (type == TransferType::Upload) {
        // 上传：从本地到 FTP
        FTPManager *ftp = nullptr;
        if (destPanel == "left") {
            ftp = m_ftpLeft;
        } else if (destPanel == "right") {
            ftp = m_ftpRight;
        }

        if (ftp && ftp->isConnected()) {
            qDebug() << "TransferQueue::executeTransfer - calling uploadFile"
                     << "sourcePath:" << sourcePath
                     << "destPath:" << destPath;
            success = ftp->uploadFile(sourcePath, destPath,
                [this, taskId](qint64 current, qint64 total) {
                    QMetaObject::invokeMethod(this, [this, taskId, current, total]() {
                        onTaskProgress(taskId, current, total);
                    }, Qt::QueuedConnection);
                });
            if (!success) {
                error = QString("Upload failed: %1").arg(sourcePath);
                qWarning() << "TransferQueue::executeTransfer - upload failed:" << error;
            }
        } else {
            error = "FTP not connected";
            qWarning() << "TransferQueue::executeTransfer - FTP not connected";
        }
    }

    // 通知完成
    QMetaObject::invokeMethod(this, [this, taskId, success, error]() {
        onTaskCompleted(taskId, success, error);
    }, Qt::QueuedConnection);
}

void TransferQueue::onTaskProgress(const QString &taskId, qint64 current, qint64 total)
{
    QMutexLocker locker(&m_mutex);

    for (auto &task : m_tasks) {
        if (task.id == taskId) {
            task.transferredSize = current;
            task.totalSize = total;
            emit taskProgress(taskId, current, total);
            break;
        }
    }
}

void TransferQueue::onTaskCompleted(const QString &taskId, bool success, const QString &error)
{
    QMutexLocker locker(&m_mutex);

    for (auto &task : m_tasks) {
        if (task.id == taskId) {
            task.status = success ? TransferStatus::Completed : TransferStatus::Failed;
            task.errorMessage = error;

            // 记录详细日志
            if (success) {
                qDebug() << "TransferQueue::onTaskCompleted - SUCCESS"
                         << "taskId:" << taskId
                         << "fileName:" << task.fileName;
            } else {
                qWarning() << "TransferQueue::onTaskCompleted - FAILED"
                           << "taskId:" << taskId
                           << "fileName:" << task.fileName
                           << "sourcePath:" << task.sourcePath
                           << "destPath:" << task.destinationPath
                           << "error:" << error;
            }

            emit taskStatusChanged(taskId, success ? "completed" : "failed");
            emit taskCompleted(taskId, success);
            if (!success) {
                emit errorOccurred(taskId, error);
            }
            break;
        }
    }

    // 处理下一个任务
    QMetaObject::invokeMethod(this, "processQueue", Qt::QueuedConnection);
}

QVariantMap TransferQueue::taskToVariant(const TransferTask &task) const
{
    QVariantMap result;
    result["id"] = task.id;
    result["sourcePath"] = task.sourcePath;
    result["destinationPath"] = task.destinationPath;
    result["sourcePanel"] = task.sourcePanel;
    result["destPanel"] = task.destPanel;
    result["type"] = (task.type == TransferType::Upload) ? "upload" : "download";
    result["fileName"] = task.fileName;
    result["totalSize"] = task.totalSize;
    result["transferredSize"] = task.transferredSize;
    result["errorMessage"] = task.errorMessage;

    QString status;
    switch (task.status) {
        case TransferStatus::Pending: status = "pending"; break;
        case TransferStatus::InProgress: status = "inProgress"; break;
        case TransferStatus::Paused: status = "paused"; break;
        case TransferStatus::Completed: status = "completed"; break;
        case TransferStatus::Failed: status = "failed"; break;
        case TransferStatus::Cancelled: status = "cancelled"; break;
    }
    result["status"] = status;

    // 计算进度百分比
    if (task.totalSize > 0) {
        result["progress"] = static_cast<double>(task.transferredSize) / task.totalSize * 100;
    } else {
        result["progress"] = 0.0;
    }

    return result;
}
