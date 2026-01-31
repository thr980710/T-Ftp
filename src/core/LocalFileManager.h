#ifndef LOCALFILEMANAGER_H
#define LOCALFILEMANAGER_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class LocalFileManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY pathChanged)

public:
    explicit LocalFileManager(QObject *parent = nullptr);
    ~LocalFileManager() = default;

    QString currentPath() const { return m_currentPath; }

public slots:
    // 目录操作
    QVariantList listDirectory(const QString &path = "");
    bool changeDirectory(const QString &path);
    bool createDirectory(const QString &name);
    QString getHomeDirectory();
    QVariantList getDrives();

    // 文件操作
    bool copyFile(const QString &source, const QString &destination);
    bool moveFile(const QString &source, const QString &destination);
    bool deleteFile(const QString &path);
    bool deleteDirectory(const QString &path);
    bool rename(const QString &oldPath, const QString &newPath);
    bool openFile(const QString &path);

    // 文件信息
    QVariantMap getFileInfo(const QString &path);
    bool exists(const QString &path);
    bool isDirectory(const QString &path);

signals:
    void pathChanged(const QString &path);
    void errorOccurred(const QString &error);
    void operationCompleted(const QString &operation, bool success);

private:
    QString m_currentPath;
};

#endif // LOCALFILEMANAGER_H
