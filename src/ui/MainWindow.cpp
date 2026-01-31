#include "MainWindow.h"
#include "WebBridge.h"
#include "FTPManager.h"
#include "LocalFileManager.h"
#include "ConfigManager.h"
#include "TransferQueue.h"

#include <QVBoxLayout>
#include <QWebEngineSettings>
#include <QDir>
#include <QStandardPaths>
#include <QScreen>
#include <QGuiApplication>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_webView(new QWebEngineView(this))
    , m_webChannel(new QWebChannel(this))
{
    setupUI();
    setupWebEngine();
    setupBridge();
    loadFrontend();
}

MainWindow::~MainWindow() = default;

void MainWindow::setupUI()
{
    // 设置窗口属性
    setWindowTitle("FTP Manager");
    setMinimumSize(800, 600);
    resize(1100, 700);

    // 窗口居中显示
    if (QScreen *screen = QGuiApplication::primaryScreen()) {
        QRect screenGeometry = screen->availableGeometry();
        int x = (screenGeometry.width() - width()) / 2 + screenGeometry.x();
        int y = (screenGeometry.height() - height()) / 2 + screenGeometry.y();
        move(x, y);
    }

    // 设置中央部件
    setCentralWidget(m_webView);

    // Mac 风格: 无边框 + 圆角 (可选)
#ifdef Q_OS_MAC
    setUnifiedTitleAndToolBarOnMac(true);
#endif
}

void MainWindow::setupWebEngine()
{
    // 配置 WebEngine 设置
    QWebEngineSettings *settings = m_webView->settings();
    settings->setAttribute(QWebEngineSettings::JavascriptEnabled, true);
    settings->setAttribute(QWebEngineSettings::LocalStorageEnabled, true);
    settings->setAttribute(QWebEngineSettings::LocalContentCanAccessRemoteUrls, true);
    settings->setAttribute(QWebEngineSettings::LocalContentCanAccessFileUrls, true);

    // 设置 WebChannel
    m_webView->page()->setWebChannel(m_webChannel);
}

void MainWindow::setupBridge()
{
    // 初始化管理器
    m_configManager = std::make_unique<ConfigManager>();
    m_ftpManagerLeft = std::make_unique<FTPManager>("left");
    m_ftpManagerRight = std::make_unique<FTPManager>("right");
    m_localFileManager = std::make_unique<LocalFileManager>();
    m_transferQueue = std::make_unique<TransferQueue>();

    // 设置 FTP 管理器引用到传输队列
    m_transferQueue->setFtpManagers(m_ftpManagerLeft.get(), m_ftpManagerRight.get());

    // 创建桥接对象
    m_bridge = std::make_unique<WebBridge>(
        m_ftpManagerLeft.get(),
        m_ftpManagerRight.get(),
        m_localFileManager.get(),
        m_configManager.get(),
        m_transferQueue.get()
    );

    // 注册到 WebChannel
    m_webChannel->registerObject("bridge", m_bridge.get());
}

void MainWindow::loadFrontend()
{
    // 加载前端页面
    // 优先从 qrc 资源加载，如需使用 Vite 开发服务器，设置环境变量 VITE_DEV=1

    QString viteDevEnv = qEnvironmentVariable("VITE_DEV");
    if (viteDevEnv == "1") {
        // 从 Vite 开发服务器加载（热重载开发）
        m_webView->setUrl(QUrl("http://localhost:5173"));
    } else {
        // 从资源文件加载
        m_webView->setUrl(QUrl("qrc:/frontend/index.html"));
    }
}
