#include "envconfig.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCoreApplication>

QVector<EnvEntry> EnvConfig::s_officeEnvs;
QVector<EnvEntry> EnvConfig::s_gameEnvs;
bool EnvConfig::s_loaded = false;

void EnvConfig::load(const QString &configPath)
{
    if (s_loaded)
        return;

    QString path = configPath;
    if (path.isEmpty()) {
        path = QCoreApplication::applicationDirPath()
               + QStringLiteral("/config/env_config.json");
    }

    QFile file(path);
    if (file.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        file.close();

        if (doc.isObject()) {
            QJsonObject root = doc.object();

            // Load office environments
            if (root.contains(QStringLiteral("office"))
                && root[QStringLiteral("office")].isArray()) {
                QJsonArray arr = root[QStringLiteral("office")].toArray();
                for (const QJsonValue &val : arr) {
                    if (!val.isObject()) continue;
                    QJsonObject obj = val.toObject();
                    EnvEntry entry;
                    entry.id = obj[QStringLiteral("id")].toInt();
                    entry.name = obj[QStringLiteral("name")].toString();
                    if (!entry.name.isEmpty())
                        s_officeEnvs.append(entry);
                }
            }

            // Load gaming environments
            if (root.contains(QStringLiteral("gaming"))
                && root[QStringLiteral("gaming")].isArray()) {
                QJsonArray arr = root[QStringLiteral("gaming")].toArray();
                for (const QJsonValue &val : arr) {
                    if (!val.isObject()) continue;
                    QJsonObject obj = val.toObject();
                    EnvEntry entry;
                    entry.id = obj[QStringLiteral("id")].toInt();
                    entry.name = obj[QStringLiteral("name")].toString();
                    if (!entry.name.isEmpty())
                        s_gameEnvs.append(entry);
                }
            }
        }
    }

    // Fall back to built-in defaults if config provided nothing
    if (s_officeEnvs.isEmpty() && s_gameEnvs.isEmpty())
        loadDefaults();

    s_loaded = true;
}

void EnvConfig::loadDefaults()
{
    s_officeEnvs = {
        {0, QStringLiteral("通用环境")},
        {1, QStringLiteral("立创设计")},
        {2, QStringLiteral("幻灯片")},
        {3, QStringLiteral("文档")},
        {4, QStringLiteral("表格")},
        {5, QStringLiteral("代码编辑")},
        {6, QStringLiteral("修图")},
        {7, QStringLiteral("建模")},
        {8, QStringLiteral("浏览器")},
    };
    s_gameEnvs = {
        {0, QStringLiteral("三角洲行动")},
        {1, QStringLiteral("吃鸡")},
    };
}

const QVector<EnvEntry> &EnvConfig::officeEnvs()
{
    if (!s_loaded) load();
    return s_officeEnvs;
}

QString EnvConfig::officeEnvName(int id)
{
    if (!s_loaded) load();
    for (const EnvEntry &e : s_officeEnvs) {
        if (e.id == id)
            return e.name;
    }
    return {};
}

const QVector<EnvEntry> &EnvConfig::gameEnvs()
{
    if (!s_loaded) load();
    return s_gameEnvs;
}

QString EnvConfig::gameEnvName(int id)
{
    if (!s_loaded) load();
    for (const EnvEntry &e : s_gameEnvs) {
        if (e.id == id)
            return e.name;
    }
    return {};
}

int EnvConfig::officeEnvCount()
{
    if (!s_loaded) load();
    return s_officeEnvs.size();
}

int EnvConfig::gameEnvCount()
{
    if (!s_loaded) load();
    return s_gameEnvs.size();
}
