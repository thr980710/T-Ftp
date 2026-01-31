#ifndef FILEOPERATION_H
#define FILEOPERATION_H

#include <QObject>
#include <QString>
#include <QVariantMap>

// 文件操作辅助类
class FileOperation : public QObject
{
    Q_OBJECT

public:
    explicit FileOperation(QObject *parent = nullptr);
    ~FileOperation() = default;

public slots:
    // 格式化文件大小
    QString formatFileSize(qint64 bytes);

    // 获取文件图标类型
    QString getFileIconType(const QString &fileName, bool isDirectory);

    // 获取 MIME 类型
    QString getMimeType(const QString &fileName);

    // 路径操作
    QString joinPath(const QString &base, const QString &name);
    QString getFileName(const QString &path);
    QString getDirectory(const QString &path);
    QString getExtension(const QString &path);

    // 验证文件名
    bool isValidFileName(const QString &name);

    // 生成唯一文件名 (处理冲突)
    QString generateUniqueName(const QString &baseName, const QStringList &existingNames);
};

#endif // FILEOPERATION_H
