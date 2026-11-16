# 开发环境

项目：D:\Develop\TTM；Windows Qt 根目录：D:\APP\Qt。

## 已有组件

- VS Code：D:\APP\Microsoft VS Code，C/C++、WSL 扩展已装。
- WSL sweet：Qt 5.15.13、qmake、make、GCC。
- ARM：/home/little/lab7-sdk，Qt 5.12.9，Linaro GCC 5.5，板端库副本。
- 开发板：I.MX6ULL ALPHA，Linux 4.1.15，Qt 5.12.9，1024×600。

## Windows 已安装（2026-11-16）

已通过独立 aqtinstall 环境从 Qt 发布仓库安装到 D:\APP\Qt：Qt 5.15.2 win64_mingw81，qtbase、qtserialport、qttools、qtsvg，以及 MinGW 8.1.0 64-bit 和 GDB 8.1。Designer 已安装。没有更改全局 PATH 或现有 Conda 环境。

已确认存在的文件：

- D:\APP\Qt\5.15.2\mingw81_64\bin\qmake.exe
- D:\APP\Qt\5.15.2\mingw81_64\bin\windeployqt.exe
- D:\APP\Qt\Tools\mingw810_64\bin\mingw32-make.exe
- D:\APP\Qt\Tools\mingw810_64\bin\gdb.exe

不要使用现有 C:\msys64 的 GCC 链接此 MinGW 8.1 Qt 套件。Windows 构建脚本只临时修改自身进程 PATH。

## 构建

Windows：`powershell -File tools/build-windows.ps1`，或 VS Code Ctrl+Shift+B。

WSL 测试：`wsl -d sweet -- bash /mnt/d/Develop/TTM/tools/build-linux.sh`。

ARM：`wsl -d sweet -- bash /mnt/d/Develop/TTM/tools/build-arm.sh`。

ARM 现阶段不需要安装新组件。Windows 使用 Qt SerialPort；Linux 使用 termios + QSocketNotifier 串口适配，以复用现有 SDK 并支持当前登录终端接管，不依赖缺失的 SerialPort 开发头和模块元数据。

## 串口注意

COM3 已读取到本板 root shell；不要让多个工具同时打开端口。板端程序只能以前台方式接管控制台，不能在仍有 shell 读取同一终端时另开串口接收进程。退出用 SESSION CLOSE，退出后应恢复登录终端模式。第一次现场使用由部署脚本完成启动与收尾，暂不设置开机启动。

蜂鸣器当前使用 /sys/class/leds/beep，不是历史临时设备树下的 /dev/beep。GPIO 按键当前为 /dev/input/event2；启动前需重新核实。程序不独占按键输入。不要用电源键做 GPIO 按键测试。

## 本次补齐与安装入口

已从现有 Qt 5.12.9 源码构建 Qt Bootstrap 和 moc，使包含 Q_OBJECT 的 ARM 工程可以正常编译。没有替换板端 Qt。

Windows 安装器官方下载：https://download.qt.io/official_releases/online_installers/qt-online-installer-windows-x64-online.exe

若组件列表未显示 Qt 5.15.2，请检查归档版本筛选。以安装后 qmake、MinGW 路径和 SerialPort 开发文件实际存在为准。

串口部署并验证：`powershell -File tools/deploy-serial.ps1 -Verify`。
只部署后启动服务供 PC 客户端连接：`powershell -File tools/deploy-serial.ps1 -StartService`。
运行后者前关闭其他占用 COM3 的程序；服务会保持运行，直到收到 SESSION CLOSE。
板端界面验证脚本：`powershell -File tools/verify-arm-ui.ps1`，会短暂显示并关闭界面，取回截图。

## Windows 启动与联调

VS Code 打开 D:\Develop\TTM，Ctrl+Shift+B 构建。双击项目根目录 start-ttm.cmd 会通过 COM3 部署并启动板端服务，然后打开 Windows Qt 程序。程序中选择 COM3 / 115200 / 8N1，点击“打开串口”，再使用控制按钮。关闭 Qt 窗口后启动脚本尝试退出板端服务并恢复终端。初始状态需是开发板 root shell，且 COM3 未被其他工具占用。

不连接开发板只看界面：直接运行 bin\windows\ttm.exe。

Windows 真机串口 UI 测试：`powershell -File tools/verify-windows-serial.ps1`。

Qt 5.15.2 的 windeployqt 在此环境将 MinGW Release 插件误判为 Debug。构建脚本改为显式复制本应用所需的四个 Qt DLL、三个 MinGW DLL 和 qwindows.dll，已用仅含 Windows 系统目录的 PATH 验证独立启动成功。未来增加模块时必须同步补齐运行库依赖。

安装目录内 installer-env 是安装辅助 Python 环境，应用运行不依赖它。最初安装时 qmake 路径修复出现临时访问错误，之后已单独重跑 SDK Updater，qmake 查询及实际编译均通过。

## 第二阶段当前操作（优先于前面的历史启动说明）

start-ttm.cmd 现默认同时启动 ARM 触摸界面与 PC 界面，并自动打开 COM3、完成 PING/STATUS。无需再次点“打开串口”。-Headless 保留仅服务模式。完整功能说明与最新验收结果见 STAGE2.md。

当前运行的两端版本自动保存会话日志，并每2秒更新一次启动参数指定的窗口截图，供现场验收取证；只运行 ttm.exe 而不带 --snapshot 时不会周期截图。截图来自应用窗口，不是实体板照片。

## 当前启动行为（第二阶段更新）

start-ttm.cmd 已改为同时启动 ARM 触摸界面与 PC 界面，并自动连接 COM3、PING 探测及状态查询；不需要再次手动打开串口。两端显示 LED/蜂鸣器/按键状态和触摸事件。仅运行 bin/windows/ttm.exe 时仍需手动打开串口，且板端程序必须事先启动。

启动器会保存 evidence/live-pc-session.log 和 live-pc-ui.png；ARM 侧保存 /home/root/ttm/evidence/arm-touch-session.log 和 arm-touch-ui.png。截图在会话期间约两秒更新一次，关闭时再保存一次。普通启动也会在程序目录 logs 下保存会话日志。

若不需要板端图形界面，运行 powershell -File tools/start-ttm.ps1 -Headless。不要同时运行多个启动器。
