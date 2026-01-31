# 开发注意事项

## 环境配置

### 必需依赖

| 依赖 | 版本 | 安装方式 |
|------|------|----------|
| Qt 6 | 6.5+ | 官网下载 |
| Node.js | 18+ | nodejs.org |
| CMake | 3.20+ | cmake.org |
| NSIS | 3.x | Windows 打包 |

### Windows 环境

```bash
# 设置 Qt 路径
set Qt6_DIR=C:\Qt\6.8.2\msvc2022_64

# 使用 CMake Presets
cmake --preset windows-release
cmake --build build --config Release
```

## 重要注意事项

### 1. GPU 加速配置

```cpp
// main.cpp - 启用 GPU 加速
qputenv("QT_OPENGL", "angle");
qputenv("QTWEBENGINE_CHROMIUM_FLAGS",
    "--enable-gpu-rasterization "
    "--enable-accelerated-2d-canvas "
    "--enable-zero-copy");
```

**警告**: 禁用 GPU 会导致 UI 卡顿，特别是拖拽操作。

### 2. 前端构建文件名

```typescript
// vite.config.ts - 使用固定文件名
output: {
    entryFileNames: 'assets/index.js',
    chunkFileNames: 'assets/[name].js',
    assetFileNames: 'assets/[name][extname]',
}
```

**原因**: Qt 资源文件 (resources.qrc) 需要固定文件名。

### 3. 资源文件同步

修改前端后必须更新 `resources/resources.qrc`:

```xml
<file>frontend/assets/index.js</file>
<file>frontend/assets/index.css</file>
<file>frontend/assets/vue.js</file>
```

### 4. 右键菜单禁用

```typescript
// App.vue - 禁用浏览器默认菜单
document.addEventListener('contextmenu', (e) => {
    e.preventDefault()
})
```

## 常见问题

| 问题 | 原因 | 解决方案 |
|------|------|----------|
| UI 卡顿 | GPU 被禁用 | 启用 GPU 加速 |
| 资源加载失败 | 文件名不匹配 | 检查 resources.qrc |
| 构建失败 | Qt 路径错误 | 设置 Qt6_DIR |

## 调试技巧

1. **查看日志**: `build/Release/log/ftpmanager.log`
2. **开发者工具**: 前端可用 Chrome DevTools
3. **Qt 调试**: 使用 Qt Creator 或 VS Code
