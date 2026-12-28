#ifndef DEVICEPANEL_H
#define DEVICEPANEL_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QSpinBox>
#include <QGroupBox>
#include <QLineEdit>
#include <QCheckBox>

#include "src/core/hidmanager.h"

// ============================================================
// DevicePanel – Top panel for device enumeration and connection
// ============================================================
class DevicePanel : public QWidget
{
    Q_OBJECT
public:
    explicit DevicePanel(HidManager *manager, QWidget *parent = nullptr);

    void refreshDeviceList();
    void setConnected(bool connected);
    void setProgress(int current, int total);
    void setStatusMessage(const QString &msg);

signals:
    void resetRequested();
    void importRequested();
    void exportRequested();
    void firmwareUpdateRequested(int countdownSeconds);
    void cloudBuildRequested();
    void loadFromDeviceRequested();

private slots:
    void onRefreshClicked();
    void onConnectClicked();
    void onSleepTimeoutReceived(uint32_t timeoutMs);
    void onSendSleepTimeout();
    void onGetSleepTimeout();
    void onDisplayModeReceived(uint8_t mode);
    void onSendDisplayMode();
    void onGetDisplayMode();
    void onSendBootPassword();
    void onAutoStartToggled(bool enabled);

private:
    void updateAutoStartCheck();
    HidManager *m_manager;
    QComboBox *m_deviceCombo;
    QPushButton *m_refreshBtn;
    QPushButton *m_connectBtn;
    QLabel *m_statusLabel;
    QProgressBar *m_progressBar;

    QPushButton *m_resetBtn;
    QPushButton *m_firmwareUpdateBtn;
    QPushButton *m_cloudBuildBtn;
    QSpinBox *m_updateCountdownSpin;
    QPushButton *m_importBtn;
    QPushButton *m_exportBtn;

    // Sleep timeout
    QGroupBox *m_sleepGroup;
    QSpinBox *m_sleepTimeoutSpin;
    QPushButton *m_sleepGetBtn;
    QPushButton *m_sleepSetBtn;
    QLabel *m_sleepStatus;

    // Display mode
    QGroupBox *m_displayModeGroup;
    QComboBox *m_displayModeCombo;
    QPushButton *m_displayModeGetBtn;
    QPushButton *m_displayModeSetBtn;
    QLabel *m_displayModeStatus;

    // Boot password
    QGroupBox *m_bootPwdGroup;
    QLineEdit *m_bootPwdEdit;
    QLineEdit *m_bootPwdConfirmEdit;
    QPushButton *m_bootPwdSetBtn;
    QLabel *m_bootPwdStatus;

    // Application settings
    QCheckBox *m_autoStartCheck;
};

#endif // DEVICEPANEL_H
