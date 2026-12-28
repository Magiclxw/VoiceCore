#include "cloudbuilddialog.h"

#include <QApplication>
#include <QCloseEvent>
#include <QColor>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QNetworkCookieJar>
#include <QNetworkReply>
#include <QPlainTextEdit>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QSplitter>
#include <QStandardPaths>
#include <QTextCursor>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace {

const char *const kDefaultServerUrl = "http://8.133.231.50";
const qint64 kMaxUploadBytes = 150LL * 1024LL * 1024LL;
const int kMaxFiles = 5000;

QString serverMessage(const QByteArray &body, int statusCode, const QString &networkError)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (doc.isObject()) {
        const QJsonObject obj = doc.object();
        const QString error = obj.value(QStringLiteral("error")).toString().trimmed();
        if (!error.isEmpty())
            return error;
    }
    const QString text = QString::fromUtf8(body.left(300)).trimmed();
    if (!text.isEmpty() && !text.startsWith(QLatin1Char('<')))
        return text;
    if (!networkError.isEmpty())
        return networkError;
    if (statusCode > 0)
        return QStringLiteral("服务器返回 HTTP %1").arg(statusCode);
    return QStringLiteral("网络请求失败");
}

QString statusColor(const QString &status)
{
    if (status == QStringLiteral("succeeded"))
        return QStringLiteral("#2e7d32");
    if (status == QStringLiteral("failed") || status == QStringLiteral("interrupted"))
        return QStringLiteral("#c62828");
    if (status == QStringLiteral("running") || status == QStringLiteral("queued"))
        return QStringLiteral("#1976d2");
    return QStringLiteral("#555555");
}

QString nluEmptyText(const QString &status)
{
    if (status == QStringLiteral("missing"))
        return QStringLiteral("编译后的 include/uni_nlu_content.h 不存在。");
    if (status == QStringLiteral("too_large"))
        return QStringLiteral("include/uni_nlu_content.h 超过 4 MB，未解析中文指令。");
    if (status == QStringLiteral("unreadable") || status == QStringLiteral("invalid_path"))
        return QStringLiteral("无法读取 include/uni_nlu_content.h。");
    return QStringLiteral("文件中未找到中文指令。");
}

} // namespace

CloudBuildDialog::CloudBuildDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(QStringLiteral("VoiceCore 云端固件构建"));
    setObjectName(QStringLiteral("cloudBuildDialog"));
    resize(880, 800);
    setMinimumSize(760, 680);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->setSpacing(8);

    auto *title = new QLabel(QStringLiteral("VoiceCore 云端固件构建"), this);
    title->setStyleSheet(QStringLiteral("font-size: 19px; font-weight: bold; color: #123b2d;"));
    root->addWidget(title);

    auto *subtitle = new QLabel(
        QStringLiteral("内置构建服务（匿名连接，无需密码） · 上传 include / tools 后直接查看日志、中文指令并下载固件。"), this);
    subtitle->setStyleSheet(QStringLiteral("color: #687b70; font-size: 11px;"));
    root->addWidget(subtitle);

    auto *platformRow = new QHBoxLayout();
    platformRow->setSpacing(6);
    auto *platformTitle = new QLabel(QStringLiteral("开发平台:"), this);
    platformTitle->setToolTip(QStringLiteral("在合作平台上生成 include、tools 等固件构建文件"));
    platformRow->addWidget(platformTitle);
    auto makePlatformButton = [this](const QString &text, const QString &objectName,
                                     const QString &tip) {
        auto *button = new QPushButton(text, this);
        button->setObjectName(objectName);
        button->setMinimumHeight(28);
        button->setToolTip(tip);
        button->setStyleSheet(QStringLiteral(
            "QPushButton { padding: 4px 9px; font-weight: bold; color: #0b5c43; "
            "background: #e5f4eb; border: 1px solid #bfe0cf; border-radius: 4px; }"
            "QPushButton:hover { background: #d2ebdc; }"
            "QPushButton:disabled { color: #8fa99b; background: #f2f6f3; border-color: #dce6df; }"));
        return button;
    };
    m_smartPiBtn = makePlatformButton(
        QStringLiteral("智能公元 ↗"), QStringLiteral("platformSmartPiButton"),
        QStringLiteral("打开智能公元平台：https://www.smartpi.cn/\n"
                       "使用上位机专用平台浏览器，下载自动保存到平台下载目录"));
    m_aiThinkerBtn = makePlatformButton(
        QStringLiteral("安信可 ↗"), QStringLiteral("platformAiThinkerButton"),
        QStringLiteral("打开安信可语音平台：https://voice.ai-thinker.com/\n"
                       "使用上位机专用平台浏览器，下载自动保存到平台下载目录"));
    m_hivoiceBtn = makePlatformButton(
        QStringLiteral("云知声 ↗"), QStringLiteral("platformHivoiceButton"),
        QStringLiteral("打开云知声平台：https://udp.hivoice.cn/product/list\n"
                       "使用上位机专用平台浏览器，下载自动保存到平台下载目录"));
    platformRow->addWidget(m_smartPiBtn);
    platformRow->addWidget(m_aiThinkerBtn);
    platformRow->addWidget(m_hivoiceBtn);
    platformRow->addStretch();

    m_platformDirLabel = new QLabel(this);
    m_platformDirLabel->setObjectName(QStringLiteral("platformDirLabel"));
    m_platformDirLabel->setStyleSheet(QStringLiteral("color: #687b70; font-size: 10px;"));
    m_platformDirLabel->setMaximumWidth(220);
    platformRow->addWidget(m_platformDirLabel);

    const QString platformFileStyle = QStringLiteral(
        "QPushButton { padding: 4px 8px; color: #445b50; border: 1px solid #c9d6cc; "
        "background: #f8faf7; border-radius: 4px; }"
        "QPushButton:hover { background: #edf4ef; border-color: #a9c1b1; }"
        "QPushButton:disabled { color: #9aaba0; background: #fafbfa; }");
    m_choosePlatformDirBtn = new QPushButton(QStringLiteral("下载目录…"), this);
    m_choosePlatformDirBtn->setObjectName(QStringLiteral("platformDirChooseButton"));
    m_choosePlatformDirBtn->setMinimumHeight(28);
    m_choosePlatformDirBtn->setStyleSheet(platformFileStyle);
    m_choosePlatformDirBtn->setToolTip(QStringLiteral("选择平台网页下载文件的保存目录"));
    platformRow->addWidget(m_choosePlatformDirBtn);

    m_openPlatformDirBtn = new QPushButton(QStringLiteral("打开"), this);
    m_openPlatformDirBtn->setObjectName(QStringLiteral("platformDirOpenButton"));
    m_openPlatformDirBtn->setMinimumHeight(28);
    m_openPlatformDirBtn->setStyleSheet(platformFileStyle);
    m_openPlatformDirBtn->setToolTip(QStringLiteral("在文件资源管理器中打开平台下载目录"));
    platformRow->addWidget(m_openPlatformDirBtn);

    m_importPlatformBtn = new QPushButton(QStringLiteral("识别并填入"), this);
    m_importPlatformBtn->setObjectName(QStringLiteral("platformImportButton"));
    m_importPlatformBtn->setMinimumHeight(28);
    m_importPlatformBtn->setStyleSheet(platformFileStyle);
    m_importPlatformBtn->setToolTip(QStringLiteral(
        "扫描平台下载目录，自动解压 ZIP 并把最新的 include / tools 填入上传目录"));
    platformRow->addWidget(m_importPlatformBtn);
    root->addLayout(platformRow);

    auto *dirGroup = new QGroupBox(QStringLiteral("上传目录"), this);
    auto *dirGrid = new QGridLayout(dirGroup);
    dirGrid->setContentsMargins(10, 16, 10, 8);
    dirGrid->setHorizontalSpacing(8);
    dirGrid->setVerticalSpacing(6);

    m_includeDirEdit = new QLineEdit(dirGroup);
    m_includeDirEdit->setObjectName(QStringLiteral("includeDirEdit"));
    m_includeDirEdit->setReadOnly(true);
    m_includeDirEdit->setPlaceholderText(QStringLiteral("请选择完整的 include 目录"));
    m_includeDirEdit->setToolTip(QStringLiteral("include 目录路径"));
    m_browseIncludeBtn = new QPushButton(QStringLiteral("浏览…"), dirGroup);
    m_browseIncludeBtn->setObjectName(QStringLiteral("browseIncludeButton"));
    m_browseIncludeBtn->setToolTip(QStringLiteral("选择完整的 include 目录"));
    dirGrid->addWidget(new QLabel(QStringLiteral("include"), dirGroup), 0, 0);
    dirGrid->addWidget(m_includeDirEdit, 0, 1);
    dirGrid->addWidget(m_browseIncludeBtn, 0, 2);

    m_toolsDirEdit = new QLineEdit(dirGroup);
    m_toolsDirEdit->setObjectName(QStringLiteral("toolsDirEdit"));
    m_toolsDirEdit->setReadOnly(true);
    m_toolsDirEdit->setPlaceholderText(QStringLiteral("请选择完整的 tools 目录"));
    m_toolsDirEdit->setToolTip(QStringLiteral("tools 目录路径"));
    m_browseToolsBtn = new QPushButton(QStringLiteral("浏览…"), dirGroup);
    m_browseToolsBtn->setObjectName(QStringLiteral("browseToolsButton"));
    m_browseToolsBtn->setToolTip(QStringLiteral("选择完整的 tools 目录"));
    dirGrid->addWidget(new QLabel(QStringLiteral("tools"), dirGroup), 1, 0);
    dirGrid->addWidget(m_toolsDirEdit, 1, 1);
    dirGrid->addWidget(m_browseToolsBtn, 1, 2);

    auto *dirHint = new QLabel(
        QStringLiteral("目录可包含任意层级子目录；tools 目录必须包含 scripts/res_build_tool.py。"), dirGroup);
    dirHint->setStyleSheet(QStringLiteral("color: #888; font-size: 10px;"));
    dirGrid->addWidget(dirHint, 2, 0, 1, 3);
    dirGrid->setColumnStretch(1, 1);
    root->addWidget(dirGroup);

    auto *actionRow = new QHBoxLayout();
    actionRow->setSpacing(8);
    m_buildBtn = new QPushButton(QStringLiteral("上传并编译"), this);
    m_buildBtn->setObjectName(QStringLiteral("buildButton"));
    m_buildBtn->setMinimumHeight(32);
    m_buildBtn->setMinimumWidth(130);
    m_buildBtn->setStyleSheet(QStringLiteral(
        "QPushButton { padding: 5px 12px; font-weight: bold; background: #1976d2; "
        "color: white; border: none; border-radius: 4px; }"
        "QPushButton:hover { background: #1565c0; }"
        "QPushButton:disabled { background: #a9c4df; color: #f4f8fb; }"));
    m_downloadBtn = new QPushButton(QStringLiteral("下载固件"), this);
    m_downloadBtn->setObjectName(QStringLiteral("downloadButton"));
    m_downloadBtn->setMinimumHeight(32);
    m_downloadBtn->setMinimumWidth(130);
    m_downloadBtn->setStyleSheet(QStringLiteral(
        "QPushButton { padding: 5px 12px; font-weight: bold; background: #2e7d32; "
        "color: white; border: none; border-radius: 4px; }"
        "QPushButton:hover { background: #1b5e20; }"
        "QPushButton:disabled { background: #b9c9bd; color: #f2f6f3; }"));
    m_closeConnectionBtn = new QPushButton(QStringLiteral("断开并清除"), this);
    m_closeConnectionBtn->setObjectName(QStringLiteral("closeConnectionButton"));
    m_closeConnectionBtn->setMinimumHeight(32);
    m_closeConnectionBtn->setToolTip(QStringLiteral("结束本次匿名连接，清除服务器内存中的固件和指令"));
    actionRow->addWidget(m_buildBtn);
    actionRow->addWidget(m_downloadBtn);
    actionRow->addWidget(m_closeConnectionBtn);
    actionRow->addStretch();
    root->addLayout(actionRow);

    auto *jobRow = new QHBoxLayout();
    m_jobLabel = new QLabel(QStringLiteral("尚未提交构建"), this);
    m_jobLabel->setObjectName(QStringLiteral("jobLabel"));
    m_jobLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #1976d2;"));
    jobRow->addWidget(m_jobLabel);
    jobRow->addStretch();
    auto *ephemeralNote = new QLabel(
        QStringLiteral("固件和指令仅在本次连接内存中保留，关闭/断开/超时后清除"), this);
    ephemeralNote->setStyleSheet(QStringLiteral("color: #888; font-size: 10px;"));
    jobRow->addWidget(ephemeralNote);
    root->addLayout(jobRow);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setObjectName(QStringLiteral("progressBar"));
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(false);
    m_progressBar->setMaximumHeight(18);
    root->addWidget(m_progressBar);

    m_statusLabel = new QLabel(QStringLiteral("请选择 include 与 tools 目录后开始编译。"), this);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet(QStringLiteral("color: #555555; font-size: 12px;"));
    root->addWidget(m_statusLabel);

    auto *splitter = new QSplitter(Qt::Vertical, this);
    splitter->setChildrenCollapsible(false);

    auto *commandGroup = new QGroupBox(QStringLiteral("中文指令"), splitter);
    auto *commandLayout = new QVBoxLayout(commandGroup);
    commandLayout->setContentsMargins(10, 16, 10, 8);
    commandLayout->setSpacing(6);
    auto *commandHead = new QHBoxLayout();
    m_nluHintLabel = new QLabel(
        QStringLiteral("来自编译后的 include/uni_nlu_content.h"), commandGroup);
    m_nluHintLabel->setStyleSheet(QStringLiteral("color: #888; font-size: 10px;"));
    commandHead->addWidget(m_nluHintLabel);
    commandHead->addStretch();
    m_nluCountLabel = new QLabel(QStringLiteral("尚未编译"), commandGroup);
    m_nluCountLabel->setObjectName(QStringLiteral("nluCountLabel"));
    m_nluCountLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #1976d2;"));
    commandHead->addWidget(m_nluCountLabel);
    commandLayout->addLayout(commandHead);

    m_commandList = new QListWidget(commandGroup);
    m_commandList->setObjectName(QStringLiteral("commandList"));
    m_commandList->setAlternatingRowColors(true);
    m_commandList->setUniformItemSizes(true);
    m_commandList->setMinimumHeight(120);
    m_commandList->setToolTip(QStringLiteral("本次构建解析出的中文指令（有序列表）"));
    commandLayout->addWidget(m_commandList, 1);
    splitter->addWidget(commandGroup);

    auto *logGroup = new QGroupBox(QStringLiteral("编译日志"), splitter);
    auto *logLayout = new QVBoxLayout(logGroup);
    logLayout->setContentsMargins(10, 16, 10, 8);
    m_logView = new QPlainTextEdit(logGroup);
    m_logView->setObjectName(QStringLiteral("logView"));
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(12000);
    m_logView->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    m_logView->setPlaceholderText(QStringLiteral("上传完成后，构建日志会实时显示在这里…"));
    QFont monoFont(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);
    monoFont.setPointSize(9);
    m_logView->setFont(monoFont);
    m_logView->setStyleSheet(QStringLiteral(
        "QPlainTextEdit { background: #101d17; color: #d5e8da; border: 1px solid #263f34; "
        "border-radius: 4px; padding: 6px; selection-background-color: #355c49; }"));
    logLayout->addWidget(m_logView, 1);
    splitter->addWidget(logGroup);

    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 2);
    splitter->setSizes(QList<int>() << 210 << 300);
    root->addWidget(splitter, 1);

    auto *footer = new QLabel(
        QStringLiteral("提示：服务器不保存历史固件；请在本窗口保持连接时下载。关闭窗口后连接心跳停止，服务器会在空闲超时后清除。"), this);
    footer->setStyleSheet(QStringLiteral("color: #888; font-size: 10px;"));
    footer->setWordWrap(true);
    root->addWidget(footer);

    m_heartbeatTimer = new QTimer(this);
    m_heartbeatTimer->setInterval(15000);
    connect(m_heartbeatTimer, &QTimer::timeout, this, &CloudBuildDialog::heartbeat);
    m_heartbeatTimer->start();

    connect(m_browseIncludeBtn, &QPushButton::clicked, this, &CloudBuildDialog::onChooseInclude);
    connect(m_browseToolsBtn, &QPushButton::clicked, this, &CloudBuildDialog::onChooseTools);
    connect(m_buildBtn, &QPushButton::clicked, this, &CloudBuildDialog::startBuild);
    connect(m_downloadBtn, &QPushButton::clicked, this, &CloudBuildDialog::downloadFirmware);
    connect(m_closeConnectionBtn, &QPushButton::clicked, this, &CloudBuildDialog::closeConnection);
    connect(m_smartPiBtn, &QPushButton::clicked, this, [this]() {
        openPlatformSite(QStringLiteral("智能公元平台"), QStringLiteral("https://www.smartpi.cn/"));
    });
    connect(m_aiThinkerBtn, &QPushButton::clicked, this, [this]() {
        openPlatformSite(QStringLiteral("安信可平台"), QStringLiteral("https://voice.ai-thinker.com/"));
    });
    connect(m_hivoiceBtn, &QPushButton::clicked, this, [this]() {
        openPlatformSite(QStringLiteral("云知声平台"), QStringLiteral("https://udp.hivoice.cn/product/list"));
    });
    connect(m_choosePlatformDirBtn, &QPushButton::clicked,
            this, &CloudBuildDialog::choosePlatformDownloadDirectory);
    connect(m_openPlatformDirBtn, &QPushButton::clicked,
            this, &CloudBuildDialog::openPlatformDownloadDirectory);
    connect(m_importPlatformBtn, &QPushButton::clicked,
            this, &CloudBuildDialog::importPlatformDownloads);

    m_network = new QNetworkAccessManager(this);
    QNetworkCookieJar *cookieJar = new QNetworkCookieJar(m_network);
    m_network->setCookieJar(cookieJar);

    QSettings settings(QStringLiteral("VoiceCore"), QStringLiteral("VoiceCore"));
    QString configuredServer = qEnvironmentVariable("VOICECORE_BUILD_SERVER").trimmed();
    if (configuredServer.isEmpty()) {
        configuredServer = settings.value(QStringLiteral("cloud/serverUrl"),
                                          QString::fromLatin1(kDefaultServerUrl)).toString();
    }
    m_serverUrl = configuredServer.trimmed();
    m_includeDirEdit->setText(settings.value(QStringLiteral("cloud/includeDir")).toString());
    m_toolsDirEdit->setText(settings.value(QStringLiteral("cloud/toolsDir")).toString());
    m_includeDirEdit->setCursorPosition(0);
    m_toolsDirEdit->setCursorPosition(0);
    m_includeDirEdit->setToolTip(m_includeDirEdit->text());
    m_toolsDirEdit->setToolTip(m_toolsDirEdit->text());
    QString defaultPlatformDir = QDir(
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .filePath(QStringLiteral("VoiceCorePlatforms"));
    if (QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation).isEmpty()) {
        defaultPlatformDir = QDir(QCoreApplication::applicationDirPath())
            .filePath(QStringLiteral("platform_downloads"));
    }
    setPlatformDownloadDirectory(settings.value(QStringLiteral("platform/downloadDir"),
                                                defaultPlatformDir).toString());

    updateControls();
}

CloudBuildDialog::~CloudBuildDialog() = default;

void CloudBuildDialog::setServerUrl(const QString &url)
{
    m_serverUrl = url.trimmed();
}

void CloudBuildDialog::setIncludeDirectory(const QString &path)
{
    const QString cleaned = QDir::cleanPath(path.trimmed());
    m_includeDirEdit->setText(cleaned);
    m_includeDirEdit->setCursorPosition(0);
    m_includeDirEdit->setToolTip(cleaned);
}

void CloudBuildDialog::setToolsDirectory(const QString &path)
{
    const QString cleaned = QDir::cleanPath(path.trimmed());
    m_toolsDirEdit->setText(cleaned);
    m_toolsDirEdit->setCursorPosition(0);
    m_toolsDirEdit->setToolTip(cleaned);
}

void CloudBuildDialog::saveSettings() const
{
    QSettings settings(QStringLiteral("VoiceCore"), QStringLiteral("VoiceCore"));
    settings.setValue(QStringLiteral("cloud/serverUrl"), normalizedServerUrl());
    settings.setValue(QStringLiteral("cloud/includeDir"), m_includeDirEdit->text());
    settings.setValue(QStringLiteral("cloud/toolsDir"), m_toolsDirEdit->text());
    settings.setValue(QStringLiteral("platform/downloadDir"), m_platformDownloadDir);
}

void CloudBuildDialog::setStatus(const QString &text, const QString &color)
{
    m_statusLabel->setText(text);
    m_statusLabel->setStyleSheet(QStringLiteral("color: %1; font-size: 12px;")
                                     .arg(color.isEmpty() ? QStringLiteral("#555555") : color));
}

void CloudBuildDialog::appendLogText(const QString &text)
{
    if (text.isEmpty())
        return;
    m_logView->moveCursor(QTextCursor::End);
    m_logView->insertPlainText(text);
    m_logView->moveCursor(QTextCursor::End);
}

void CloudBuildDialog::reportError(const QString &message)
{
    setStatus(message, QStringLiteral("#c62828"));
    appendLogText(QStringLiteral("\n[错误] %1\n").arg(message));
    emit errorOccurred(message);
}

void CloudBuildDialog::markConnectionInactive()
{
    m_connectionActive = false;
    m_csrfToken.clear();
    m_connectionBaseUrl.clear();
    updateControls();
}

bool CloudBuildDialog::isTerminalStatus(const QString &status)
{
    return status == QStringLiteral("succeeded") ||
           status == QStringLiteral("failed") ||
           status == QStringLiteral("interrupted");
}

QString CloudBuildDialog::formatBytes(qint64 bytes)
{
    if (bytes < 0)
        return QStringLiteral("—");
    if (bytes < 1024)
        return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024LL * 1024LL)
        return QStringLiteral("%1 KB").arg(QString::number(bytes / 1024.0, 'f', 1));
    return QStringLiteral("%1 MB").arg(QString::number(bytes / 1024.0 / 1024.0, 'f', 2));
}

QString CloudBuildDialog::normalizedServerUrl() const
{
    QString text = m_serverUrl.trimmed();
    if (text.isEmpty())
        return QString();
    if (!text.contains(QStringLiteral("://")))
        text.prepend(QStringLiteral("http://"));
    while (text.endsWith(QLatin1Char('/')))
        text.chop(1);
    const QUrl url(text);
    if (!url.isValid() || url.host().isEmpty() ||
        (url.scheme() != QStringLiteral("http") && url.scheme() != QStringLiteral("https")))
        return QString();
    return text;
}

QNetworkRequest CloudBuildDialog::makeAbsoluteRequest(const QUrl &url) const
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::ManualRedirectPolicy);
    request.setRawHeader("Accept", "application/json");
    return request;
}

QNetworkRequest CloudBuildDialog::makeRequest(const QString &path, bool withCsrf) const
{
    QNetworkRequest request = makeAbsoluteRequest(QUrl(m_connectionBaseUrl + path));
    if (withCsrf && !m_csrfToken.isEmpty())
        request.setRawHeader("X-CSRF-Token", m_csrfToken.toUtf8());
    return request;
}

void CloudBuildDialog::updateControls()
{
    const bool busy = m_connecting || m_uploading || m_downloading ||
                      m_closingConnection || m_polling;
    m_includeDirEdit->setEnabled(!busy);
    m_toolsDirEdit->setEnabled(!busy);
    m_browseIncludeBtn->setEnabled(!busy);
    m_browseToolsBtn->setEnabled(!busy);
    m_smartPiBtn->setEnabled(!busy);
    m_aiThinkerBtn->setEnabled(!busy);
    m_hivoiceBtn->setEnabled(!busy);
    m_choosePlatformDirBtn->setEnabled(!busy);
    m_openPlatformDirBtn->setEnabled(!busy);
    m_importPlatformBtn->setEnabled(!busy);
    m_buildBtn->setEnabled(!busy);
    if (m_connecting)
        m_buildBtn->setText(QStringLiteral("正在连接…"));
    else if (m_uploading)
        m_buildBtn->setText(QStringLiteral("正在上传…"));
    else if (m_polling)
        m_buildBtn->setText(QStringLiteral("正在编译…"));
    else
        m_buildBtn->setText(QStringLiteral("上传并编译"));
    m_downloadBtn->setEnabled(m_jobStatus == QStringLiteral("succeeded") && m_connectionActive && !busy);
    m_closeConnectionBtn->setEnabled(m_connectionActive && !busy);
}

void CloudBuildDialog::resetJobView()
{
    m_jobId.clear();
    m_jobStatus.clear();
    m_expectedSha256.clear();
    m_expectedSize = 0;
    m_logOffset = 0;
    m_nluCommands.clear();
    m_polling = false;
    m_pollInFlight = false;
    m_logView->clear();
    m_commandList->clear();
    m_nluCountLabel->setText(QStringLiteral("尚未编译"));
    m_nluCountLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #1976d2;"));
    m_jobLabel->setText(QStringLiteral("尚未提交构建"));
    m_jobLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #1976d2;"));
    m_downloadBtn->setText(QStringLiteral("下载固件"));
    m_downloadBtn->setEnabled(false);
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
}

void CloudBuildDialog::onChooseInclude()
{
    if (m_connecting || m_uploading || m_polling || m_downloading || m_closingConnection)
        return;
    QString startDir = m_includeDirEdit->text().trimmed();
    if (startDir.isEmpty())
        startDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选择 include 目录"), startDir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!dir.isEmpty()) {
        setIncludeDirectory(dir);
        saveSettings();
    }
}

void CloudBuildDialog::onChooseTools()
{
    if (m_connecting || m_uploading || m_polling || m_downloading || m_closingConnection)
        return;
    QString startDir = m_toolsDirEdit->text().trimmed();
    if (startDir.isEmpty())
        startDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选择 tools 目录"), startDir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!dir.isEmpty()) {
        setToolsDirectory(dir);
        saveSettings();
    }
}

void CloudBuildDialog::connectAndThen(const QString &baseUrl, const std::function<void(bool)> &callback)
{
    QNetworkRequest request = makeAbsoluteRequest(QUrl(baseUrl + QStringLiteral("/")));
    request.setRawHeader("Accept", "text/html");
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, callback, baseUrl]() {
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString netError = reply->errorString();
        const bool netFailed = reply->error() != QNetworkReply::NoError;
        const QByteArray body = reply->readAll();
        reply->deleteLater();
        if (code != 200 && code != 0) {
            reportError(QStringLiteral("连接构建服务器失败（HTTP %1）：%2")
                            .arg(code).arg(serverMessage(body, code, QString())));
            callback(false);
            return;
        }
        if (netFailed && code == 0) {
            reportError(QStringLiteral("无法连接构建服务器：%1").arg(netError));
            callback(false);
            return;
        }
        const QRegularExpression expression(
            QStringLiteral("name=\"csrf-token\"\\s+content=\"([^\"]+)\""));
        const QRegularExpressionMatch match =
            expression.match(QString::fromUtf8(body));
        if (!match.hasMatch()) {
            reportError(QStringLiteral("服务器响应中没有找到连接令牌，请确认服务器地址正确。"));
            callback(false);
            return;
        }
        m_connectionBaseUrl = baseUrl;
        m_csrfToken = match.captured(1);
        m_connectionActive = true;
        if (!m_heartbeatTimer->isActive())
            m_heartbeatTimer->start();
        updateControls();
        callback(true);
    });
}

void CloudBuildDialog::heartbeat()
{
    if (!m_connectionActive || m_csrfToken.isEmpty() || m_heartbeatInFlight)
        return;
    m_heartbeatInFlight = true;
    const QString identity = m_connectionBaseUrl + QLatin1Char('|') + m_csrfToken;
    QNetworkRequest request = makeRequest(QStringLiteral("/api/session/heartbeat"), true);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    QNetworkReply *reply = m_network->post(request, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply, identity]() {
        m_heartbeatInFlight = false;
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        reply->readAll();
        reply->deleteLater();
        const QString currentIdentity = m_connectionBaseUrl + QLatin1Char('|') + m_csrfToken;
        if (currentIdentity != identity)
            return;
        if (code == 401 || (code >= 300 && code < 400)) {
            m_connectionActive = false;
            m_csrfToken.clear();
            m_connectionBaseUrl.clear();
            if (m_jobStatus == QStringLiteral("succeeded") && !m_polling) {
                setStatus(QStringLiteral("服务器连接已过期，固件已清除；请重新上传编译。"),
                          QStringLiteral("#c62828"));
                m_downloadBtn->setEnabled(false);
            }
            updateControls();
        }
    });
}

bool CloudBuildDialog::collectFiles(const QString &directory, const QString &field,
                                    const QString &prefix, QList<UploadFile> *files,
                                    qint64 *totalBytes, QString *error) const
{
    const QDir root(directory);
    if (!root.exists()) {
        *error = QStringLiteral("目录不存在：%1").arg(QDir::toNativeSeparators(directory));
        return false;
    }
    QDirIterator iterator(directory,
                          QDir::Files | QDir::NoSymLinks | QDir::Hidden,
                          QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        const QString absolutePath = iterator.next();
        const QFileInfo info(iterator.fileInfo());
        if (info.isSymLink())
            continue;
        QString relativePath = root.relativeFilePath(absolutePath);
        relativePath.replace(QLatin1Char('\\'), QLatin1Char('/'));
        if (relativePath.isEmpty() || relativePath.startsWith(QStringLiteral("../")))
            continue;
        files->append(UploadFile{field, prefix + QLatin1Char('/') + relativePath, absolutePath});
        *totalBytes += info.size();
        if (files->size() > kMaxFiles) {
            *error = QStringLiteral("目录内文件数量超过 %1 个限制。").arg(kMaxFiles);
            return false;
        }
    }
    if (files->isEmpty()) {
        *error = QStringLiteral("%1 目录为空。").arg(prefix);
        return false;
    }
    return true;
}

bool CloudBuildDialog::buildMultipartBody(const QList<UploadFile> &files,
                                          const QByteArray &boundary,
                                          QByteArray *body, QString *error) const
{
    body->clear();
    qint64 estimated = 1024;
    for (const UploadFile &file : files)
        estimated += QFileInfo(file.absolutePath).size() + 512;
    body->reserve(static_cast<int>(qMin<qint64>(estimated, 160LL * 1024LL * 1024LL)));

    for (const UploadFile &file : files) {
        QFile input(file.absolutePath);
        if (!input.open(QIODevice::ReadOnly)) {
            *error = QStringLiteral("无法读取文件：%1").arg(QDir::toNativeSeparators(file.absolutePath));
            return false;
        }
        QByteArray filename = file.relativePath.toUtf8();
        filename.replace('\\', "\\\\");
        filename.replace('"', "\\\"");
        body->append("--");
        body->append(boundary);
        body->append("\r\nContent-Disposition: form-data; name=\"");
        body->append(file.field.toUtf8());
        body->append("\"; filename=\"");
        body->append(filename);
        body->append("\"\r\nContent-Type: application/octet-stream\r\n\r\n");
        while (!input.atEnd()) {
            const QByteArray chunk = input.read(256 * 1024);
            if (chunk.isEmpty() && input.error() != QFileDevice::NoError) {
                *error = QStringLiteral("读取文件失败：%1").arg(QDir::toNativeSeparators(file.absolutePath));
                return false;
            }
            body->append(chunk);
        }
        body->append("\r\n");
    }
    body->append("--");
    body->append(boundary);
    body->append("--\r\n");
    return true;
}

void CloudBuildDialog::startBuild()
{
    if (m_connecting || m_uploading || m_polling || m_downloading || m_closingConnection)
        return;
    const QString includeDir = m_includeDirEdit->text().trimmed();
    const QString toolsDir = m_toolsDirEdit->text().trimmed();
    if (includeDir.isEmpty() || !QDir(includeDir).exists()) {
        reportError(QStringLiteral("请选择有效的 include 目录。"));
        return;
    }
    if (toolsDir.isEmpty() || !QDir(toolsDir).exists()) {
        reportError(QStringLiteral("请选择有效的 tools 目录。"));
        return;
    }
    const QString requiredTool =
        QDir(toolsDir).filePath(QStringLiteral("scripts/res_build_tool.py"));
    if (!QFileInfo(requiredTool).isFile()) {
        reportError(QStringLiteral("tools 目录缺少 scripts/res_build_tool.py，请选择完整的 tools 目录。"));
        return;
    }
    const QString baseUrl = normalizedServerUrl();
    if (baseUrl.isEmpty()) {
        reportError(QStringLiteral("服务器地址无效，请输入 http:// 或 https:// 开头的地址。"));
        return;
    }
    saveSettings();
    m_serverUrl = baseUrl;
    m_connecting = true;
    updateControls();
    setStatus(QStringLiteral("正在建立匿名连接…"), QStringLiteral("#1976d2"));
    connectAndThen(baseUrl, [this](bool ok) {
        m_connecting = false;
        updateControls();
        if (ok)
            beginUpload();
    });
}

void CloudBuildDialog::beginUpload()
{
    if (m_connecting || m_uploading || m_polling || m_downloading || m_closingConnection)
        return;
    QList<UploadFile> files;
    qint64 totalBytes = 0;
    QString error;
    if (!collectFiles(m_includeDirEdit->text().trimmed(),
                      QStringLiteral("include_files"), QStringLiteral("include"),
                      &files, &totalBytes, &error) ||
        !collectFiles(m_toolsDirEdit->text().trimmed(),
                      QStringLiteral("tools_files"), QStringLiteral("tools"),
                      &files, &totalBytes, &error)) {
        reportError(error);
        return;
    }
    if (totalBytes > kMaxUploadBytes) {
        reportError(QStringLiteral("上传内容超过 150 MB 限制（当前 %1）。").arg(formatBytes(totalBytes)));
        return;
    }

    resetJobView();
    m_uploading = true;
    updateControls();
    setStatus(QStringLiteral("正在准备上传 %1 个文件（%2）…").arg(files.size()).arg(formatBytes(totalBytes)),
              QStringLiteral("#1976d2"));
    QCoreApplication::processEvents();

    const QByteArray boundary =
        "----VoiceCoreQtBoundary" +
        QByteArray::number(static_cast<qulonglong>(QRandomGenerator::global()->generate64()), 16);
    QByteArray body;
    if (!buildMultipartBody(files, boundary, &body, &error)) {
        m_uploading = false;
        updateControls();
        reportError(error);
        return;
    }

    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);

    QNetworkRequest request = makeRequest(QStringLiteral("/api/jobs"), true);
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("multipart/form-data; boundary=%1")
                          .arg(QString::fromLatin1(boundary)));
    request.setHeader(QNetworkRequest::ContentLengthHeader, static_cast<qint64>(body.size()));
    request.setRawHeader("Accept", "application/json");
    QNetworkReply *reply = m_network->post(request, body);
    connect(reply, &QNetworkReply::uploadProgress, this, [this](qint64 sent, qint64 total) {
        if (!m_uploading || total <= 0)
            return;
        const int percent = qBound(0, static_cast<int>(sent * 100 / total), 100);
        m_progressBar->setValue(percent);
        setStatus(QStringLiteral("正在上传 %1%（%2 / %3）…")
                      .arg(percent).arg(formatBytes(sent), formatBytes(total)),
                  QStringLiteral("#1976d2"));
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString netError = reply->errorString();
        const QByteArray responseBody = reply->readAll();
        reply->deleteLater();
        m_uploading = false;
        if (code == 201) {
            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(responseBody, &parseError);
            const QString jobId = doc.isObject()
                ? doc.object().value(QStringLiteral("id")).toString() : QString();
            if (jobId.isEmpty()) {
                m_progressBar->setRange(0, 100);
                m_progressBar->setValue(0);
                updateControls();
                reportError(QStringLiteral("服务器返回成功，但响应中没有任务编号。"));
                return;
            }
            m_jobId = jobId;
            m_jobStatus = QStringLiteral("queued");
            m_logOffset = 0;
            m_polling = true;
            m_pollInFlight = false;
            m_progressBar->setRange(0, 0);
            updateControls();
            setStatus(QStringLiteral("上传成功，任务已进入构建队列。"), QStringLiteral("#1976d2"));
            QTimer::singleShot(250, this, &CloudBuildDialog::pollJob);
            return;
        }
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(0);
        if (code == 401 || (code >= 300 && code < 400))
            markConnectionInactive();
        updateControls();
        reportError(serverMessage(responseBody, code, netError));
    });
}

void CloudBuildDialog::pollJob()
{
    if (!m_polling || m_jobId.isEmpty() || m_pollInFlight)
        return;
    m_pollInFlight = true;
    QNetworkReply *reply = m_network->get(
        makeRequest(QStringLiteral("/api/jobs/%1").arg(m_jobId), false));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        m_pollInFlight = false;
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString netError = reply->errorString();
        const QByteArray body = reply->readAll();
        reply->deleteLater();
        if (code == 200) {
            QJsonParseError parseError;
            const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
            if (!doc.isObject()) {
                m_polling = false;
                reportError(QStringLiteral("服务器返回了无法解析的任务状态。"));
                updateControls();
                emit jobFinished(false);
                return;
            }
            handleJob(doc.object());
            fetchLog();
            return;
        }
        if (code == 401 || code == 403 || (code >= 300 && code < 400)) {
            m_polling = false;
            markConnectionInactive();
            updateControls();
            reportError(QStringLiteral("连接已过期，构建任务和固件已从服务器清除，请重新上传编译。"));
            emit jobFinished(false);
            return;
        }
        if (code == 404) {
            m_polling = false;
            m_jobId.clear();
            m_jobStatus.clear();
            updateControls();
            reportError(QStringLiteral("构建任务不存在或连接已失效。"));
            emit jobFinished(false);
            return;
        }
        if (code == 0) {
            if (m_polling)
                QTimer::singleShot(2000, this, &CloudBuildDialog::pollJob);
            return;
        }
        m_polling = false;
        updateControls();
        reportError(serverMessage(body, code, netError));
        emit jobFinished(false);
    });
}

void CloudBuildDialog::fetchLog()
{
    if (m_jobId.isEmpty())
        return;
    QNetworkReply *reply = m_network->get(
        makeRequest(QStringLiteral("/jobs/%1/log?offset=%2").arg(m_jobId).arg(m_logOffset), false));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QByteArray data = reply->readAll();
        const bool reset = reply->rawHeader("X-Log-Reset") == "1";
        reply->deleteLater();
        const bool terminal = isTerminalStatus(m_jobStatus);
        if (code == 200) {
            if (reset) {
                m_logView->clear();
                m_logOffset = 0;
            }
            if (!data.isEmpty()) {
                appendLogText(QString::fromUtf8(data));
                m_logOffset += data.size();
            }
            if (terminal) {
                m_polling = false;
                updateControls();
                emit jobFinished(m_jobStatus == QStringLiteral("succeeded"));
            } else if (m_polling) {
                QTimer::singleShot(1500, this, &CloudBuildDialog::pollJob);
            }
            return;
        }
        if (code == 401 || code == 403 || (code >= 300 && code < 400)) {
            m_polling = false;
            markConnectionInactive();
            updateControls();
            reportError(QStringLiteral("连接已过期，无法继续读取构建日志。"));
            emit jobFinished(false);
            return;
        }
        if (code == 404) {
            m_polling = false;
            updateControls();
            reportError(QStringLiteral("构建任务不存在或连接已失效。"));
            emit jobFinished(false);
            return;
        }
        if (code == 0) {
            if (terminal) {
                m_polling = false;
                updateControls();
                emit jobFinished(m_jobStatus == QStringLiteral("succeeded"));
            } else if (m_polling) {
                QTimer::singleShot(2000, this, &CloudBuildDialog::pollJob);
            }
            return;
        }
        if (terminal) {
            m_polling = false;
            updateControls();
            emit jobFinished(m_jobStatus == QStringLiteral("succeeded"));
        } else if (m_polling) {
            QTimer::singleShot(2000, this, &CloudBuildDialog::pollJob);
        }
    });
}

void CloudBuildDialog::renderCommands(const QStringList &commands, const QString &nluStatus)
{
    m_commandList->clear();
    if (commands.isEmpty()) {
        auto *placeholder = new QListWidgetItem(nluEmptyText(nluStatus), m_commandList);
        placeholder->setFlags(placeholder->flags() & ~Qt::ItemIsEnabled & ~Qt::ItemIsSelectable);
        placeholder->setForeground(QColor(QStringLiteral("#888888")));
        m_nluCountLabel->setText(QStringLiteral("0 条"));
        m_nluCountLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #888888;"));
        return;
    }
    for (int i = 0; i < commands.size(); ++i) {
        const QString number = QStringLiteral("%1").arg(i + 1, 2, 10, QLatin1Char('0'));
        auto *item = new QListWidgetItem(
            QStringLiteral("%1   %2").arg(number, commands.at(i)), m_commandList);
        item->setToolTip(commands.at(i));
    }
    m_nluCountLabel->setText(QStringLiteral("%1 条").arg(commands.size()));
    m_nluCountLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #2e7d32;"));
}

void CloudBuildDialog::handleJob(const QJsonObject &job)
{
    m_jobStatus = job.value(QStringLiteral("status")).toString();
    const QString statusLabel = job.value(QStringLiteral("status_label")).toString();
    const QString message = job.value(QStringLiteral("message")).toString();
    m_jobLabel->setText(QStringLiteral("任务 #%1 · %2").arg(m_jobId.left(8), statusLabel));
    m_jobLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: %1;").arg(statusColor(m_jobStatus)));
    setStatus(message, statusColor(m_jobStatus));

    if (m_jobStatus == QStringLiteral("succeeded")) {
        m_expectedSha256 = job.value(QStringLiteral("artifact_sha256")).toString();
        m_expectedSize = static_cast<qint64>(job.value(QStringLiteral("artifact_size")).toDouble());
        QStringList commands;
        const QJsonArray array = job.value(QStringLiteral("nlu_commands")).toArray();
        for (const QJsonValue &value : array)
            commands.append(value.toString());
        m_nluCommands = commands;
        renderCommands(commands, job.value(QStringLiteral("nlu_status")).toString());
        m_downloadBtn->setText(QStringLiteral("下载固件 (%1)").arg(formatBytes(m_expectedSize)));
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(100);
    } else {
        m_expectedSha256.clear();
        m_expectedSize = 0;
        m_nluCommands.clear();
        m_commandList->clear();
        if (m_jobStatus == QStringLiteral("failed") || m_jobStatus == QStringLiteral("interrupted")) {
            m_nluCountLabel->setText(QStringLiteral("—"));
            m_nluCountLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #888888;"));
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(0);
        } else {
            m_nluCountLabel->setText(QStringLiteral("尚未编译"));
            m_nluCountLabel->setStyleSheet(QStringLiteral("font-weight: bold; color: #1976d2;"));
            m_progressBar->setRange(0, 0);
        }
    }
    updateControls();
}

void CloudBuildDialog::setPlatformDownloadDirectory(const QString &path)
{
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty())
        return;
    m_platformDownloadDir = QDir::cleanPath(QDir(trimmed).absolutePath());
    updatePlatformDirUi();
}

void CloudBuildDialog::updatePlatformDirUi()
{
    if (!m_platformDirLabel)
        return;
    const QString native = QDir::toNativeSeparators(m_platformDownloadDir);
    const QFontMetrics metrics(m_platformDirLabel->font());
    m_platformDirLabel->setText(metrics.elidedText(native, Qt::ElideMiddle, 190));
    m_platformDirLabel->setToolTip(
        QStringLiteral("平台下载目录：%1\n平台网页触发的下载会自动保存到这里，"
                       "下载后点击“识别并填入”。").arg(native));
}

QString CloudBuildDialog::sanitizeDirectoryName(const QString &name)
{
    QString result = name;
    result.replace(QRegularExpression(QStringLiteral("[<>:\"/\\\\|?*\\x00-\\x1f]")),
                   QStringLiteral("_"));
    result = result.trimmed();
    while (result.endsWith(QLatin1Char('.')) || result.endsWith(QLatin1Char(' ')))
        result.chop(1);
    if (result.size() > 60)
        result = result.left(60);
    return result.isEmpty() ? QStringLiteral("archive") : result;
}

QString CloudBuildDialog::findBrowserExecutable()
{
    QStringList candidates;
#ifdef Q_OS_WIN
    const QString pf86 = qEnvironmentVariable("ProgramFiles(x86)");
    const QString pf = qEnvironmentVariable("ProgramFiles");
    const QString local = qEnvironmentVariable("LOCALAPPDATA");
    if (!pf86.isEmpty()) {
        candidates << QDir(pf86).filePath(QStringLiteral("Microsoft/Edge/Application/msedge.exe"));
        candidates << QDir(pf86).filePath(QStringLiteral("Google/Chrome/Application/chrome.exe"));
    }
    if (!pf.isEmpty()) {
        candidates << QDir(pf).filePath(QStringLiteral("Microsoft/Edge/Application/msedge.exe"));
        candidates << QDir(pf).filePath(QStringLiteral("Google/Chrome/Application/chrome.exe"));
    }
    if (!local.isEmpty()) {
        candidates << QDir(local).filePath(QStringLiteral("Microsoft/Edge/Application/msedge.exe"));
        candidates << QDir(local).filePath(QStringLiteral("Google/Chrome/Application/chrome.exe"));
    }
    const QString edgeOnPath = QStandardPaths::findExecutable(QStringLiteral("msedge.exe"));
    if (!edgeOnPath.isEmpty())
        candidates << edgeOnPath;
    const QString chromeOnPath = QStandardPaths::findExecutable(QStringLiteral("chrome.exe"));
    if (!chromeOnPath.isEmpty())
        candidates << chromeOnPath;
#endif
    for (const QString &candidate : candidates) {
        const QFileInfo info(candidate);
        if (info.exists() && info.isFile())
            return QDir::cleanPath(info.absoluteFilePath());
    }
    return QString();
}

bool CloudBuildDialog::prepareBrowserProfile(const QString &profileDir,
                                             const QString &downloadDir, QString *error)
{
    const QString defaultDir = QDir(profileDir).filePath(QStringLiteral("Default"));
    if (!QDir().mkpath(defaultDir)) {
        *error = QStringLiteral("无法创建平台浏览器配置目录：%1")
                     .arg(QDir::toNativeSeparators(defaultDir));
        return false;
    }
    const QString preferencesPath =
        QDir(defaultDir).filePath(QStringLiteral("Preferences"));
    QJsonObject preferences;
    QFile existing(preferencesPath);
    if (existing.open(QIODevice::ReadOnly)) {
        QJsonParseError parseError;
        const QJsonDocument document = QJsonDocument::fromJson(existing.readAll(), &parseError);
        if (parseError.error == QJsonParseError::NoError && document.isObject())
            preferences = document.object();
        existing.close();
    }
    QJsonObject download = preferences.value(QStringLiteral("download")).toObject();
    download[QStringLiteral("default_directory")] = QDir::toNativeSeparators(downloadDir);
    download[QStringLiteral("prompt_for_download")] = false;
    download[QStringLiteral("directory_upgrade")] = true;
    preferences[QStringLiteral("download")] = download;

    QSaveFile output(preferencesPath);
    if (!output.open(QIODevice::WriteOnly)) {
        *error = QStringLiteral("无法写入平台浏览器下载配置。");
        return false;
    }
    output.write(QJsonDocument(preferences).toJson(QJsonDocument::Indented));
    if (!output.commit()) {
        *error = QStringLiteral("无法保存平台浏览器下载配置。");
        return false;
    }
    QFile firstRun(QDir(profileDir).filePath(QStringLiteral("First Run")));
    if (firstRun.open(QIODevice::WriteOnly))
        firstRun.close();
    return true;
}

void CloudBuildDialog::openPlatformSite(const QString &name, const QString &url)
{
    QDir().mkpath(m_platformDownloadDir);
    const QString browser = findBrowserExecutable();
    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString profileDir = QDir(appData.isEmpty()
                                        ? QDir(QCoreApplication::applicationDirPath())
                                              .filePath(QStringLiteral("platform_browser"))
                                        : appData)
                                   .filePath(QStringLiteral("platform_browser_profile"));
    QString error;
    bool openedWithPlatformBrowser = false;
    if (!browser.isEmpty() && prepareBrowserProfile(profileDir, m_platformDownloadDir, &error)) {
        QStringList arguments;
        arguments << QStringLiteral("--app=%1").arg(url)
                  << QStringLiteral("--user-data-dir=%1").arg(QDir::toNativeSeparators(profileDir))
                  << QStringLiteral("--no-first-run")
                  << QStringLiteral("--no-default-browser-check")
                  << QStringLiteral("--disable-sync")
                  << QStringLiteral("--disable-features=msEdgeFirstRunExperience");
        openedWithPlatformBrowser = QProcess::startDetached(browser, arguments);
        if (!openedWithPlatformBrowser)
            error = QStringLiteral("启动平台浏览器失败");
    }
    bool opened = openedWithPlatformBrowser;
    if (!opened)
        opened = QDesktopServices::openUrl(QUrl(url));
    if (!opened) {
        reportError(QStringLiteral("无法打开%1（%2）：%3")
                        .arg(name, url, error.isEmpty() ? QStringLiteral("没有可用的浏览器")
                                                        : error));
        return;
    }
    if (openedWithPlatformBrowser) {
        setStatus(QStringLiteral("已打开%1（独立平台浏览器）。平台下载保存到：%2，"
                                 "下载后点击“识别并填入”。")
                      .arg(name, QDir::toNativeSeparators(m_platformDownloadDir)),
                  QStringLiteral("#1976d2"));
    } else {
        setStatus(QStringLiteral("已用系统默认浏览器打开%1。请把平台下载文件放入：%2，"
                                 "再点击“识别并填入”。")
                      .arg(name, QDir::toNativeSeparators(m_platformDownloadDir)),
                  QStringLiteral("#1976d2"));
    }
}

void CloudBuildDialog::choosePlatformDownloadDirectory()
{
    if (m_connecting || m_uploading || m_polling || m_downloading || m_closingConnection)
        return;
    QString startDir = m_platformDownloadDir;
    if (!QDir(startDir).exists())
        startDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString dir = QFileDialog::getExistingDirectory(
        this, QStringLiteral("选择平台下载目录"), startDir,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (dir.isEmpty())
        return;
    setPlatformDownloadDirectory(dir);
    QDir().mkpath(m_platformDownloadDir);
    saveSettings();
    setStatus(QStringLiteral("平台下载目录已设为：%1。"
                             "如已打开平台窗口，请关闭后重新打开，使新的下载目录生效。")
                  .arg(QDir::toNativeSeparators(m_platformDownloadDir)),
              QStringLiteral("#1976d2"));
}

void CloudBuildDialog::openPlatformDownloadDirectory()
{
    QDir().mkpath(m_platformDownloadDir);
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(m_platformDownloadDir)))
        reportError(QStringLiteral("无法打开平台下载目录：%1")
                        .arg(QDir::toNativeSeparators(m_platformDownloadDir)));
}

bool CloudBuildDialog::extractZipArchive(const QString &zipPath, const QString &destination,
                                          QString *error)
{
    QString tar = QStandardPaths::findExecutable(QStringLiteral("tar.exe"));
#ifdef Q_OS_WIN
    if (tar.isEmpty()) {
        const QFileInfo systemTar(
            QDir(qEnvironmentVariable("SystemRoot", QStringLiteral("C:/Windows")))
                .filePath(QStringLiteral("System32/tar.exe")));
        if (systemTar.isFile())
            tar = systemTar.absoluteFilePath();
    }
#endif
    if (tar.isEmpty()) {
        *error = QStringLiteral("系统缺少 tar.exe，无法自动解压 ZIP");
        return false;
    }
    QProcess process;
    process.setProgram(tar);
    process.setArguments(QStringList()
                         << QStringLiteral("-xf")
                         << QDir::toNativeSeparators(zipPath)
                         << QStringLiteral("-C")
                         << QDir::toNativeSeparators(destination));
    process.start();
    if (!process.waitForStarted(5000)) {
        *error = QStringLiteral("无法启动解压程序");
        return false;
    }
    if (!process.waitForFinished(90000)) {
        process.kill();
        process.waitForFinished(2000);
        *error = QStringLiteral("解压超时");
        return false;
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        const QString detail = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
        *error = detail.isEmpty() ? QStringLiteral("ZIP 解压失败") : detail.left(240);
        return false;
    }
    return true;
}

QString CloudBuildDialog::findPlatformDirectory(bool forTools) const
{
    QString bestPath;
    QDateTime bestTime;
    QDirIterator iterator(m_platformDownloadDir,
                          QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot,
                          QDirIterator::Subdirectories);
    while (iterator.hasNext()) {
        const QString path = QDir::cleanPath(iterator.next());
        const QFileInfo dirInfo(path);
        const QString expected = forTools ? QStringLiteral("tools") : QStringLiteral("include");
        if (dirInfo.fileName().compare(expected, Qt::CaseInsensitive) != 0)
            continue;
        QDateTime latest = dirInfo.lastModified();
        if (forTools) {
            const QFileInfo tool(QDir(path).filePath(QStringLiteral("scripts/res_build_tool.py")));
            if (!tool.isFile())
                continue;
            if (tool.lastModified() > latest)
                latest = tool.lastModified();
        } else {
            const QFileInfoList headers = QDir(path).entryInfoList(
                QStringList() << QStringLiteral("*.h"), QDir::Files | QDir::Readable);
            if (headers.isEmpty())
                continue;
            for (const QFileInfo &header : headers) {
                if (!latest.isValid() || header.lastModified() > latest)
                    latest = header.lastModified();
            }
        }
        if (!latest.isValid())
            continue;
        if (bestPath.isEmpty() || latest > bestTime) {
            bestPath = path;
            bestTime = latest;
        }
    }
    return bestPath;
}

void CloudBuildDialog::importPlatformDownloads()
{
    if (m_connecting || m_uploading || m_polling || m_downloading || m_closingConnection)
        return;
    if (m_platformDownloadDir.isEmpty()) {
        reportError(QStringLiteral("请先选择平台下载目录。"));
        return;
    }
    if (!QDir().mkpath(m_platformDownloadDir)) {
        reportError(QStringLiteral("无法创建平台下载目录：%1")
                        .arg(QDir::toNativeSeparators(m_platformDownloadDir)));
        return;
    }
    const QDir platformDir(m_platformDownloadDir);
    const QFileInfoList archives = platformDir.entryInfoList(
        QStringList() << QStringLiteral("*.zip"),
        QDir::Files | QDir::Readable, QDir::Time);
    QString lastExtractError;
    int extractedCount = 0;
    const int archivesToTry = qMin(archives.size(), 8);
    for (int i = 0; i < archivesToTry; ++i) {
        const QFileInfo &archive = archives.at(i);
        const QString destination = platformDir.filePath(
            QStringLiteral("_VoiceCore_extracted_") +
            sanitizeDirectoryName(archive.completeBaseName()));
        QDir(destination).removeRecursively();
        if (!QDir().mkpath(destination)) {
            lastExtractError = QStringLiteral("无法创建解压目录：%1")
                                   .arg(QDir::toNativeSeparators(destination));
            continue;
        }
        QString error;
        if (!extractZipArchive(archive.absoluteFilePath(), destination, &error)) {
            lastExtractError = QStringLiteral("%1：%2").arg(archive.fileName(), error);
            continue;
        }
        ++extractedCount;
    }

    const QString includeDir = findPlatformDirectory(false);
    const QString toolsDir = findPlatformDirectory(true);
    if (includeDir.isEmpty() && toolsDir.isEmpty()) {
        QString message = QStringLiteral("平台下载目录中未找到可用的 include / tools。");
        if (!lastExtractError.isEmpty())
            message += QStringLiteral(" 最近一次解压错误：%1").arg(lastExtractError);
        else
            message += QStringLiteral(" 请确认平台下载已完成（ZIP 会自动解压，其他格式请先手动解压）。");
        reportError(message);
        return;
    }
    if (!includeDir.isEmpty())
        setIncludeDirectory(includeDir);
    if (!toolsDir.isEmpty())
        setToolsDirectory(toolsDir);
    saveSettings();
    if (!includeDir.isEmpty() && !toolsDir.isEmpty()) {
        setStatus(QStringLiteral("已从平台下载识别并填入 include / tools（自动解压 %1 个 ZIP）：\n%2\n%3")
                      .arg(extractedCount)
                      .arg(QDir::toNativeSeparators(includeDir), QDir::toNativeSeparators(toolsDir)),
                  QStringLiteral("#2e7d32"));
    } else if (includeDir.isEmpty()) {
        setStatus(QStringLiteral("仅识别到 tools 目录：%1。未找到含头文件的 include 目录，"
                                 "请确认平台下载完整或手动选择 include。")
                      .arg(QDir::toNativeSeparators(toolsDir)),
                  QStringLiteral("#b26a00"));
    } else {
        setStatus(QStringLiteral("仅识别到 include 目录：%1。未找到包含 "
                                 "scripts/res_build_tool.py 的 tools 目录，请确认平台下载完整或手动选择 tools。")
                      .arg(QDir::toNativeSeparators(includeDir)),
                  QStringLiteral("#b26a00"));
    }
}

void CloudBuildDialog::downloadFirmware()
{
    if (m_jobId.isEmpty() || m_jobStatus != QStringLiteral("succeeded"))
        return;
    QSettings settings(QStringLiteral("VoiceCore"), QStringLiteral("VoiceCore"));
    QString startDir = settings.value(QStringLiteral("cloud/downloadDir")).toString();
    if (startDir.isEmpty() || !QDir(startDir).exists())
        startDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    const QString target = QFileDialog::getSaveFileName(
        this, QStringLiteral("保存固件"),
        QDir(startDir).filePath(QStringLiteral("uni_app_release_update.bin")),
        QStringLiteral("固件文件 (*.bin);;所有文件 (*)"));
    if (!target.isEmpty())
        downloadFirmwareTo(target);
}

bool CloudBuildDialog::downloadFirmwareTo(const QString &filePath)
{
    if (m_jobId.isEmpty() || m_jobStatus != QStringLiteral("succeeded") ||
        m_downloading || !m_connectionActive) {
        return false;
    }
    const QString target = QDir::cleanPath(filePath.trimmed());
    if (target.isEmpty()) {
        reportError(QStringLiteral("保存路径为空。"));
        return false;
    }
    const QFileInfo targetInfo(target);
    if (!QDir().mkpath(targetInfo.absolutePath())) {
        reportError(QStringLiteral("无法创建保存目录：%1").arg(QDir::toNativeSeparators(targetInfo.absolutePath())));
        return false;
    }

    m_downloading = true;
    updateControls();
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    setStatus(QStringLiteral("正在下载固件…"), QStringLiteral("#1976d2"));

    QNetworkRequest request = makeRequest(
        QStringLiteral("/jobs/%1/download").arg(m_jobId), false);
    request.setRawHeader("Accept", "application/octet-stream");
    QNetworkReply *reply = m_network->get(request);
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        if (!m_downloading)
            return;
        const int percent = total > 0
            ? qBound(0, static_cast<int>(received * 100 / total), 100)
            : 0;
        m_progressBar->setValue(percent);
        setStatus(QStringLiteral("正在下载固件 %1%（%2 / %3）…")
                      .arg(percent).arg(formatBytes(received), formatBytes(total)),
                  QStringLiteral("#1976d2"));
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, target]() {
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QString netError = reply->errorString();
        const QByteArray data = reply->readAll();
        reply->deleteLater();
        m_downloading = false;
        if (code == 401 || code == 403 || (code >= 300 && code < 400)) {
            markConnectionInactive();
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(0);
            updateControls();
            reportError(QStringLiteral("连接已过期，固件已被服务器清除，请重新上传编译。"));
            return;
        }
        if (code != 200) {
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(0);
            updateControls();
            reportError(QStringLiteral("固件下载失败：%1").arg(serverMessage(data, code, netError)));
            return;
        }
        const QString actualSha = QString::fromLatin1(
            QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
        if ((m_expectedSize > 0 && data.size() != m_expectedSize) ||
            (!m_expectedSha256.isEmpty() &&
             actualSha.compare(m_expectedSha256, Qt::CaseInsensitive) != 0)) {
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(0);
            updateControls();
            reportError(QStringLiteral("固件校验失败，文件未保存。"));
            return;
        }
        QSaveFile output(target);
        if (!output.open(QIODevice::WriteOnly) || output.write(data) != data.size() || !output.commit()) {
            output.cancelWriting();
            m_progressBar->setRange(0, 100);
            m_progressBar->setValue(0);
            updateControls();
            reportError(QStringLiteral("无法保存固件文件：%1").arg(QDir::toNativeSeparators(target)));
            return;
        }
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(100);
        updateControls();
        setStatus(QStringLiteral("固件下载完成，已保存到：%1").arg(QDir::toNativeSeparators(target)),
                  QStringLiteral("#2e7d32"));
        appendLogText(QStringLiteral("\n[下载] 固件已保存：%1\n[SHA-256] %2\n")
                          .arg(QDir::toNativeSeparators(target), actualSha));
        QSettings settings(QStringLiteral("VoiceCore"), QStringLiteral("VoiceCore"));
        settings.setValue(QStringLiteral("cloud/downloadDir"), QFileInfo(target).absolutePath());
        emit firmwareDownloaded(target);
    });
    return true;
}

void CloudBuildDialog::closeConnection()
{
    if (!m_connectionActive || m_connecting || m_uploading || m_polling ||
        m_downloading || m_closingConnection)
        return;
    const QString token = m_csrfToken;
    const QString base = m_connectionBaseUrl;
    m_connectionActive = false;
    m_csrfToken.clear();
    m_connectionBaseUrl.clear();
    m_closingConnection = true;
    updateControls();

    QNetworkRequest request = makeAbsoluteRequest(QUrl(base + QStringLiteral("/session/close")));
    request.setHeader(QNetworkRequest::ContentTypeHeader,
                      QStringLiteral("application/x-www-form-urlencoded"));
    const QByteArray body = QByteArray("csrf_token=") + QUrl::toPercentEncoding(token);
    QNetworkReply *reply = m_network->post(request, body);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->readAll();
        reply->deleteLater();
        m_closingConnection = false;
        resetJobView();
        m_connectionActive = false;
        m_csrfToken.clear();
        m_connectionBaseUrl.clear();
        setStatus(QStringLiteral("已结束本次连接，服务器内存中的固件和中文指令已清除。"),
                  QStringLiteral("#555555"));
        updateControls();
    });
    // Hide the artifact immediately even if the network close request is slow.
    m_jobStatus.clear();
    m_downloadBtn->setEnabled(false);
    updateControls();
}

void CloudBuildDialog::closeEvent(QCloseEvent *event)
{
    if ((m_connecting || m_uploading || m_polling || m_downloading) &&
        QMessageBox::question(
            this, QStringLiteral("云端构建"),
            QStringLiteral("构建或下载仍在进行。关闭窗口后将失去本次连接及结果，是否继续？"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {
        event->ignore();
        return;
    }
    event->accept();
}
