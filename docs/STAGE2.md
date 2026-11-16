# ARM 触摸交互与串口工具完善

日期：2026-11-16（Asia/Shanghai）。

## 已实现

- start-ttm.cmd 默认启动 ARM Qt 触摸界面和 Windows Qt 界面，PC 自动连接 COM3、PING 探测和 STATUS 查询。-Headless 参数可用于不显示 ARM 界面的模式。
- 连接区分串口已打开、设备程序响应和 Linux shell 未启动接收程序。硬件控制按钮等待应用层握手，通用收发仍可用于其他串口设备。
- PC 与 ARM 显示 LED、蜂鸣器、按键状态及按下次数；ARM 成功执行本地按钮后发送 TOUCH 与 STATE 事件。蜂鸣器自动关闭事件也更新状态。
- 100ms 等可配置定时发送；停止、输入非法或断开时停发；支持文本/HEX 发送、HEX 接收、追加 LF。
- RX HEX 显示不会阻止底层协议解析；UTF-8 解码器保留跨数据块的字符状态。
- 日志自动滚动/时间戳开关，显示最新5000块；保存当前显示日志使用 QSaveFile 写入 UTF-8。自动会话日志持续追加，清空显示不删除已保存会话文件。
- 计数清零同时清除 TX/RX 字节数与本次按键按下次数，不改变硬件状态。
- ARM/PC 每两秒更新现场截图，关闭时再保存一次；仅当启动参数指定 --snapshot 时启用。窗口关闭或 SESSION CLOSE 恢复硬件与终端。
- Windows PowerShell 5.1 启动脚本使用 .NET SHA256 校验上传，不依赖缺失的 Get-FileHash 函数。

## 自动测试结果

Windows QtTest：4 项通过、0 失败（两个测试场景，加初始化和清理）。

1. GUI 状态解析测试：未知状态、非零 LED、蜂鸣器关闭、按键重复 DOWN 去重、计数、TOUCH/STATE 事件、shell 诊断。该场景使用协议输入，不代表实体操作。
2. 真实 COM3 与 ARM 服务往返：自动握手与查询、HEX 发送、HEX 接收下仍解析协议、100ms 定时发送至少3次、停止后不再发送、非法 HEX 无字节发出、中文路径保存并回读、计数清零、清空日志、断开自动停发和按钮状态。

保存对话框自动测试最初误选默认文件名，修正文件名输入后全组通过。保存功能本身已成功写入，失败的测试诊断不作为最终失败结果。

证据：evidence/windows-qt-tests.log、windows-stage2-session.log、windows-stage2-saved-log.txt、windows-stage2-ui.png。

## 现场验证

此前用户已确认实体 LED 与蜂鸣器测试完成。用户提供的截图显示三组 KEY 114 DOWN/UP，确认实体 KEY0 上报。

本次 ARM 图形界面已在真板运行，用户现场确认触摸、灯光、声音和 PC 状态更新正常。PC 日志实际捕获 LED 开/关 TOUCH 与 STATE 回传，详见 现场验收.md。第1、2部分均已完成。

## 使用

双击 D:\Develop\TTM\start-ttm.cmd。等待上传和两个界面启动，PC 自动连接，不必再手动点打开串口。在开发板屏幕点 LED、蜂鸣器按钮，PC 顶部触摸状态及硬件状态应更新。按 KEY0，按键状态和次数更新。

关闭 PC 窗口时启动器关闭 ARM 会话并恢复登录终端。实体断电/SIGKILL 不保证正常退出恢复；不要在程序已运行时再次重复启动。
