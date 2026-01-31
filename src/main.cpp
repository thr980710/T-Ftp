#include <QApplication>
#include <QWebEngineProfile>
#include <QQuickWindow>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QStandardPaths>
#include <QDir>
#include <QMutex>
#include "MainWindow.h"

// 全局日志文件
static QFile *g_logFile = nullptr;
static QMutex g_logMutex;

void customMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    QMutexLocker locker(&g_logMutex);

    if (!g_logFile || !g_logFile->isOpen()) {
        return;
    }

    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
    QString level;
    switch (type) {
        case QtDebugMsg:    level = "DEBUG"; break;
        case QtInfoMsg:     level = "INFO"; break;
        case QtWarningMsg:  level = "WARN"; break;
        case QtCriticalMsg: level = "ERROR"; break;
        case QtFatalMsg:    level = "FATAL"; break;
    }

    QString logLine = QString("[%1] [%2] %3\n").arg(timestamp, level, msg);

    QTextStream stream(g_logFile);
    stream << logLine;
    stream.flush();
}

int main(int argc, char *argv[])
{
    // 启用 GPU 加速以提升渲染性能
    // 使用 ANGLE 作为 OpenGL 后端，兼容性更好
    qputenv("QT_OPENGL", "angle");
    qputenv("QTWEBENGINE_CHROMIUM_FLAGS",
        "--enable-gpu-rasterization "
        "--enable-accelerated-2d-canvas "
        "--enable-zero-copy");

    // 高 DPI 设置必须在 QApplication 创建之前
    QApplication::setHighDpiScaleFactorRoundingPolicy(
        Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);

    QApplication app(argc, argv);

    // 设置应用信息
    app.setApplicationName("FTP Manager");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("FTPManager");
    app.setOrganizationDomain("ftpmanager.com");

    // 初始化日志文件
    QString logDir = QCoreApplication::applicationDirPath() + "/log";
    QDir().mkpath(logDir);
    QString logPath = logDir + "/ftpmanager.log";

    g_logFile = new QFile(logPath);
    if (g_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qInstallMessageHandler(customMessageHandler);
        qInfo() << "=== FTP Manager Started ===" << "Log file:" << logPath;
    }

    // 创建主窗口
    MainWindow mainWindow;
    mainWindow.show();

    int result = app.exec();

    // 清理日志文件
    if (g_logFile) {
        qInfo() << "=== FTP Manager Exited ===";
        g_logFile->close();
        delete g_logFile;
        g_logFile = nullptr;
    }

    return result;
}
