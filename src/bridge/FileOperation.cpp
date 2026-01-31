#include "FileOperation.h"
#include <QFileInfo>
#include <QMimeDatabase>
#include <QRegularExpression>

FileOperation::FileOperation(QObject *parent)
    : QObject(parent)
{
}

QString FileOperation::formatFileSize(qint64 bytes)
{
    if (bytes < 0) {
        return "-";
    }

    const qint64 KB = 1024;
    const qint64 MB = KB * 1024;
    const qint64 GB = MB * 1024;
    const qint64 TB = GB * 1024;

    if (bytes >= TB) {
        return QString::number(static_cast<double>(bytes) / TB, 'f', 2) + " TB";
    } else if (bytes >= GB) {
        return QString::number(static_cast<double>(bytes) / GB, 'f', 2) + " GB";
    } else if (bytes >= MB) {
        return QString::number(static_cast<double>(bytes) / MB, 'f', 2) + " MB";
    } else if (bytes >= KB) {
        return QString::number(static_cast<double>(bytes) / KB, 'f', 2) + " KB";
    } else {
        return QString::number(bytes) + " B";
    }
}

QString FileOperation::getFileIconType(const QString &fileName, bool isDirectory)
{
    if (isDirectory) {
        return "folder";
    }

    QString ext = QFileInfo(fileName).suffix().toLower();

    // 图片
    if (ext == "jpg" || ext == "jpeg" || ext == "png" || ext == "gif" ||
        ext == "bmp" || ext == "svg" || ext == "webp" || ext == "ico") {
        return "image";
    }

    // 视频
    if (ext == "mp4" || ext == "avi" || ext == "mkv" || ext == "mov" ||
        ext == "wmv" || ext == "flv" || ext == "webm") {
        return "video";
    }

    // 音频
    if (ext == "mp3" || ext == "wav" || ext == "flac" || ext == "aac" ||
        ext == "ogg" || ext == "wma" || ext == "m4a") {
        return "audio";
    }

    // 文档
    if (ext == "pdf") {
        return "pdf";
    }
    if (ext == "doc" || ext == "docx") {
        return "word";
    }
    if (ext == "xls" || ext == "xlsx") {
        return "excel";
    }
    if (ext == "ppt" || ext == "pptx") {
        return "powerpoint";
    }
    if (ext == "txt" || ext == "md" || ext == "rtf") {
        return "text";
    }

    // 代码
    if (ext == "js" || ext == "ts" || ext == "jsx" || ext == "tsx" ||
        ext == "vue" || ext == "html" || ext == "css" || ext == "scss" ||
        ext == "json" || ext == "xml" || ext == "yaml" || ext == "yml") {
        return "code";
    }
    if (ext == "cpp" || ext == "c" || ext == "h" || ext == "hpp") {
        return "code-cpp";
    }
    if (ext == "py") {
        return "code-python";
    }
    if (ext == "java") {
        return "code-java";
    }

    // 压缩包
    if (ext == "zip" || ext == "rar" || ext == "7z" || ext == "tar" ||
        ext == "gz" || ext == "bz2" || ext == "xz") {
        return "archive";
    }

    // 可执行文件
    if (ext == "exe" || ext == "msi" || ext == "app" || ext == "dmg" ||
        ext == "deb" || ext == "rpm") {
        return "executable";
    }

    return "file";
}

QString FileOperation::getMimeType(const QString &fileName)
{
    QMimeDatabase db;
    return db.mimeTypeForFile(fileName, QMimeDatabase::MatchExtension).name();
}

QString FileOperation::joinPath(const QString &base, const QString &name)
{
    if (base.endsWith('/') || base.endsWith('\\')) {
        return base + name;
    }
    return base + "/" + name;
}

QString FileOperation::getFileName(const QString &path)
{
    return QFileInfo(path).fileName();
}

QString FileOperation::getDirectory(const QString &path)
{
    return QFileInfo(path).path();
}

QString FileOperation::getExtension(const QString &path)
{
    return QFileInfo(path).suffix();
}

bool FileOperation::isValidFileName(const QString &name)
{
    if (name.isEmpty()) {
        return false;
    }

    // 检查非法字符
    QRegularExpression invalidChars(R"([<>:"/\\|?*\x00-\x1F])");
    if (invalidChars.match(name).hasMatch()) {
        return false;
    }

    // 检查保留名称 (Windows)
    QStringList reserved = {
        "CON", "PRN", "AUX", "NUL",
        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
    };
    if (reserved.contains(name.toUpper())) {
        return false;
    }

    // 不能以空格或点结尾
    if (name.endsWith(' ') || name.endsWith('.')) {
        return false;
    }

    return true;
}

QString FileOperation::generateUniqueName(const QString &baseName, const QStringList &existingNames)
{
    if (!existingNames.contains(baseName)) {
        return baseName;
    }

    QFileInfo info(baseName);
    QString name = info.completeBaseName();
    QString ext = info.suffix();

    int counter = 1;
    QString newName;

    do {
        if (ext.isEmpty()) {
            newName = QString("%1 (%2)").arg(name).arg(counter);
        } else {
            newName = QString("%1 (%2).%3").arg(name).arg(counter).arg(ext);
        }
        ++counter;
    } while (existingNames.contains(newName));

    return newName;
}
