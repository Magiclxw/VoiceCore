#include "mainwindow.h"
#include "src/core/envconfig.h"
#include "src/widgets/loadingwindow.h"

#include <QApplication>
#include <QSharedMemory>
#include <QMessageBox>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Prevent multiple instances
    QSharedMemory sharedMem("VoiceCore_SingleInstance");
    if (!sharedMem.create(1)) {
        // Another instance is already running
        QMessageBox::warning(nullptr,
            QStringLiteral("VoiceCore"),
            QStringLiteral("程序已在运行中，不能同时启动多个实例。"));
        return 0;
    }

    // Load environment config before any UI is built.
    // Looks for env_config.json next to the executable (same dir).
    // Falls back to built-in defaults if the file is missing.
    EnvConfig::load();

    MainWindow w;
    LoadingWindow loading;

    QObject::connect(&w, &MainWindow::startupProgress,
                     &loading, &LoadingWindow::setProgress);
    QObject::connect(&w, &MainWindow::startupFinished,
                     &loading, [&w, &loading](bool) {
                         loading.close();
                         w.show();
                         w.raise();
                         w.activateWindow();
                     });

    loading.show();
    int ret = QCoreApplication::exec();

    // Clean up shared memory on exit
    sharedMem.detach();

    return ret;
}
