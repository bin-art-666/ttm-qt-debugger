from pathlib import Path
previous=Path('D:/Develop/Linux/嵌入式/裸机LED实验/报告排版/build_led_report.py')
helpers=previous.read_text(encoding='utf8').split('title=p(',1)[0]
helpers=helpers.replace("REF=ROOT.parent/'嵌入式系统课程参考实验模版.docx'","REF=Path('D:/Develop/Linux/嵌入式/嵌入式系统课程参考实验模版.docx')")
helpers=helpers.replace("OUT=ROOT/'C语言裸机LED实验报告_课程模板版.docx'","OUT=ROOT/'Qt串口与网络调试工具课程设计报告.docx'")
exec(compile(helpers,str(previous),'exec'),globals())
E=ROOT/'evidence'

def fig(name,caption,width=14):
    a=p('',indent=False);a.alignment=WD_ALIGN_PARAGRAPH.CENTER
    a.paragraph_format.line_spacing=1;a.paragraph_format.keep_with_next=True
    a.add_run().add_picture(str(E/name),width=Cm(width))
    a=p(caption,indent=False,size=9);a.alignment=WD_ALIGN_PARAGRAPH.CENTER

title=p('Qt 串口与网络调试工具课程设计报告',False,False,14)
title.alignment=WD_ALIGN_PARAGRAPH.CENTER
title.runs[0]._element.get_or_add_rPr().rFonts.set(qn('w:eastAsia'),'黑体')
p('实验日期  2026 年 11 月 16 日',indent=False,size=9)
h('一 设计要求与完成情况')
p('本设计使用 C++ 和 Qt Widgets 完成 TTM 综合调试工具，在同一窗口中提供串口、TCP 客户端、TCP 服务端和 UDP。程序分别编译为 Windows 与 ARM Linux 版本，通过自定义指令控制开发板 LED、蜂鸣器，并接收实体按键和触摸操作事件。')
p('串口、TCP、UDP 的控制链路均已实测，Windows 与 ARM 界面实际运行。TCP 服务端完成本机测试；尚未开展开发板反向连接、物理拔线和长时间稳定性测试。')
h('二 硬件与软件环境')
table(['项目','实际配置'],[
('开发板','正点原子 I.MX6ULL ALPHA，ARM Cortex-A7'),
('板端环境','Linux 4.1.15-g3dc0a4b；Qt 5.12.9；1024×600 linuxfb'),
('Windows 环境','VS Code；Qt 5.15.2；MinGW 8.1.0；GDB 8.1'),
('ARM 编译','WSL sweet；Linaro GCC 5.5；已有 lab7-sdk'),
('串口','COM3；115200；8 数据位；无校验；1 停止位'),
('网络','PC 192.168.1.100/24；板端 192.168.1.4/24；端口8888'),
('硬件接口','LED：/sys/class/leds/sys-led；蜂鸣器：/sys/class/leds/beep'),
('输入设备','KEY0：/dev/input/event2；触摸：goodix-ts')],[3,13])
p('LED 为 GPIO1_IO03 对应的用户灯，与电源灯不同。本次使用已有 Linux 驱动接口，没有重复编写驱动。设备节点在重启或硬件改变后应重新核实。',size=9)

h('三 总体方案与通信协议',True)
sub('1 软件结构')
p('界面、传输和硬件分层。MainWindow 负责交互、显示及协议分发；SerialLink 适配 Windows QSerialPort 与 Linux termios；NetworkLink 管理 TCP/UDP；LineDecoder 处理消息边界；Hardware 访问设备。两端共享源码，用启动参数选择 PC 或 ARM 角色。')
code('PC 统一界面 → SerialLink 或 NetworkLink → 开发板\n开发板 LineDecoder → Hardware → LED 与蜂鸣器\n实体 KEY0 → 输入事件 → @EVT KEY → PC 状态区\nARM 触摸按钮 → 本地执行 → @EVT TOUCH 与 STATE → PC')
p('PC 一次使用一个通道，切换页签时关闭上一通道。ARM 可同时保持串口、TCP 和 UDP，硬件事件广播到可用通道。TCP 服务端一次接受一个客户端；UDP 服务记录最近端点，用于回复和上报。')
sub('2 指令格式')
p('协议采用 ASCII 文本，每行一条，以 LF 结束，兼容 CRLF。命令携带序号，回复关联同一序号；事件无需等待 PC 查询。协议没有调用 shell，未知指令返回错误。')
table(['消息','作用'],[
('@CMD 1 PING','探测应用层连接，回复 @RSP 1 OK PONG'),
('@CMD 2 LED SET 1','开启 LED；SET 0 关闭'),
('@CMD 3 BEEP PULSE 200','短鸣200ms；BEEP SET 0/1 为关/开'),
('@CMD 4 STATUS GET','返回 LED 与蜂鸣器节点读数，缺失为 NA'),
('@EVT KEY 114 DOWN 或 UP','实体按键按下、松开'),
('@EVT TOUCH LED SET 0','ARM 本地按钮成功执行后的事件'),
('@EVT STATE LED 0 BEEP 0','上报两个硬件的节点状态')],[6.2,9.8])
p('PC 等待控制回复2.5秒，超时显示“执行状态未知”，不自动重发。连接探测只确认板端程序，不等同于 IP Ping；串口打开成功也不等于设备已就绪。',size=9)

h('四 关键实现',True)
sub('1 分包粘包处理')
p('串口与 TCP 是字节流，一次回调可能只有半条指令，也可能有多条。LineDecoder 累积至换行再解析，移除末尾 CR；超过4096字节时丢弃整条，直到下一换行恢复。UDP 保留报文边界，不把不同报文拼接。')
code('if (c == \'\\n\') {\n    if (!dropping) {\n        if (buffer.endsWith(\'\\r\')) buffer.chop(1);\n        if (!buffer.isEmpty()) emit lineReady(buffer);\n    }\n    buffer.clear(); dropping = false;\n} else if (!dropping) {\n    if (buffer.size() >= 4096) {\n        buffer.clear(); dropping = true;\n    } else buffer.append(c);\n}')
sub('2 硬件读写与事件')
p('LED 和蜂鸣器写 brightness，写后读取检查。首次操作时保存原亮度和触发模式，正常退出恢复。蜂鸣器 PULSE 使用单次 QTimer，到时关闭并发送 BEEP 0。按键使用 QSocketNotifier 监听 input_event，只上报 EV_KEY 的0/1值，不把自动重复当成新按下。')
code('if (e.type == EV_KEY && (e.value == 0 || e.value == 1))\n    emit deviceEvent("@EVT KEY " + QByteArray::number(e.code)\n                    + (e.value ? " DOWN\\n" : " UP\\n"));')
sub('3 异步通信与界面')
p('QSerialPort、QTcpSocket、QTcpServer、QUdpSocket 通过信号槽处理收发，界面不使用阻塞等待。TCP 队列上限1MiB，UDP 最大65507字节。接收数据按来源分发，避免把 TCP 半条消息与串口数据混合。')
p('打开后自动发送 PING，收到回复再查询状态并启用远程硬件按钮。HEX 只改变显示或编码方式，仍保留协议解析。日志按 UTF-8 保存，使用 QSaveFile 原子提交；程序另自动保存会话。定时发送由 QTimer 驱动，断开或输入非法时停止。')

h('五 编译部署与复现',True)
sub('1 两个版本的构建')
p('在 VS Code 打开 D:\\Develop\\TTM，按 Ctrl+Shift+B 构建 Windows。工具安装在 D:\\APP\\Qt，脚本临时修改 PATH，不使用已有 MSYS2 编译器混链。发布目录包含 Qt、MinGW DLL 和 qwindows.dll，运行不需要安装 Qt。')
code('powershell -File tools/build-windows.ps1\n# 输出 bin/windows/ttm.exe\nwsl -d sweet -- bash /mnt/d/Develop/TTM/tools/build-arm.sh\n# 输出 bin/ttm_arm')
p('ARM 复用第七次 SDK，并补建 Qt Bootstrap 和 moc。QtNetwork 从本板取回用于链接，未替换板端 Qt、libc 或固件。SDK 不随提交包附带，迁移时通过 TTM_ARM_SDK 指定位置。')
sub('2 启动与关闭')
p('上电进入 root shell，接好串口和网线，关闭其他占用 COM3 的工具。双击 start-ttm.cmd 使用串口，双击 start-network.cmd 使用 TCP。启动器先上传并校验 SHA256，再打开 ARM 和 PC 界面。')
table(['操作','参数或结果'],[
('串口启动','115200 8N1，自动 PING 与 STATUS'),
('TCP 启动','目标192.168.1.4:8888，本地端口0'),
('切换 UDP','关闭网络 → 选择UDP → 打开网络，目标不变'),
('关闭窗口','退出 ARM 会话，恢复终端及硬件原状态')],[3.2,12.8])
p('一根调试串口同时承担登录功能，不能让 shell 和应用争抢读取。ARM 前台程序接管终端并关闭回显等处理；退出后恢复。网络传输仍用串口部署，但日志中的 RX/TCP、RX/UDP 证明实际数据走网线。')
p('提交包已解压验证：在仅含 Windows 系统目录的 PATH 下启动成功；从解压目录上传并连接 UDP，收到 PONG；关闭后通过串口标记命令确认 shell 恢复。')

h('六 结果与分析',True)
sub('1 串口工具与硬件控制')
p('串口自动探测后，状态区显示 LED、蜂鸣器、按键及触摸状态。现场确认 LED 能随按钮亮灭、蜂鸣器能短鸣；KEY0 的按下与松开连续上报。图1为真实 Windows 界面自动测试时的截图，包含错误 HEX 拦截及计数清零后的状态。')
fig('windows-stage2-ui.png','图1  串口功能与状态面板测试',14.5)
code('@CMD 7 LED SET 1\n@RSP 7 OK LED 1\n@EVT KEY 114 DOWN\n@EVT KEY 114 UP')
p('114 是 Linux 键码。PC 对重复 DOWN 去重，收到新按下时增加次数。计数清零同时清除收发字节和按键次数；清空日志只清除可见文本，不删除自动会话文件。')
p('定时发送实测使用100ms周期，至少收到3次 PONG；取消后不再发送。非法 HEX 不增加发送字节。中文路径保存后回读内容一致，断开时定时器停止。')

h('六 结果与分析 续',True)
sub('2 真实网络控制')
p('PC 与开发板处于同一网段，Ping 两次成功。图2、图3来自真实网线测试，分别收到 TCP、UDP 回复。蜂鸣器先出现短鸣状态，再收到 BEEP 0，避免仅凭点击按钮判定成功。')
fig('network-tcp.png','图2  TCP 客户端控制开发板',13.5)
fig('network-udp.png','图3  UDP 控制及蜂鸣器自动关闭',13.5)
p('TCP 服务端已验证监听、收发与重连，但仅为本机；不把它写成已通过开发板反向连接。UDP 无连接，界面“在线”表示收到应用层回复，而不是建立了 TCP 连接。',size=9)

h('六 结果与分析 续',True)
sub('3 ARM 界面与双向事件')
p('ARM 程序在 linuxfb 上全屏运行。点击本地 LED 按钮后，PC 接收到 TOUCH 和 STATE；实体 KEY0 也能回传。图4由板端 QWidget 抓取，不是开发板外观照片。')
fig('udp-arm-touch-ui.png','图4  ARM Qt 界面及两次实体按键记录',14.5)
code('[RX/UDP] @EVT KEY 114 DOWN\n[RX/UDP] @EVT KEY 114 UP\n[RX/UDP] @EVT TOUCH LED SET 1\n[RX/UDP] @EVT STATE LED 1 BEEP 0\n[RX/UDP] @EVT TOUCH LED SET 0\n[RX/UDP] @EVT STATE LED 0 BEEP 0')
p('现场分别确认串口、TCP、UDP 下触摸、灯光、声音和 PC 状态更新正常。日志提供按键与 LED 证据；本轮触摸蜂鸣器以现场确认作为依据，自动测试另有 PULSE 与 BEEP 0。')
p('图4的板端时间未校准，与 PC 时间不同，不能据此推断操作延时。报告按主机日期记录。',size=9)

h('七 测试汇总与问题处理',True)
table(['测试','结果','范围'],[
('协议 QtTest','8通过 0失败','分包粘包、超长恢复、语法、HEX、设备替身'),
('Linux PTY','3场景通过','控制台、串口设备、SIGTERM退出后恢复'),
('Windows UI','4通过 0失败','HEX、定时、中文保存、计数及断开'),
('网络模块','5通过 0失败','TCP重连、UDP边界、参数与占用'),
('网络 UI','4通过 0失败','本机服务端和真板TCP/UDP'),
('现场操作','通过','LED、声音、KEY0、ARM触摸'),
('解压运行','通过','独立启动、UDP连接、关闭恢复')],[3.3,3,9.7])
p('QtTest 数量包含初始化与清理；并不代表相同数量的独立功能。设备替身不作为硬件证据。')
sub('1 指令被 shell 当作命令')
p('直接打开 exe 后出现“@CMD: command not found”。原因是只打开串口，没有启动板端程序。增加启动器和自动握手，区分端口打开与设备就绪；从 Linux 终端检测到错误时明确提示。')
sub('2 工具链和打包')
p('旧 SDK 缺少 moc，补建主机工具后解决。windeployqt 误判 MinGW 插件，改为显式复制依赖，并在无 SDK PATH 下验证。Windows PowerShell 缺 Get-FileHash，改用 .NET SHA256。')
sub('3 测试误判')
p('保存对话框测试曾选中默认文件名，修正输入后通过。蜂鸣器检查曾过宽，改为必须经历“短鸣中”与“关闭”并检查回复。这说明测试自身也需要复核。')
h('八 总结与后续工作')
p('设计打通了界面、通信、协议与硬件。后续应补开发板反向连接、拔线恢复、长期稳定性和多用户场景；当前不宣称这些已验证。')
table(['成员','姓名','学号','实际分工'],[('成员1','','',''),('成员2','','',''),('成员3','','','')],[2,3,4,7])
p('按实际2～3人填写，上方姓名、学号、班级栏保持空白。',size=9)
p('参考：课程题目；正点原子嵌入式 Qt 开发指南；TTM 源码及 docs；evidence 中 QtTest、现场日志和截图。',size=9)

# Preserve template package parts, including headers, footer and logo.
working=QA/'working.docx';doc.save(working)
assert doc.sections[0]._sectPr.xml==section_xml
editable={'word/document.xml','word/settings.xml','word/_rels/document.xml.rels','[Content_Types].xml'}
with ZipFile(REF) as orig,ZipFile(working) as edited,ZipFile(OUT,'w',ZIP_DEFLATED) as out:
    for entry in orig.infolist():
        name=entry.filename;data=edited.read(name) if name in editable else orig.read(name)
        if name=='word/settings.xml':
            x=etree.fromstring(data);el=x.find(qn('w:updateFields'))
            if el is None:el=etree.SubElement(x,qn('w:updateFields'))
            el.set(qn('w:val'),'true');data=etree.tostring(x,xml_declaration=True,encoding='UTF-8',standalone=True)
        out.writestr(entry,data)
    for name in set(edited.namelist())-set(orig.namelist()):
        assert name.startswith('word/media/');out.writestr(name,edited.read(name))
with ZipFile(REF) as a,ZipFile(OUT) as b:
    protected=[n for n in a.namelist() if n not in editable]
    assert all(a.read(n)==b.read(n) for n in protected)
assert sha(REF.read_bytes())==baseline
(QA/'fidelity.json').write_text(json.dumps({'template_sha256':baseline,'preserved_parts':len(protected),'reference_unchanged':True},indent=2),encoding='utf8')
print(OUT)
