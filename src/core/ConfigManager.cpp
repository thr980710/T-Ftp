#include "ConfigManager.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <QUuid>
#include <QCryptographicHash>
#include <QByteArray>

ConfigManager::ConfigManager(QObject *parent)
    : QObject(parent)
{
    // 配置文件路径
    QString configDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(configDir);
    m_configPath = configDir + "/config.json";
    qDebug() << "ConfigManager: config path =" << m_configPath;
}

QString ConfigManager::getConfigPath() const
{
    return m_configPath;
}

QVariantMap ConfigManager::loadConfig()
{
    QFile file(m_configPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QVariantMap();
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonDocument doc = QJsonDocument::fromJson(data);
    return doc.object().toVariantMap();
}

bool ConfigManager::saveConfig(const QVariantMap &config)
{
    QFile file(m_configPath);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    QJsonDocument doc(QJsonObject::fromVariantMap(config));
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

QString ConfigManager::encryptPassword(const QString &password)
{
    // 简单的 Base64 编码 + XOR 混淆
    // 生产环境应使用更安全的加密方式 (如 AES-256)
    QByteArray data = password.toUtf8();
    const char key = 0x5A; // 简单密钥

    for (int i = 0; i < data.size(); ++i) {
        data[i] = data[i] ^ key;
    }

    return QString::fromLatin1(data.toBase64());
}

QString ConfigManager::decryptPassword(const QString &encrypted)
{
    QByteArray data = QByteArray::fromBase64(encrypted.toLatin1());
    const char key = 0x5A;

    for (int i = 0; i < data.size(); ++i) {
        data[i] = data[i] ^ key;
    }

    return QString::fromUtf8(data);
}

QString ConfigManager::generateId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

QVariantList ConfigManager::getServers()
{
    QVariantMap config = loadConfig();
    QVariantList servers = config.value("servers").toList();

    qDebug() << "ConfigManager::getServers: raw count =" << servers.size();

    // 解密所有服务器的密码
    QVariantList result;
    for (const QVariant &server : servers) {
        QVariantMap serverMap = server.toMap();
        if (serverMap.contains("password")) {
            serverMap["password"] = decryptPassword(serverMap["password"].toString());
        }
        result.append(serverMap);
    }

    return result;
}

bool ConfigManager::saveServer(const QVariantMap &server)
{
    qDebug() << "ConfigManager::saveServer: server =" << server;

    QVariantMap config = loadConfig();
    QVariantList servers = config.value("servers").toList();

    QVariantMap serverToSave = server;

    // 加密密码
    if (serverToSave.contains("password")) {
        serverToSave["password"] = encryptPassword(serverToSave["password"].toString());
    }

    // 生成 ID (如果是新服务器)
    if (!serverToSave.contains("id") || serverToSave["id"].toString().isEmpty()) {
        serverToSave["id"] = generateId();
        servers.append(serverToSave);
        qDebug() << "ConfigManager::saveServer: new server, id =" << serverToSave["id"].toString();
    } else {
        // 更新现有服务器
        QString id = serverToSave["id"].toString();
        bool found = false;
        for (int i = 0; i < servers.size(); ++i) {
            if (servers[i].toMap()["id"].toString() == id) {
                servers[i] = serverToSave;
                found = true;
                break;
            }
        }
        if (!found) {
            servers.append(serverToSave);
        }
        qDebug() << "ConfigManager::saveServer: update server, id =" << id << "found =" << found;
    }

    config["servers"] = servers;
    bool success = saveConfig(config);

    qDebug() << "ConfigManager::saveServer: success =" << success << "total servers =" << servers.size();

    if (success) {
        emit serversChanged();
    }

    return success;
}

bool ConfigManager::deleteServer(const QString &id)
{
    QVariantMap config = loadConfig();
    QVariantList servers = config.value("servers").toList();

    for (int i = 0; i < servers.size(); ++i) {
        if (servers[i].toMap()["id"].toString() == id) {
            servers.removeAt(i);
            break;
        }
    }

    config["servers"] = servers;
    bool success = saveConfig(config);

    if (success) {
        emit serversChanged();
    }

    return success;
}

QVariantMap ConfigManager::getServer(const QString &id)
{
    QVariantList servers = getServers();

    for (const QVariant &server : servers) {
        QVariantMap serverMap = server.toMap();
        if (serverMap["id"].toString() == id) {
            // 解密密码
            if (serverMap.contains("password")) {
                serverMap["password"] = decryptPassword(serverMap["password"].toString());
            }
            return serverMap;
        }
    }

    return QVariantMap();
}

QVariantMap ConfigManager::getSettings()
{
    QVariantMap config = loadConfig();
    QVariantMap settings = config.value("settings").toMap();

    // 默认设置
    if (!settings.contains("theme")) {
        settings["theme"] = "light";
    }
    if (!settings.contains("language")) {
        settings["language"] = "zh-CN";
    }
    if (!settings.contains("showHiddenFiles")) {
        settings["showHiddenFiles"] = false;
    }
    if (!settings.contains("confirmDelete")) {
        settings["confirmDelete"] = true;
    }
    if (!settings.contains("maxConcurrentTransfers")) {
        settings["maxConcurrentTransfers"] = 3;
    }

    return settings;
}

bool ConfigManager::saveSettings(const QVariantMap &settings)
{
    QVariantMap config = loadConfig();
    config["settings"] = settings;
    bool success = saveConfig(config);

    if (success) {
        emit settingsChanged();
    }

    return success;
}

QVariantList ConfigManager::getRecentConnections()
{
    QVariantMap config = loadConfig();
    return config.value("recentConnections").toList();
}

void ConfigManager::addRecentConnection(const QVariantMap &connection)
{
    QVariantMap config = loadConfig();
    QVariantList recent = config.value("recentConnections").toList();

    // 移除重复项
    QString host = connection["host"].toString();
    for (int i = recent.size() - 1; i >= 0; --i) {
        if (recent[i].toMap()["host"].toString() == host) {
            recent.removeAt(i);
        }
    }

    // 添加到开头
    recent.prepend(connection);

    // 限制数量
    while (recent.size() > 10) {
        recent.removeLast();
    }

    config["recentConnections"] = recent;
    saveConfig(config);
}

void ConfigManager::clearRecentConnections()
{
    QVariantMap config = loadConfig();
    config["recentConnections"] = QVariantList();
    saveConfig(config);
}
