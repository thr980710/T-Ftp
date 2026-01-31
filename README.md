# FTP Manager

<p align="center">
  <img src="screenshots/main.png" alt="FTP Manager" width="800">
</p>

<p align="center">
  <strong>现代化跨平台 FTP 文件管理器</strong><br>
  三栏布局 | 双服务器连接 | Mac 风格 UI
</p>

<p align="center">
  <a href="#特性">特性</a> •
  <a href="#截图">截图</a> •
  <a href="#快速开始">快速开始</a> •
  <a href="#贡献">贡献</a>
</p>

---

## 特性

- **三栏布局**: 左 FTP | 本地 | 右 FTP，同时管理两个服务器
- **多协议支持**: FTP / FTPS / SFTP
- **拖拽传输**: 直观的文件拖放操作
- **传输队列**: 暂停/恢复/取消，实时进度显示
- **主题切换**: 亮色/暗色模式
- **多语言**: 中文/英文界面
- **服务器管理**: 保存常用服务器配置

## 截图

### 主界面

<p align="center">
  <img src="screenshots/main.png" alt="主界面" width="800">
</p>

三栏布局设计，左右两侧可连接不同的 FTP 服务器，中间显示本地文件。

### 设置面板

<p align="center">
  <img src="screenshots/settings.png" alt="设置" width="600">
</p>

支持主题切换、语言选择、文件显示选项等配置。

### 连接对话框

<p align="center">
  <img src="screenshots/connect.png" alt="连接" width="600">
</p>

快速选择已保存的服务器，或输入新的连接信息。

## 技术栈

| 组件 | 技术 |
|------|------|
| 后端 | C++17 + Qt 6 |
| 前端 | Vue 3 + TypeScript |
| 状态管理 | Pinia |
| 桥接 | QWebChannel |
| 构建 | CMake + Vite |

## 快速开始

### 环境要求

- Qt 6.5+
- Node.js 18+
- CMake 3.20+

### 构建步骤

```bash
# 1. 克隆项目
git clone https://github.com/your-username/T-Ftp.git
cd T-Ftp

# 2. 构建前端
cd frontend && npm install && npm run build && cd ..

# 3. 构建后端
cmake --preset windows-release
cmake --build build --config Release

# 4. 运行
./build/Release/FTPManager.exe
```

## 文档

- [项目介绍](docs/PROJECT.md)
- [技术架构](docs/ARCHITECTURE.md)
- [开发指南](docs/DEVELOPMENT.md)
- [详细文档](docs/README.md)

## 贡献

### 寻求帮助

这是一个开源项目，目前处于早期开发阶段。**诚邀有兴趣的开发者参与完善！**

### 待完善功能

| 功能 | 优先级 | 说明 |
|------|--------|------|
| 断点续传 | 高 | 大文件传输中断后恢复 |
| 文件搜索 | 高 | 远程/本地文件搜索 |
| 批量重命名 | 中 | 正则表达式批量重命名 |
| 文件比较 | 中 | 目录同步比较 |
| 书签功能 | 低 | 常用目录快速访问 |
| macOS 适配 | 中 | macOS 平台测试和优化 |
| Linux 适配 | 中 | Linux 平台测试和优化 |

### 如何贡献

1. Fork 本仓库
2. 创建功能分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add AmazingFeature'`)
4. 推送分支 (`git push origin feature/AmazingFeature`)
5. 提交 Pull Request

### 联系方式

如有问题或建议，欢迎提交 [Issue](https://github.com/your-username/T-Ftp/issues)。

## 许可证

本项目采用 [MIT License](LICENSE) 开源协议。

---

<p align="center">
  如果这个项目对你有帮助，请给一个 ⭐ Star！
</p>
