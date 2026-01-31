function Component()
{
    // 构造函数
}

Component.prototype.createOperations = function()
{
    // 调用默认实现
    component.createOperations();

    if (systemInfo.productType === "windows") {
        // Windows: 创建开始菜单快捷方式
        component.addOperation("CreateShortcut",
            "@TargetDir@/FTPManager.exe",
            "@StartMenuDir@/FTP Manager.lnk",
            "workingDirectory=@TargetDir@",
            "iconPath=@TargetDir@/FTPManager.exe",
            "iconId=0",
            "description=FTP 文件管理器");

        // 创建桌面快捷方式
        component.addOperation("CreateShortcut",
            "@TargetDir@/FTPManager.exe",
            "@DesktopDir@/FTP Manager.lnk",
            "workingDirectory=@TargetDir@",
            "iconPath=@TargetDir@/FTPManager.exe",
            "iconId=0",
            "description=FTP 文件管理器");

        // 注册文件关联 (可选)
        // component.addOperation("RegisterFileType",
        //     "ftp",
        //     "@TargetDir@/FTPManager.exe '%1'",
        //     "FTP Connection File",
        //     "text/plain",
        //     "@TargetDir@/FTPManager.exe,0");
    }

    if (systemInfo.productType === "osx") {
        // macOS: 创建应用程序链接
        component.addOperation("CreateLink",
            "/Applications/FTP Manager.app",
            "@TargetDir@/FTPManager.app");
    }

    if (systemInfo.kernelType === "linux") {
        // Linux: 创建桌面文件
        component.addOperation("CreateDesktopEntry",
            "@HomeDir@/.local/share/applications/ftpmanager.desktop",
            "Type=Application\n" +
            "Name=FTP Manager\n" +
            "Comment=跨平台 FTP 文件管理器\n" +
            "Exec=@TargetDir@/FTPManager\n" +
            "Icon=@TargetDir@/icons/ftpmanager.png\n" +
            "Terminal=false\n" +
            "Categories=Network;FileTransfer;\n");
    }
}
