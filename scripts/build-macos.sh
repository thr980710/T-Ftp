#!/bin/bash
# macOS 构建和打包脚本
# 使用方法: ./scripts/build-macos.sh

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_DIR="$PROJECT_DIR/build-macos"

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

echo -e "${GREEN}=== FTP Manager macOS 构建脚本 ===${NC}"

# 检查是否在 macOS 上运行
if [[ "$(uname)" != "Darwin" ]]; then
    echo -e "${RED}错误: 此脚本只能在 macOS 上运行${NC}"
    exit 1
fi

# 检查 Qt 安装
QT_PATH=""
if [[ -d "$HOME/Qt/6.7.2/macos" ]]; then
    QT_PATH="$HOME/Qt/6.7.2/macos"
elif [[ -d "/opt/homebrew/opt/qt@6" ]]; then
    QT_PATH="/opt/homebrew/opt/qt@6"
elif [[ -d "/usr/local/opt/qt@6" ]]; then
    QT_PATH="/usr/local/opt/qt@6"
else
    echo -e "${YELLOW}警告: 未找到 Qt6，请安装 Qt6${NC}"
    echo "可以通过以下方式安装:"
    echo "  1. Qt 官方安装器: https://www.qt.io/download"
    echo "  2. Homebrew: brew install qt@6"
    exit 1
fi

echo -e "${GREEN}找到 Qt: $QT_PATH${NC}"

# 检查依赖
echo -e "${YELLOW}检查依赖...${NC}"

if ! command -v cmake &> /dev/null; then
    echo -e "${RED}错误: 未找到 cmake，请安装: brew install cmake${NC}"
    exit 1
fi

if ! command -v npm &> /dev/null; then
    echo -e "${RED}错误: 未找到 npm，请安装 Node.js${NC}"
    exit 1
fi

# 安装 vcpkg 依赖 (如果使用 vcpkg)
if [[ -f "$HOME/vcpkg/vcpkg" ]]; then
    echo -e "${YELLOW}安装 vcpkg 依赖...${NC}"
    "$HOME/vcpkg/vcpkg" install curl openssl --triplet=arm64-osx
fi

# 构建前端
echo -e "${YELLOW}构建前端...${NC}"
cd "$PROJECT_DIR/frontend"
npm install
npm run build

# 配置 CMake
echo -e "${YELLOW}配置 CMake...${NC}"
cd "$PROJECT_DIR"
cmake -B "$BUILD_DIR" \
    -G "Xcode" \
    -DCMAKE_PREFIX_PATH="$QT_PATH" \
    -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
    -DCMAKE_BUILD_TYPE=Release

# 构建
echo -e "${YELLOW}构建应用...${NC}"
cmake --build "$BUILD_DIR" --config Release

# 部署 Qt 依赖
echo -e "${YELLOW}部署 Qt 依赖...${NC}"
APP_BUNDLE="$BUILD_DIR/Release/FTPManager.app"

if [[ -f "$QT_PATH/bin/macdeployqt" ]]; then
    "$QT_PATH/bin/macdeployqt" "$APP_BUNDLE" -dmg
elif command -v macdeployqt &> /dev/null; then
    macdeployqt "$APP_BUNDLE" -dmg
else
    echo -e "${YELLOW}警告: 未找到 macdeployqt，跳过依赖部署${NC}"
fi

# 创建 DMG
echo -e "${YELLOW}创建 DMG 安装包...${NC}"
cd "$BUILD_DIR"
cpack -G DragNDrop -C Release

echo -e "${GREEN}=== 构建完成 ===${NC}"
echo -e "应用位置: $APP_BUNDLE"
echo -e "DMG 位置: $BUILD_DIR/*.dmg"
