# 技术架构说明

## 整体架构

```
┌─────────────────────────────────────────────────────────┐
│                    用户界面层 (Vue 3)                    │
│  ┌─────────┐ ┌─────────┐ ┌─────────┐ ┌─────────────┐   │
│  │FilePanel│ │ Dialog  │ │Transfer │ │  Settings   │   │
│  └─────────┘ └─────────┘ └─────────┘ └─────────────┘   │
├─────────────────────────────────────────────────────────┤
│                  状态管理层 (Pinia)                      │
│  ┌─────────────┐        ┌─────────────────┐            │
│  │  ftpStore   │        │  transferStore  │            │
│  └─────────────┘        └─────────────────┘            │
├─────────────────────────────────────────────────────────┤
│              通信桥接层 (QWebChannel)                    │
│  ┌─────────────────────────────────────────────────┐   │
│  │                   WebBridge                      │   │
│  └─────────────────────────────────────────────────┘   │
├─────────────────────────────────────────────────────────┤
│                   后端核心层 (C++ / Qt 6)                │
│  ┌───────────┐ ┌───────────┐ ┌───────────────────┐    │
│  │FTPManager │ │LocalFile  │ │  TransferQueue    │    │
│  │           │ │Manager    │ │                   │    │
│  └───────────┘ └───────────┘ └───────────────────┘    │
└─────────────────────────────────────────────────────────┘
```

## 技术栈

| 层级 | 技术 | 版本 | 用途 |
|------|------|------|------|
| 前端框架 | Vue 3 | 3.x | 响应式 UI |
| 状态管理 | Pinia | 2.x | 全局状态 |
| 类型系统 | TypeScript | 5.x | 类型安全 |
| 样式 | SCSS | - | 组件样式 |
| 构建工具 | Vite | 6.x | 前端构建 |
| 后端框架 | Qt | 6.x | 桌面应用 |
| 渲染引擎 | QWebEngine | 6.x | 内嵌 Chromium |
| 构建系统 | CMake | 3.20+ | 跨平台构建 |

## 核心模块

### 1. MainWindow (主窗口)

```cpp
// src/MainWindow.h
class MainWindow : public QMainWindow {
    QWebEngineView* webView;      // 内嵌浏览器
    WebBridge* bridge;            // JS 桥接
    FTPManager* ftpManager;       // FTP 管理
    TransferQueue* transferQueue; // 传输队列
};
```

### 2. WebBridge (前后端桥接)

```cpp
// 暴露给 JavaScript 的接口
Q_INVOKABLE bool connect(QString panel, QVariantMap config);
Q_INVOKABLE bool disconnect(QString panel);
Q_INVOKABLE QVariantList listFiles(QString panel, QString path);
Q_INVOKABLE bool uploadFile(QString panel, QString local, QString remote);
Q_INVOKABLE bool downloadFile(QString panel, QString remote, QString local);
```

### 3. FTPManager (FTP 连接管理)

- 管理左右两个 FTP 连接
- 支持 FTP/FTPS/SFTP 协议
- 处理连接、断开、重连

### 4. TransferQueue (传输队列)

- 任务队列管理
- 并发控制
- 进度回调
- 断点续传
