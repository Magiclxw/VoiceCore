#include "voicecommanddata.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

VoiceCommandItem VoiceCommandLoader::parseItem(const QJsonObject &obj)
{
    VoiceCommandItem item;
    item.voice    = obj.value("voice").toString();
    item.subVoice = obj.value("subVoice").toString();
    item.operate  = obj.value("operate").toString();
    item.action   = obj.value("action").toString();

    // Parse semantic tag if present
    if (obj.contains("semanticTag") && !obj.value("semanticTag").isNull())
        item.semanticTag = obj.value("semanticTag").toInt(-1);

    return item;
}

VoiceCommandGroup VoiceCommandLoader::parseGroup(const QJsonObject &obj)
{
    VoiceCommandGroup group;
    group.name       = obj.value("name").toString();
    group.enterVoice = obj.value("enterVoice").toString();
    group.exitVoice  = obj.value("exitVoice").toString();
    group.obj        = obj.value("obj").toString();

    // Parse semantic tags for enter/exit voice
    if (obj.contains("enterTag") && !obj.value("enterTag").isNull())
        group.enterTag = obj.value("enterTag").toInt(-1);
    if (obj.contains("exitTag") && !obj.value("exitTag").isNull())
        group.exitTag = obj.value("exitTag").toInt(-1);

    const QJsonArray itemsArr = obj.value("items").toArray();
    for (const auto &itemVal : itemsArr) {
        if (itemVal.isObject())
            group.items.append(parseItem(itemVal.toObject()));
    }

    const QJsonArray subGroupsArr = obj.value("subGroups").toArray();
    for (const auto &sgVal : subGroupsArr) {
        if (sgVal.isObject())
            group.subGroups.append(parseGroup(sgVal.toObject()));
    }

    return group;
}

VoiceCommandSheet VoiceCommandLoader::parseSheet(const QJsonObject &obj)
{
    VoiceCommandSheet sheet;
    sheet.name = obj.value("name").toString();

    const QJsonArray groupsArr = obj.value("groups").toArray();
    for (const auto &groupVal : groupsArr) {
        if (groupVal.isObject())
            sheet.groups.append(parseGroup(groupVal.toObject()));
    }

    return sheet;
}

QList<VoiceCommandSheet> VoiceCommandLoader::loadFromFile(const QString &jsonPath)
{
    QFile file(jsonPath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "VoiceCommandLoader: Cannot open file" << jsonPath;
        return {};
    }

    QByteArray data = file.readAll();
    file.close();

    return loadFromJson(data);
}

QList<VoiceCommandSheet> VoiceCommandLoader::loadFromJson(const QByteArray &jsonData)
{
    QList<VoiceCommandSheet> result;

    QJsonParseError parseErr;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &parseErr);

    if (parseErr.error != QJsonParseError::NoError) {
        qWarning() << "VoiceCommandLoader: JSON parse error:" << parseErr.errorString();
        return {};
    }

    if (!doc.isArray()) {
        qWarning() << "VoiceCommandLoader: Expected JSON array at root";
        return {};
    }

    const QJsonArray sheetsArr = doc.array();
    for (const auto &sheetVal : sheetsArr) {
        if (sheetVal.isObject())
            result.append(parseSheet(sheetVal.toObject()));
    }

    return result;
}
