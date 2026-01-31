# FTP Manager

跨平台 FTP 文件管理器，支持同时连接两个 FTP 服务器，实现三栏布局（左 FTP | 本地 | 右 FTP），采用现代化 Mac 风格 UI。

## 功能特性

### FTP 操作
- 支持 FTP / FTPS / SFTP 协议
- 浏览远程目录
- 上传/下载文件和文件夹
- 删除、重命名、新建文件夹
- 断点续传支持

### 本地文件管理
- 浏览本地文件系统
- 文件复制、移动、删除
- 双击打开文件

### 传输管理
- 传输队列管理
- 实时进度显示
- 暂停/恢复/取消传输
- 并发传输控制

### 服务器管理
- 保存服务器配置
- 快速连接历史
- 密码加密存储

### 用户交互
- 拖拽上传/下载
- 右键菜单
- 键盘快捷键
- 暗色/亮色主题切换

## 技术架构

| 层级 | 技术 | 说明 |
|------|------|------|
| 后端核心 | C++ 17 + Qt 6.x | 跨平台桌面框架 |
| 前端 UI | Vue 3 + TypeScript | 现代化响应式 UI |
| 前后端集成 | QWebEngineView + QWebChannel | Qt 内嵌 Chromium |
| FTP 连接 | libcurl | 支持 FTP/FTPS/SFTP |
| 构建系统 | CMake | 跨平台构建 |
| 打包工具 | Qt Installer Framework | 跨平台安装包 |

## 项目结构

```
ftp-manager/
├── CMakeLists.txt                 # 主构建配置
├── src/
│   ├── main.cpp                   # 应用入口
│   ├── core/
│   │   ├── FTPManager.h/cpp       # FTP 连接管理
│   │   ├── LocalFileManager.h/cpp # 本地文件操作
│   │   ├── ConfigManager.h/cpp    # 配置管理
│   │   └── TransferQueue.h/cpp    # 传输队列管理
│   ├── bridge/
│   │   ├── WebBridge.h/cpp        # QWebChannel 桥接
│   │   └── FileOperation.h/cpp    # 文件操作接口
│   └── ui/
│       └── MainWindow.h/cpp       # 主窗口
├── frontend/
│   ├── package.json
│   ├── vite.config.ts
│   └── src/
│       ├── main.ts
│       ├── App.vue
│       ├── components/            # Vue 组件
│       ├── stores/                # Pinia 状态管理
│       └── styles/                # 样式文件
├── installer/                     # Qt Installer Framework 配置
├── design/                        # Pencil UI 设计文件
└── docs/                          # 文档
```

## 环境要求

### 开发环境
- Qt 6.5+ (包含 WebEngine 模块)
- CMake 3.20+
- Node.js 18+
- libcurl
- OpenSSL

### 支持平台
- Windows 10/11
- macOS 11+
- Linux (Ubuntu 20.04+, Fedora 35+)

## 构建步骤

### 1. 安装依赖

**Windows (vcpkg):**
```bash
vcpkg install curl openssl
```

**macOS (Homebrew):**
```bash
brew install curl openssl qt@6
```

**Linux (apt):**
```bash
sudo apt install libcurl4-openssl-dev libssl-dev qt6-webengine-dev
```

### 2. 构建前端

```bash
cd frontend
npm install
npm run build
```

### 3. 构建后端

```bash
mkdir build && cd build
cmake .. -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x
cmake --build . --config Release
```

### 4. 打包安装程序

**Windows:**
```bash
# 使用 Qt Installer Framework
binarycreator -c installer/config/config.xml -p installer/packages FTPManager-Setup.exe
```

**macOS:**
```bash
# 创建 DMG
macdeployqt FTPManager.app -dmg
```

**Linux:**
```bash
# 创建 AppImage
linuxdeployqt FTPManager -appimage
```

## 开发模式

### 启动前端开发服务器
```bash
cd frontend
npm run dev
```

### 启动后端 (Debug 模式)
```bash
cd build
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build .
./FTPManager
```

## 配置文件

配置文件存储在用户目录下：
- Windows: `%APPDATA%/FTPManager/config.json`
- macOS: `~/Library/Application Support/FTPManager/config.json`
- Linux: `~/.config/FTPManager/config.json`

### 配置示例

```json
{
  "servers": [
    {
      "id": "uuid",
      "name": "My Server",
      "host": "ftp.example.com",
      "port": 21,
      "username": "user",
      "password": "encrypted",
      "protocol": "ftp"
    }
  ],
  "settings": {
    "theme": "light",
    "language": "zh-CN",
    "showHiddenFiles": false,
    "confirmDelete": true,
    "maxConcurrentTransfers": 3
  }
}
```

## 快捷键

| 快捷键 | 功能 |
|--------|------|
| `Ctrl+N` | 新建文件夹 |
| `Ctrl+R` | 刷新 |
| `Delete` | 删除选中项 |
| `F2` | 重命名 |
| `Ctrl+A` | 全选 |
| `Ctrl+C` | 复制 |
| `Ctrl+V` | 粘贴 |
| `Enter` | 打开/进入 |
| `Backspace` | 返回上级目录 |

## 许可证

MIT License

## 贡献

欢迎提交 Issue 和 Pull Request！

## 更新日志

### v1.0.0 (2024-01-01)
- 初始版本发布
- 支持 FTP/FTPS/SFTP 协议
- 三栏布局文件管理
- 传输队列管理
- 服务器配置保存
- 跨平台支持 (Windows/macOS/Linux)
