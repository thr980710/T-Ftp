cmake_minimum_required(VERSION 3.20)
project(FTPManager VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 查找 Qt6 组件
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    WebEngineWidgets
    WebChannel
    Network
    Concurrent
)

# 查找 libcurl
find_package(CURL REQUIRED)

# 查找 OpenSSL (用于密码加密)
find_package(OpenSSL REQUIRED)

# 源文件
set(SOURCES
    src/main.cpp
    src/ui/MainWindow.cpp
    src/core/FTPManager.cpp
    src/core/LocalFileManager.cpp
    src/core/ConfigManager.cpp
    src/core/TransferQueue.cpp
    src/bridge/WebBridge.cpp
    src/bridge/FileOperation.cpp
)

# 头文件
set(HEADERS
    src/ui/MainWindow.h
    src/core/FTPManager.h
    src/core/LocalFileManager.h
    src/core/ConfigManager.h
    src/core/TransferQueue.h
    src/bridge/WebBridge.h
    src/bridge/FileOperation.h
)

# 资源文件
set(RESOURCES
    resources/resources.qrc
)

# 创建可执行文件
if(WIN32)
    add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${HEADERS} ${RESOURCES} ${CMAKE_CURRENT_SOURCE_DIR}/resources/app.rc)
elseif(APPLE)
    add_executable(${PROJECT_NAME} MACOSX_BUNDLE ${SOURCES} ${HEADERS} ${RESOURCES})
    set_target_properties(${PROJECT_NAME} PROPERTIES
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.ftpmanager.app"
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
        MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/resources/macos/Info.plist
    )
else()
    add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${RESOURCES})
endif()

# 链接库
target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::WebEngineWidgets
    Qt6::WebChannel
    Qt6::Network
    Qt6::Concurrent
    CURL::libcurl
    OpenSSL::SSL
    OpenSSL::Crypto
)

# 包含目录
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/bridge
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
)

# 前端构建 (Vue 3)
find_program(NPM_EXECUTABLE npm)
if(NPM_EXECUTABLE)
    add_custom_target(frontend
        COMMAND ${NPM_EXECUTABLE} install
        COMMAND ${NPM_EXECUTABLE} run build
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/frontend
        COMMENT "Building Vue 3 frontend..."
    )
    add_dependencies(${PROJECT_NAME} frontend)
endif()

# 安装规则
install(TARGETS ${PROJECT_NAME}
    BUNDLE DESTINATION .
    RUNTIME DESTINATION .
)

# Windows: 安装运行时依赖
if(WIN32)
    # 安装 Qt 依赖 (使用 windeployqt 部署后的文件)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/
        DESTINATION .
        FILES_MATCHING
        PATTERN "*.dll"
        PATTERN "*.exe"
        PATTERN "*.qm"
        PATTERN "*.pak"
        PATTERN "*.bin"
        PATTERN "*.dat"
    )

    # 安装插件目录
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/generic DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/iconengines DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/imageformats DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/networkinformation DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/platforminputcontexts DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/platforms DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/position DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/qmltooling DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/styles DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/tls DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/vectorimageformats DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/qml DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/translations DESTINATION . OPTIONAL)
    install(DIRECTORY ${CMAKE_BINARY_DIR}/Release/resources DESTINATION . OPTIONAL)
endif()

# CPack 配置
set(CPACK_PACKAGE_NAME "FTPManager")
set(CPACK_PACKAGE_VENDOR "FTPManager")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Cross-platform FTP File Manager")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "FTPManager")

if(WIN32)
    set(CPACK_GENERATOR "NSIS")
    set(CPACK_NSIS_DISPLAY_NAME "FTP Manager")
    set(CPACK_NSIS_PACKAGE_NAME "FTPManager")
elseif(APPLE)
    set(CPACK_GENERATOR "DragNDrop")
    set(CPACK_DMG_VOLUME_NAME "FTPManager")
else()
    set(CPACK_GENERATOR "DEB;RPM;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "FTPManager Team")
endif()

include(CPack)
