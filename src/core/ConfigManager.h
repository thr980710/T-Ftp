#ifndef CONFIGMANAGER_H
#define CONFIGMANAGER_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class ConfigManager : public QObject
{
    Q_OBJECT

public:
    explicit ConfigManager(QObject *parent = nullptr);
    ~ConfigManager() = default;

public slots:
    // 服务器配置管理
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
    void serversChanged();
    void settingsChanged();

private:
    QString getConfigPath() const;
    QVariantMap loadConfig();
    bool saveConfig(const QVariantMap &config);
    QString encryptPassword(const QString &password);
    QString decryptPassword(const QString &encrypted);
    QString generateId();

private:
    QString m_configPath;
};

#endif // CONFIGMANAGER_H
