#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWebEngineView>
#include <QWebChannel>
#include <memory>

class WebBridge;
class FTPManager;
class LocalFileManager;
class ConfigManager;
class TransferQueue;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    void setupUI();
    void setupWebEngine();
    void setupBridge();
    void loadFrontend();

private:
    QWebEngineView *m_webView;
    QWebChannel *m_webChannel;
    std::unique_ptr<WebBridge> m_bridge;
    std::unique_ptr<FTPManager> m_ftpManagerLeft;
    std::unique_ptr<FTPManager> m_ftpManagerRight;
    std::unique_ptr<LocalFileManager> m_localFileManager;
    std::unique_ptr<ConfigManager> m_configManager;
    std::unique_ptr<TransferQueue> m_transferQueue;
};

#endif // MAINWINDOW_H
