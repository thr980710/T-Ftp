#ifndef TRANSFERQUEUE_H
#define TRANSFERQUEUE_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QQueue>
#include <QMutex>
#include <QThread>
#include <memory>

class FTPManager;

enum class TransferType {
    Upload,
    Download
};

enum class TransferStatus {
    Pending,
    InProgress,
    Paused,
    Completed,
    Failed,
    Cancelled
};

struct TransferTask {
    QString id;
    QString sourcePath;
    QString destinationPath;
    QString sourcePanel;  // "left", "right", "local"
    QString destPanel;
    TransferType type;
    TransferStatus status;
    qint64 totalSize;
    qint64 transferredSize;
    QString fileName;
    QString errorMessage;
    bool isDirectory = false;
};

class TransferQueue : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int pendingCount READ pendingCount NOTIFY queueChanged)
    Q_PROPERTY(int activeCount READ activeCount NOTIFY queueChanged)

public:
    explicit TransferQueue(QObject *parent = nullptr);
    ~TransferQueue();

    int pendingCount() const;
    int activeCount() const;

    // 设置 FTP 管理器引用
    void setFtpManagers(FTPManager *left, FTPManager *right);

public slots:
    // 队列管理
    QString addTask(const QString &sourcePath, const QString &destPath,
                    const QString &sourcePanel, const QString &destPanel,
                    const QString &type, bool isDirectory = false);
    bool removeTask(const QString &taskId);
    bool pauseTask(const QString &taskId);
    bool resumeTask(const QString &taskId);
    bool cancelTask(const QString &taskId);

    // 批量操作
    void pauseAll();
    void resumeAll();
    void cancelAll();
    void clearCompleted();

    // 获取任务信息
    QVariantList getAllTasks();
    QVariantMap getTask(const QString &taskId);

    // 设置
    void setMaxConcurrent(int max);
    int maxConcurrent() const { return m_maxConcurrent; }

signals:
    void queueChanged();
    void taskAdded(const QVariantMap &task);
    void taskRemoved(const QString &taskId);
    void taskStatusChanged(const QString &taskId, const QString &status);
    void taskProgress(const QString &taskId, qint64 current, qint64 total);
    void taskCompleted(const QString &taskId, bool success);
    void errorOccurred(const QString &taskId, const QString &error);

private slots:
    void processQueue();
    void onTaskProgress(const QString &taskId, qint64 current, qint64 total);
    void onTaskCompleted(const QString &taskId, bool success, const QString &error);

private:
    QString generateTaskId();
    void startTask(TransferTask &task);
    void executeTransfer(const QString &taskId);
    QVariantMap taskToVariant(const TransferTask &task) const;

private:
    QList<TransferTask> m_tasks;
    QMutex m_mutex;
    int m_maxConcurrent;
    int m_activeCount;
    FTPManager *m_ftpLeft;
    FTPManager *m_ftpRight;
};

#endif // TRANSFERQUEUE_H
