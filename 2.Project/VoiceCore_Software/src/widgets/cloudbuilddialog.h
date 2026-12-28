#ifndef CLOUDBUILDDIALOG_H
#define CLOUDBUILDDIALOG_H

#include <QDialog>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QStringList>
#include <QUrl>

#include <functional>

class QCloseEvent;
class QLabel;
class QLineEdit;
class QListWidget;
class QNetworkReply;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QTimer;

// Cloud build dialog: anonymous connection to the VoiceCore build server,
// directory upload, build log polling, Chinese NLU command list and firmware
// download. Everything except the user's selected output file is kept in
// memory (the server itself never persists the firmware).
class CloudBuildDialog : public QDialog
{
    Q_OBJECT

public:
    explicit CloudBuildDialog(QWidget *parent = nullptr);
    ~CloudBuildDialog() override;

    void setServerUrl(const QString &url);
    void setIncludeDirectory(const QString &path);
    void setToolsDirectory(const QString &path);
    void setPlatformDownloadDirectory(const QString &path);
    QString platformDownloadDirectory() const { return m_platformDownloadDir; }
    QString currentJobId() const { return m_jobId; }
    bool downloadFirmwareTo(const QString &filePath);

public slots:
    void startBuild();
    void downloadFirmware();
    void closeConnection();
    void importPlatformDownloads();

signals:
    void jobFinished(bool success);
    void firmwareDownloaded(const QString &filePath);
    void errorOccurred(const QString &message);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onChooseInclude();
    void onChooseTools();
    void choosePlatformDownloadDirectory();
    void openPlatformDownloadDirectory();
    void heartbeat();

private:
    struct UploadFile {
        QString field;
        QString relativePath;
        QString absolutePath;
    };

    QNetworkRequest makeRequest(const QString &path, bool withCsrf) const;
    QNetworkRequest makeAbsoluteRequest(const QUrl &url) const;
    void connectAndThen(const QString &baseUrl, const std::function<void(bool)> &callback);
    void beginUpload();
    void pollJob();
    void fetchLog();
    void handleJob(const QJsonObject &job);
    void renderCommands(const QStringList &commands, const QString &nluStatus);
    void resetJobView();
    void updateControls();
    void setStatus(const QString &text, const QString &color = QString());
    void appendLogText(const QString &text);
    void reportError(const QString &message);
    void markConnectionInactive();
    bool collectFiles(const QString &directory, const QString &field, const QString &prefix,
                      QList<UploadFile> *files, qint64 *totalBytes, QString *error) const;
    bool buildMultipartBody(const QList<UploadFile> &files, const QByteArray &boundary,
                            QByteArray *body, QString *error) const;
    void openPlatformSite(const QString &name, const QString &url);
    void updatePlatformDirUi();
    QString findPlatformDirectory(bool forTools) const;
    static QString findBrowserExecutable();
    static bool prepareBrowserProfile(const QString &profileDir, const QString &downloadDir,
                                      QString *error);
    static bool extractZipArchive(const QString &zipPath, const QString &destination,
                                  QString *error);
    static QString sanitizeDirectoryName(const QString &name);
    QString normalizedServerUrl() const;
    void saveSettings() const;

    static bool isTerminalStatus(const QString &status);
    static QString formatBytes(qint64 bytes);

    // UI
    QLineEdit *m_includeDirEdit = nullptr;
    QLineEdit *m_toolsDirEdit = nullptr;
    QPushButton *m_browseIncludeBtn = nullptr;
    QPushButton *m_browseToolsBtn = nullptr;
    QPushButton *m_buildBtn = nullptr;
    QPushButton *m_downloadBtn = nullptr;
    QPushButton *m_closeConnectionBtn = nullptr;
    QLabel *m_jobLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_nluCountLabel = nullptr;
    QLabel *m_nluHintLabel = nullptr;
    QLabel *m_platformDirLabel = nullptr;
    QProgressBar *m_progressBar = nullptr;
    QPlainTextEdit *m_logView = nullptr;
    QListWidget *m_commandList = nullptr;
    QTimer *m_heartbeatTimer = nullptr;
    QPushButton *m_smartPiBtn = nullptr;
    QPushButton *m_aiThinkerBtn = nullptr;
    QPushButton *m_hivoiceBtn = nullptr;
    QPushButton *m_choosePlatformDirBtn = nullptr;
    QPushButton *m_openPlatformDirBtn = nullptr;
    QPushButton *m_importPlatformBtn = nullptr;
    QString m_platformDownloadDir;

    // Network / anonymous connection state
    QNetworkAccessManager *m_network = nullptr;
    QString m_serverUrl;
    QString m_connectionBaseUrl;
    QString m_csrfToken;
    bool m_connectionActive = false;
    bool m_connecting = false;
    bool m_uploading = false;
    bool m_downloading = false;
    bool m_closingConnection = false;
    bool m_polling = false;
    bool m_pollInFlight = false;
    bool m_heartbeatInFlight = false;

    // Current job
    QString m_jobId;
    QString m_jobStatus;
    QString m_expectedSha256;
    qint64 m_expectedSize = 0;
    qint64 m_logOffset = 0;
    QStringList m_nluCommands;
};

#endif // CLOUDBUILDDIALOG_H
