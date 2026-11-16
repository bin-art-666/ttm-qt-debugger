# 第一阶段验证记录

日期：2026-11-16（Asia/Shanghai）。项目根目录 D:\Develop\TTM。

## 已通过

- WSL sweet / Qt 5.15.13 完成 Linux x86_64 界面构建。
- QtTest：6 个测试函数加初始化、清理，共 8 项通过、0 失败。覆盖分包粘包、CRLF、超长消息重新同步、非法命令、HEX 校验、硬件文件夹替身和非板端保护。替身测试不代表实际硬件现象。
- Linux PTY：控制台模式、串口设备模式均完成 PING、查询、分包粘包、超长消息恢复和协议退出；SIGTERM 正常退出测试通过。三个场景都检查退出后 termios 完整恢复。记录 evidence/pty-tests.log。
- ARM Qt 5.12.9 / GCC 5.5 构建成功，补建主机 Qt Bootstrap 和 moc。输出 bin/ttm_arm，ARM 32-bit EABI5，板端 ldd 全部找到依赖。
- 真实 COM3 / 115200 / 8N1 上传，板端 SHA256 与本地一致。
- 首次实测回复：PING → OK PONG；LED SET 1 / 0 → OK LED 1 / 0；BEEP PULSE 150 → OK BEEP PULSE 150；收到 @EVT BEEP 0；随后 STATUS GET → OK LED 0 BEEP 0。退出后 LED trigger 为 heartbeat，蜂鸣器节点为 0，Linux root shell 恢复。
- 最终 ARM 可执行文件 SHA256：d948542300d45b43b5c2fcb4679b6b433de78265791288eda365f74ae266b9e3。初次硬件测试使用此前构建；后续修改为退出清理及界面退出入口，硬件适配逻辑不变。
- 最终版本已在开发板真实 linuxfb 1024×600 运行，中文正常；Qt 界面运行时回复 @RSP ui1 OK PONG，定时正常退出并恢复终端。原始日志 evidence/arm-ui-session.log，真实程序窗口截图 evidence/arm-ui.png。
- evidence/linux-ui.png 是 WSL offscreen 界面检查截图，不是 Windows 版截图。

## 待完成

- Windows Qt SDK 当前未安装，因此 Windows 原生编译、启动和串口按钮交互尚未验收。
- GPIO 按键监听代码已实现，当前节点为 /dev/input/event2，尚未现场按键验证。
- ARM 触摸点击及回传尚未现场验证。
- LED 实体亮灭和蜂鸣器实际声音尚未由用户确认；节点读回与协议回复不能替代这一确认。
- 网络 TCP/UDP 尚未实现，页面明确标注待实现。
- 长时间运行、物理拔线和异常断电恢复尚未验证。正常退出恢复设备状态；SIGKILL/断电不保证恢复。

Windows 安装、目录及操作入口见 SETUP.md。板端程序已退出，目前串口恢复 shell，不保持后台控制服务。

## Windows 安装与联调追加记录

- Qt 5.15.2 MinGW 64-bit、GCC 8.1.0、GDB 8.1 和 Designer 已安装到 D:\APP\Qt。
- Windows x64 Release 构建成功，输出 bin/windows/ttm.exe，平台插件及运行库已放在同目录下。
- 独立运行验证：临时 PATH 仅保留 Windows 系统目录，程序启动并保存 evidence/windows-ui.png，退出码 0。
- QtTest 通过实际点击 Windows 界面的“打开串口”“连接探测”“查询状态”和 HEX 发送完成 COM3 与真实 ARM 服务的往返。一个集成场景加初始化/清理共 3 项通过、0 失败。
- 收到 @RSP 1 OK PONG、@RSP 2 OK LED 及 @RSP hex1 OK PONG；截图 evidence/windows-serial-ui.png，应用日志 evidence/windows-gui-serial.log，测试日志 evidence/windows-qt-tests.log。
- 测试结束关闭 Windows 串口，并用 SESSION CLOSE 退出 ARM 服务；root shell 恢复。记录 evidence/windows-board-session.log。
- 此次 Windows 集成测试只进行查询和探测，没有重复切换硬件。实体按键/触摸事件仍待现场验收，网络功能仍待实现。
- start-ttm.cmd 与 tools/start-ttm.ps1 提供交互启动入口，尚未单独执行这一完整启动/关闭包装流程；其部署、运行、退出步骤已有分项测试。

## 2026-11-16 串口工具完善与触摸联调

以 STAGE2.md 为本阶段最新说明。Windows QtTest 两个场景加初始化/清理共 4 项通过、0 失败；已验证自动握手、硬件状态面板、HEX 收发、定时发送与停止、非法 HEX、中文路径保存、计数清零、清空和断开停发。启动器默认运行 ARM 触摸界面，并自动打开 PC 串口。

用户已现场确认 LED 和蜂鸣器；实体按键截图包含三组 KEY 114 DOWN/UP，这三项不再属于待现场确认事项。当前 ARM 界面触摸控制及 TOUCH/STATE 回传正在进行现场验证，未收到本轮触摸操作时不标记通过。网络仍待实现。

## 最终现场确认

用户已确认 ARM 触摸、灯光、声音及 PC 状态更新正常；独立日志捕获 LED 开/关 TOUCH 与 STATE。第1、2部分完成，具体证据边界见 现场验收.md。两个界面保持运行，未关闭用户会话。

## 网络阶段完成

TCP客户端、TCP服务端、UDP已实现。真实网线TCP/UDP控制LED和蜂鸣器通过，服务端本机通过，串口回归通过；详见NETWORK.md。网络按键/触摸待现场确认。

用户最终确认 TCP 下按键与触摸状态均更新，网络双向交互通过。UDP 的硬件控制已测，UDP 事件现场测试未单独进行。

## UDP 最终确认

用户确认 UDP 的按键、触摸和蜂鸣器状态都正常。串口、TCP、UDP 三条路径现场功能已确认。提交包与解压运行检查见 PACKAGE.md。
