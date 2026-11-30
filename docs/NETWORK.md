# 网络功能与验收

2026-11-16，实际使用网线。电脑 192.168.1.100/24，开发板 eth0 192.168.1.4/24，Ping 两次成功、0丢包。

## 启动

双击 start-network.cmd，等待上传后会自动打开 TCP 客户端并连接开发板。仍需串口线用于部署和关闭服务，实际命令与回复走网线，日志标记 TX/TCP、RX/TCP 或 TX/UDP、RX/UDP。

| 设置 | TCP 客户端 | UDP |
|---|---|---|
| 本地 IP | 0.0.0.0 | 0.0.0.0 |
| 本地端口 | 0（自动） | 0（自动） |
| 目标 IP | 192.168.1.4 | 192.168.1.4 |
| 目标端口 | 8888 | 8888 |

切到 UDP：先点“关闭网络”，选择 UDP，再点“打开网络”。自动 PING 和查询，显示设备在线后可操作。

PC 服务端：选择 TCP 服务端，设置本地端口（例如8888），目标字段不使用，点击打开后等待客户端。已有连接断开后继续监听，支持重连；一次只接受一个客户端，额外连接会关闭。

PC 切换页签会关闭上一通道，避免误发送。ARM 同时保留串口与 TCP/UDP 服务，硬件事件发送给各可用通道。UDP 服务向最近一次发送报文的端点回传，适合单人实验，不是多用户订阅系统。

## 测试

- NetworkTest：7 项通过、0失败（含初始化/清理）。TCP往返与重连、双协议监听、UDP边界、超大报文拒绝、非法地址和端口占用。
- NetworkGuiTest：4 项通过、0失败（含初始化/清理）。PC TCP服务端在本机测试；真实网线下 TCP、UDP 都完成 PING、STATUS、LED开关、蜂鸣器200ms短鸣及自动关闭。
- 蜂鸣器测试必须先看到“短鸣中”，再看到“关闭”，并捕获 OK BEEP PULSE 200 与 @EVT BEEP 0，避免只检查标签中的“鸣”而产生假通过。
- 串口回归：4项通过、0失败。加入网络后 HEX、定时、日志和计数仍正常。
- PC服务端通过本机验证。串口、TCP、UDP下的LED、蜂鸣器、KEY0和ARM触摸操作均已由用户现场确认正常；详情见后文现场确认记录。

证据：network_test.log、network_gui_test.log、network-live-test.log、network-tcp.png、network-udp.png，均位于 evidence/。

## 构建

QtNetwork 已安装。ARM 库从本板经串口 gzip/base64 取回，未替换板端库；toolchain-libs/libQt5Network.so.5.12.9 用于链接。Windows 打包已补齐 Qt5Network.dll。

测试命令：powershell -File tools/verify-network.ps1（要求板端服务已运行，先关闭 PC 窗口释放服务端连接）；仅本机测试加 -LocalOnly。

启动参数：--listen 8888 在 ARM 同时监听 TCP/UDP；--tcp 192.168.1.4 或 --udp 192.168.1.4 用于 PC，--net-port 8888 可改端口。命令行帮助未包含这些新增参数，以此文件为准。

## 现场确认

用户确认 TCP 下 KEY0 和 ARM 触摸状态“都更新了”。网络双向交互通过。TCP、UDP的现场确认分别记录于此节及下一节。证据快照：evidence/network-acceptance.log、network-acceptance.png。

## UDP 最终现场确认

用户对“按两次KEY0，触摸LED开/关和蜂鸣器短鸣，并查看PC状态”回复“都正常”。UDP 双向交互通过，证据 udp-acceptance.log、udp-acceptance.png、udp-arm-touch-ui.png、udp-arm-touch-session.log。

## 2026-11-30 网络连接修复

Qt TCP服务、TCP客户端和UDP套接字显式使用 NoProxy，避免系统代理影响局域网连接。修复同步绑定失败后访问已清空套接字的问题，并防止未使用的网络通道错误覆盖串口状态。Windows和ARM程序已重新编译；对应网络测试7项、界面测试4项通过，测试记录位于 evidence/。
