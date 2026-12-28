#ifndef VOICECOMMANDDATA_H
#define VOICECOMMANDDATA_H

#include <QString>
#include <QList>
#include <QSet>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>

// ============================================================
// Data structures for parsed voice commands
// ============================================================

// A single voice command entry
struct VoiceCommandItem {
    QString voice;      // Voice command text
    QString subVoice;   // Used for 模式 sheet sub-items (e.g. "自动点击一")
    QString operate;    // Keyboard execution description (e.g. "Ctrl+C")
    QString action;     // Action identifier
    int semanticTag = -1;  // Semantic tag from protocol list (-1 = unknown)
};

// A group/section within a sheet
struct VoiceCommandGroup {
    QString name;           // Group name
    QString enterVoice;     // Voice command to enter this group
    QString exitVoice;      // Voice command to exit this group
    QString obj;            // Operation object
    int enterTag = -1;      // Semantic tag for enter voice
    int exitTag = -1;       // Semantic tag for exit voice

    QList<VoiceCommandItem> items;
    QList<VoiceCommandGroup> subGroups;  // Nested sub-groups
};

// A sheet (tab)
struct VoiceCommandSheet {
    QString name;
    QList<VoiceCommandGroup> groups;
};

// ============================================================
// VoiceCommandLoader – load voice commands from JSON
// ============================================================
class VoiceCommandLoader {
public:
    static QList<VoiceCommandSheet> loadFromFile(const QString &jsonPath);
    static QList<VoiceCommandSheet> loadFromJson(const QByteArray &jsonData);

private:
    static VoiceCommandItem parseItem(const QJsonObject &obj);
    static VoiceCommandGroup parseGroup(const QJsonObject &obj);
    static VoiceCommandSheet parseSheet(const QJsonObject &obj);
};

#endif // VOICECOMMANDDATA_H
