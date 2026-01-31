#include "LocalFileManager.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QUrl>
#include <QStorageInfo>
#include <QDateTime>

LocalFileManager::LocalFileManager(QObject *parent)
    : QObject(parent)
    , m_currentPath(QDir::homePath())
{
}

QVariantList LocalFileManager::listDirectory(const QString &path)
{
    QString targetPath = path.isEmpty() ? m_currentPath : path;
    QDir dir(targetPath);

    if (!dir.exists()) {
        emit errorOccurred("Directory does not exist");
        return QVariantList();
    }

    QVariantList files;
    QFileInfoList entries = dir.entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase
    );

    for (const QFileInfo &info : entries) {
        QVariantMap file;
        file["name"] = info.fileName();
        file["path"] = info.absoluteFilePath();
        file["size"] = info.size();
        file["modified"] = info.lastModified().toString("yyyy-MM-dd hh:mm:ss");
        file["isDirectory"] = info.isDir();
        file["isReadable"] = info.isReadable();
        file["isWritable"] = info.isWritable();
        file["isHidden"] = info.isHidden();

        // 文件类型/扩展名
        if (info.isDir()) {
            file["type"] = "folder";
        } else {
            file["type"] = info.suffix().toLower();
        }

        files.append(file);
    }

    return files;
}

bool LocalFileManager::changeDirectory(const QString &path)
{
    QString newPath = path;

    if (path == "..") {
        QDir dir(m_currentPath);
        if (dir.cdUp()) {
            newPath = dir.absolutePath();
        } else {
            return false;
        }
    } else if (!QDir::isAbsolutePath(path)) {
        newPath = m_currentPath + "/" + path;
    }

    QDir dir(newPath);
    if (dir.exists()) {
        m_currentPath = dir.absolutePath();
        emit pathChanged(m_currentPath);
        return true;
    }

    emit errorOccurred("Directory does not exist");
    return false;
}

bool LocalFileManager::createDirectory(const QString &name)
{
    QDir dir(m_currentPath);
    if (dir.mkdir(name)) {
        emit operationCompleted("createDirectory", true);
        return true;
    }

    emit errorOccurred("Failed to create directory");
    return false;
}

QString LocalFileManager::getHomeDirectory()
{
    return QDir::homePath();
}

QVariantList LocalFileManager::getDrives()
{
    QVariantList drives;

    for (const QStorageInfo &storage : QStorageInfo::mountedVolumes()) {
        if (storage.isValid() && storage.isReady()) {
            QVariantMap drive;
            drive["name"] = storage.displayName();
            drive["path"] = storage.rootPath();
            drive["totalSize"] = storage.bytesTotal();
            drive["freeSize"] = storage.bytesFree();
            drive["type"] = storage.fileSystemType();
            drives.append(drive);
        }
    }

    return drives;
}

bool LocalFileManager::copyFile(const QString &source, const QString &destination)
{
    QFileInfo sourceInfo(source);

    if (sourceInfo.isDir()) {
        // 复制目录
        QDir sourceDir(source);
        QDir destDir(destination);

        if (!destDir.exists()) {
            destDir.mkpath(".");
        }

        for (const QString &entry : sourceDir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot)) {
            QString srcPath = source + "/" + entry;
            QString dstPath = destination + "/" + entry;
            if (!copyFile(srcPath, dstPath)) {
                return false;
            }
        }
        return true;
    } else {
        // 复制文件
        if (QFile::copy(source, destination)) {
            emit operationCompleted("copy", true);
            return true;
        }
    }

    emit errorOccurred("Failed to copy file");
    return false;
}

bool LocalFileManager::moveFile(const QString &source, const QString &destination)
{
    if (QFile::rename(source, destination)) {
        emit operationCompleted("move", true);
        return true;
    }

    // 如果 rename 失败（跨分区），尝试复制后删除
    if (copyFile(source, destination)) {
        if (deleteFile(source)) {
            emit operationCompleted("move", true);
            return true;
        }
    }

    emit errorOccurred("Failed to move file");
    return false;
}

bool LocalFileManager::deleteFile(const QString &path)
{
    QFileInfo info(path);

    if (info.isDir()) {
        return deleteDirectory(path);
    }

    if (QFile::remove(path)) {
        emit operationCompleted("delete", true);
        return true;
    }

    emit errorOccurred("Failed to delete file");
    return false;
}

bool LocalFileManager::deleteDirectory(const QString &path)
{
    QDir dir(path);

    if (dir.removeRecursively()) {
        emit operationCompleted("deleteDirectory", true);
        return true;
    }

    emit errorOccurred("Failed to delete directory");
    return false;
}

bool LocalFileManager::rename(const QString &oldPath, const QString &newPath)
{
    if (QFile::rename(oldPath, newPath)) {
        emit operationCompleted("rename", true);
        return true;
    }

    emit errorOccurred("Failed to rename");
    return false;
}

bool LocalFileManager::openFile(const QString &path)
{
    return QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

QVariantMap LocalFileManager::getFileInfo(const QString &path)
{
    QFileInfo info(path);
    QVariantMap result;

    if (!info.exists()) {
        return result;
    }

    result["name"] = info.fileName();
    result["path"] = info.absoluteFilePath();
    result["size"] = info.size();
    result["created"] = info.birthTime().toString("yyyy-MM-dd hh:mm:ss");
    result["modified"] = info.lastModified().toString("yyyy-MM-dd hh:mm:ss");
    result["accessed"] = info.lastRead().toString("yyyy-MM-dd hh:mm:ss");
    result["isDirectory"] = info.isDir();
    result["isReadable"] = info.isReadable();
    result["isWritable"] = info.isWritable();
    result["isExecutable"] = info.isExecutable();
    result["isHidden"] = info.isHidden();
    result["type"] = info.isDir() ? "folder" : info.suffix().toLower();

    return result;
}

bool LocalFileManager::exists(const QString &path)
{
    return QFileInfo::exists(path);
}

bool LocalFileManager::isDirectory(const QString &path)
{
    return QFileInfo(path).isDir();
}
