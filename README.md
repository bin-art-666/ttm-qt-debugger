# TTM · Qt 串口与设备调试助手

项目目录 D:\Develop\TTM。C++11 / Qt Widgets，共享源码，Windows PC 和 ARM Linux 两个版本。已实现串口、TCP 客户端、TCP 服务端与 UDP。

## 串口启动

接好串口线并给开发板供电，确保 COM3 没有被其他串口工具占用，然后双击根目录 start-ttm.cmd。

启动器会校验并上传 ARM 程序，在开发板屏幕打开 Qt 触摸界面，同时打开 PC 界面、自动连接 COM3 并探测设备。顶部出现“设备在线”后即可控制。无需再手动点击“打开串口”。

- PC 按钮控制 LED 和蜂鸣器，界面显示执行后的节点状态。
- ARM 屏幕上的按钮控制本地硬件，同时把 TOUCH 和 STATE 事件回传到 PC。
- 实体 KEY0 的按下、松开事件在两端显示，并统计按下次数。
- LED 为 GPIO1_IO03 对应的 sys-led 用户灯；蜂鸣器使用 /sys/class/leds/beep。
- 关闭 PC 窗口会关闭 ARM 会话并恢复终端及原硬件状态。若先在 ARM 点退出，PC 会失去设备响应；重新开始时先关闭 PC 再运行启动器。

只看 PC 界面：运行 bin/windows/ttm.exe。
不需要 ARM 界面：powershell -File tools/start-ttm.ps1 -Headless。
串口号不同：powershell -File tools/start-ttm.ps1 -Port COMx。

## 串口调试功能

参数设置、自动 PING/状态查询、文本和 HEX 收发、LF 附加、定时发送、时间戳、自动滚动、清空日志、保存日志和计数清零。HEX 接收只改变显示，不影响协议解析与状态更新。断开时停止定时发送并清除设备就绪状态。错误 HEX 不发送字节。

“计数清零”清除 TX/RX 字节数和按键次数；“清空日志”只清空可见日志。保存日志采用 UTF-8 和原子替换，保存当前显示内容；完整会话另自动写入程序目录 logs/，由启动器运行时还写入 evidence/live-pc-session.log。

## 构建与测试

VS Code 打开此目录，Ctrl+Shift+B 构建 Windows 版。

- Windows Qt：D:\APP\Qt\5.15.2\mingw81_64。
- MinGW：D:\APP\Qt\Tools\mingw810_64。
- ARM：tools/build-arm.sh，复用 WSL sweet 的 /home/little/lab7-sdk。
- 真机串口与 UI 回归：powershell -File tools/verify-windows-serial.ps1。运行前先关闭当前会话。

源码 src/，测试 tests/，脚本 tools/，构建产物 bin/，现场与测试证据 evidence/。

当前结果见 docs/STAGE2.md，环境细节见 docs/SETUP.md，前期历史记录见 docs/VALIDATION.md。软件测试、节点读回和用户现场确认分别记录，不能相互替代。

## 网络启动

双击 start-network.cmd，自动启动 ARM TCP/UDP 服务并连接。电脑192.168.1.100，开发板192.168.1.4，端口8888。TCP 与 UDP 控制已实测，PC 服务端本机测试通过。完整参数和验证见 docs/NETWORK.md。

## 提交材料

[课程报告](Qt串口与网络调试工具课程设计报告.docx) 已于2026年11月30日按五章重写，共9页（含封面），个人信息与分工留空。报告以串口、TCP、UDP及按键、触摸的真板实测和现场确认为主，附自定义指令表。

完整包位于 [submission/TTM-20261130-含报告.zip](submission/TTM-20261130-含报告.zip)，包含新版报告、源码、Windows程序及依赖、ARM程序、启动脚本与使用说明；程序已包含局域网绕过系统代理和连接失败处理修复。仓库排除构建缓存和重复解压目录。
