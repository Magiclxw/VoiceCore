#ifndef ENVCONFIG_H
#define ENVCONFIG_H

#include <QString>
#include <QVector>

// ============================================================
// EnvConfig – Loads office/gaming environment names from config
// file so environments are not hardcoded in the source.
//
// Config file format (env_config.json, placed next to the exe):
//   {
//     "office": [
//       {"id": 0, "name": "通用环境"},
//       {"id": 1, "name": "立创设计"},
//       ...
//     ],
//     "gaming": [
//       {"id": 0, "name": "三角洲行动"},
//       ...
//     ]
//   }
//
// The "id" field corresponds to the bit position in the HID
// protocol bitmask, so it must match the enum values in
// keyaction.h (OfficeEnv / GameEnv).
// ============================================================
struct EnvEntry {
    int id;
    QString name;
};

class EnvConfig
{
public:
    /// Load from config file. Call once at startup (e.g. in main()).
    /// Falls back to built-in defaults if file is missing or invalid.
    static void load(const QString &configPath = QString());

    /// Office environment entries (ordered as in config)
    static const QVector<EnvEntry> &officeEnvs();
    /// Look up office env name by ID. Returns empty QString if not found.
    static QString officeEnvName(int id);

    /// Gaming environment entries (ordered as in config)
    static const QVector<EnvEntry> &gameEnvs();
    /// Look up game env name by ID. Returns empty QString if not found.
    static QString gameEnvName(int id);

    static int officeEnvCount();
    static int gameEnvCount();

private:
    static void loadDefaults();
    static QVector<EnvEntry> s_officeEnvs;
    static QVector<EnvEntry> s_gameEnvs;
    static bool s_loaded;
};

#endif // ENVCONFIG_H
