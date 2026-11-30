#include "mainwindow.h"
#include <QtWidgets>

MainWindow::MainWindow(bool isBoard, bool console, const QString &keyPath)
    : board(isBoard), consoleMode(console), hardware(isBoard) {
    textDecoder.reset(QTextCodec::codecForName("UTF-8")->makeDecoder());
    setWindowTitle(QStringLiteral("TTM · 串口与设备调试助手 — ") +
                   (board ? QStringLiteral("ARM 设备端") : QStringLiteral("PC 控制端")));
    resize(1080, 680);
    auto central = new QWidget;
    setCentralWidget(central);
    auto root = new QVBoxLayout(central);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);
    tabs = new QTabWidget;
    tabs->setObjectName("tabs");
    root->addWidget(tabs);
    auto serial = new QWidget;
    tabs->addTab(serial, QStringLiteral("串口调试"));
    auto page = new QWidget;
    tabs->addTab(page, QStringLiteral("网络调试"));
    auto netLayout = new QGridLayout(page);
    netLayout->setContentsMargins(6, 6, 6, 6);
    netMode = new QComboBox;
    netMode->setObjectName("netMode");
    netMode->addItems({QStringLiteral("TCP 客户端"), QStringLiteral("TCP 服务端"), "UDP"});
    if (board)
        netMode->addItem(QStringLiteral("TCP+UDP 服务"));
    localAddress = new QLineEdit("0.0.0.0");
    localAddress->setObjectName("localAddress");
    remoteAddress = new QLineEdit("192.168.1.4");
    remoteAddress->setObjectName("remoteAddress");
    localPort = new QSpinBox;
    localPort->setObjectName("localPort");
    localPort->setRange(0, 65535);
    localPort->setToolTip(QStringLiteral("0 表示自动分配端口"));
    remotePort = new QSpinBox;
    remotePort->setObjectName("remotePort");
    remotePort->setRange(1, 65535);
    remotePort->setValue(8888);
    netOpen = new QPushButton(QStringLiteral("打开网络"));
    netOpen->setObjectName("netOpen");
    netLayout->addWidget(netMode, 0, 0);
    netLayout->addWidget(new QLabel(QStringLiteral("本地 IP")), 0, 1);
    netLayout->addWidget(localAddress, 0, 2);
    netLayout->addWidget(new QLabel(QStringLiteral("本地端口")), 0, 3);
    netLayout->addWidget(localPort, 0, 4);
    netLayout->addWidget(new QLabel(QStringLiteral("目标 IP")), 1, 1);
    netLayout->addWidget(remoteAddress, 1, 2);
    netLayout->addWidget(new QLabel(QStringLiteral("目标端口")), 1, 3);
    netLayout->addWidget(remotePort, 1, 4);
    netLayout->addWidget(netOpen, 0, 5, 2, 1);
    auto params = new QHBoxLayout(serial);
    params->setContentsMargins(6, 6, 6, 6);
    port = new QComboBox;
    port->setObjectName("portBox");
    port->setEditable(true);
    port->addItems(SerialLink::ports());
    if (port->findText("COM3") >= 0)
        port->setCurrentText("COM3");
    auto refresh = new QPushButton(QStringLiteral("刷新"));
    baud = new QComboBox;
    baud->addItems({"1200", "2400", "4800", "9600", "19200", "38400", "57600", "115200"});
    baud->setCurrentText("115200");
    bits = new QComboBox;
    bits->addItems({"8", "7"});
    parity = new QComboBox;
    parity->addItems({"N", "E", "O"});
    stops = new QComboBox;
    stops->addItems({"1", "2"});
    params->addWidget(new QLabel(QStringLiteral("端口")));
    params->addWidget(port, 1);
    params->addWidget(refresh);
    params->addWidget(new QLabel(QStringLiteral("波特率")));
    params->addWidget(baud);
    params->addWidget(new QLabel(QStringLiteral("数据")));
    params->addWidget(bits);
    params->addWidget(new QLabel(QStringLiteral("校验")));
    params->addWidget(parity);
    params->addWidget(new QLabel(QStringLiteral("停止")));
    params->addWidget(stops);
    openButton = new QPushButton(QStringLiteral("打开串口"));
    openButton->setObjectName("openButton");
    params->addWidget(openButton);
    state = new QLabel;
    state->setObjectName("connectionState");
    state->setWordWrap(true);
    root->addWidget(state);
    auto status = new QGridLayout;
    root->addLayout(status);
    ledState = new QLabel;
    ledState->setObjectName("ledState");
    beepState = new QLabel;
    beepState->setObjectName("beepState");
    keyState = new QLabel;
    keyState->setObjectName("keyState");
    touchState = new QLabel;
    touchState->setObjectName("touchState");
    status->addWidget(ledState, 0, 0);
    status->addWidget(beepState, 0, 1);
    status->addWidget(keyState, 0, 2);
    status->addWidget(touchState, 1, 0, 1, 3);
    for (auto label : {ledState, beepState, keyState, touchState}) {
        label->setStyleSheet(
            "QLabel { background:#edf2f7; color:#24364b; padding:5px; border-radius:3px; }");
        label->setMinimumHeight(board ? 30 : 26);
    }
    log = new QPlainTextEdit;
    log->setObjectName("receiveLog");
    log->setReadOnly(true);
    log->setMaximumBlockCount(5000);
    root->addWidget(log, 1);
    auto tools = new QHBoxLayout;
    root->addLayout(tools);
    hexRx = new QCheckBox(QStringLiteral("HEX 接收"));
    hexRx->setObjectName("hexReceive");
    autoScroll = new QCheckBox(QStringLiteral("自动滚动"));
    autoScroll->setChecked(true);
    timestamps = new QCheckBox(QStringLiteral("时间戳"));
    timestamps->setChecked(true);
    auto clear = new QPushButton(QStringLiteral("清空日志"));
    clear->setObjectName("clearLog");
    auto save = new QPushButton(QStringLiteral("保存日志"));
    save->setObjectName("saveLog");
    auto reset = new QPushButton(QStringLiteral("计数清零"));
    reset->setObjectName("resetCounts");
    tools->addWidget(hexRx);
    tools->addWidget(autoScroll);
    tools->addWidget(timestamps);
    tools->addWidget(clear);
    tools->addWidget(save);
    tools->addWidget(reset);
    counts = new QLabel;
    counts->setObjectName("byteCounts");
    tools->addWidget(counts);
    tools->addStretch();
    auto controls = new QHBoxLayout;
    root->addLayout(controls);
    const QList<QPair<QString, QString>> cmds = {{QStringLiteral("连接探测"), "PING"},
                                                 {QStringLiteral("LED 开"), "LED SET 1"},
                                                 {QStringLiteral("LED 关"), "LED SET 0"},
                                                 {QStringLiteral("蜂鸣器短鸣"), "BEEP PULSE 200"},
                                                 {QStringLiteral("蜂鸣器关"), "BEEP SET 0"},
                                                 {QStringLiteral("查询状态"), "STATUS GET"}};
    for (const auto &c : cmds) {
        auto b = new QPushButton(c.first);
        controls->addWidget(b);
        hardwareButtons.append(b);
        if (c.second == "PING")
            b->setObjectName("probeButton");
        b->setToolTip(c.second == "PING"
                          ? QStringLiteral("发送 PING，确认板端程序已响应，不改变硬件")
                          : QStringLiteral("设备程序响应后可用；执行结果显示在状态区和日志中"));
        connect(b, &QPushButton::clicked, this, [this, c] { command(c.second); });
    }
    sendBox = new QPlainTextEdit;
    sendBox->setObjectName("sendBox");
    sendBox->setMaximumHeight(board ? 65 : 85);
    sendBox->setPlaceholderText(
        QStringLiteral("文本示例：@CMD manual PING；HEX 示例：40 43 4D 44 20 31 20 50 49 4E 47"));
    root->addWidget(sendBox);
    auto sends = new QHBoxLayout;
    root->addLayout(sends);
    hexTx = new QCheckBox(QStringLiteral("HEX 发送"));
    hexTx->setObjectName("hexSend");
    newline = new QCheckBox(QStringLiteral("追加 LF"));
    newline->setObjectName("appendLF");
    newline->setChecked(true);
    newline->setToolTip(QStringLiteral("在发送内容后追加一个 0A 字节，文本和 HEX 模式都生效"));
    periodic = new QCheckBox(QStringLiteral("定时发送"));
    periodic->setObjectName("periodicSend");
    interval = new QSpinBox;
    interval->setObjectName("sendInterval");
    interval->setRange(20, 600000);
    interval->setValue(1000);
    interval->setSuffix(" ms");
    sends->addWidget(hexTx);
    sends->addWidget(newline);
    sends->addWidget(periodic);
    sends->addWidget(interval);
    sends->addStretch();
    sendButton = new QPushButton(QStringLiteral("发送"));
    sendButton->setObjectName("sendButton");
    sends->addWidget(sendButton);
    auto quit = new QPushButton(QStringLiteral("退出"));
    sends->addWidget(quit);
    connect(quit, &QPushButton::clicked, this, &QWidget::close);
    connect(netOpen, &QPushButton::clicked, this, [this] {
        if (network.isOpen())
            network.close();
        else
            startNetwork(static_cast<NetworkLink::Mode>(netMode->currentIndex()),
                         localAddress->text(), quint16(localPort->value()), remoteAddress->text(),
                         quint16(remotePort->value()));
    });
    connect(&network, &NetworkLink::changed, this, [this] {
        netOpen->setText(network.isOpen() ? QStringLiteral("关闭网络")
                                          : QStringLiteral("打开网络"));
        netMode->setEnabled(!network.isOpen());
        localAddress->setEnabled(!network.isOpen());
        localPort->setEnabled(!network.isOpen());
        remoteAddress->setEnabled(!network.isOpen());
        remotePort->setEnabled(!network.isOpen());
        if (tabs->currentIndex() == 1) {
            setReady(board, network.description());
            if (!board && network.canSend())
                command("PING");
        }
        if (board && network.canSend())
            broadcast("@EVT READY TTM_NET_V1\n");
    });
    connect(&network, &NetworkLink::failed, this, [this](const QString &error) {
        append("NET_ERROR", error);
        if (tabs->currentIndex() == 1) setReady(false, error);
    });
    connect(&network, &NetworkLink::transmitted, this, [this](qint64 bytes) {
        tx += bytes;
        updateCounts();
    });
    connect(&network, &NetworkLink::received, this,
            [this](const QByteArray &data, const QString &via) { receive(data, via); });
    connect(&network, &NetworkLink::reset, this, [this](const QString &via) {
        if (via == "tcp")
            tcpDecoder.reset();
        else
            udpDecoder.reset();
        if (tabs->currentIndex() == 1) {
            pressedKeys.clear();
            repeat.stop();
            periodic->setChecked(false);
            pending.clear();
            resetDeviceState();
        }
    });
    connect(&tcpDecoder, &LineDecoder::lineReady, this, &MainWindow::handleLine);
    connect(&udpDecoder, &LineDecoder::lineReady, this, &MainWindow::handleLine);
    connect(&tcpDecoder, &LineDecoder::malformed, this,
            [this](const QString &e) { append("ERROR", e); });
    connect(&udpDecoder, &LineDecoder::malformed, this,
            [this](const QString &e) { append("ERROR", e); });
    connect(tabs, &QTabWidget::currentChanged, this, [this](int page) {
        if (!board) {
            if (page == 0)
                network.close();
            else
                link.close();
            pending.clear();
            resetDeviceState();
            setReady(false, page == 0 ? QStringLiteral("串口未打开") : network.description());
        }
    });
    for (auto b : findChildren<QPushButton *>())
        b->setMinimumHeight(board ? 38 : 30);
    connect(refresh, &QPushButton::clicked, this, [this] {
        const auto name = port->currentText();
        port->clear();
        port->addItems(SerialLink::ports());
        port->setCurrentText(name);
    });
    connect(openButton, &QPushButton::clicked, this, [this] {
        if (link.isOpen())
            link.close();
        else
            connectPort(port->currentText());
    });
    connect(&link, &SerialLink::closed, this, [this] {
        repeat.stop();
        periodic->setChecked(false);
        decoder.reset();
        pending.clear();
        pressedKeys.clear();
        resetDeviceState();
        setReady(false, QStringLiteral("串口已断开"));
        openButton->setText(QStringLiteral("打开串口"));
        for (auto w : {port, baud, bits, parity, stops})
            w->setEnabled(!consoleMode);
    });
    connect(&link, &SerialLink::failed, this, [this](const QString &s) {
        append("ERROR", s);
        setReady(false, QStringLiteral("串口错误：") + s);
    });
    connect(&link, &SerialLink::transmitted, this, [this](qint64 count) {
        tx += count;
        updateCounts();
    });
    connect(&link, &SerialLink::received, this,
            [this](const QByteArray &data) { receive(data, "serial"); });
    connect(&decoder, &LineDecoder::lineReady, this, &MainWindow::handleLine);
    connect(&decoder, &LineDecoder::malformed, this,
            [this](const QString &s) { append("ERROR", s); });
    connect(&hardware, &Hardware::deviceEvent, this, [this](const QByteArray &data) {
        append("EVENT", QString::fromLatin1(data));
        applyMessage(data.trimmed());
        broadcast(data);
    });
    connect(clear, &QPushButton::clicked, log, &QPlainTextEdit::clear);
    connect(reset, &QPushButton::clicked, this, [this] {
        tx = rx = keyCount = 0;
        updateCounts();
        keyState->setText(QStringLiteral("按键：计数已清零 · 0 次"));
    });
    connect(save, &QPushButton::clicked, this, [this] {
        const auto path =
            QFileDialog::getSaveFileName(this, QStringLiteral("保存日志"), "ttm-log.txt",
                                         QStringLiteral("文本文件 (*.txt);;所有文件 (*)"));
        if (path.isEmpty())
            return;
        QString error;
        if (!saveLog(path, &error))
            QMessageBox::warning(this, QStringLiteral("保存失败"), error);
        else
            append("INFO", QStringLiteral("日志已保存：") + path);
    });
    connect(sendButton, &QPushButton::clicked, this, &MainWindow::sendManual);
    connect(&repeat, &QTimer::timeout, this, &MainWindow::sendManual);
    connect(periodic, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked && (!transportOpen() || sendBox->toPlainText().trimmed().isEmpty())) {
            append("ERROR", QStringLiteral("请先打开串口并填写发送内容"));
            periodic->setChecked(false);
            return;
        }
        if (checked)
            repeat.start(interval->value());
        else
            repeat.stop();
    });
    connect(interval, QOverload<int>::of(&QSpinBox::valueChanged), this,
            [this](int value) { repeat.setInterval(value); });
    clock.start();
    expiry.setInterval(200);
    connect(&expiry, &QTimer::timeout, this, [this] {
        QStringList expired;
        for (auto it = pending.constBegin(); it != pending.constEnd(); ++it)
            if (clock.elapsed() - it.value().time > 2500)
                expired.append(it.key());
        for (const auto &id : expired) {
            const auto words = pending.take(id).words;
            append("TIMEOUT", id + QStringLiteral(" 未收到回复，执行状态未知"));
            if (words == "PING")
                setReady(false, QStringLiteral("未收到设备回复，请检查板端程序、IP 和端口"));
            if (words.startsWith("LED"))
                ledState->setText(QStringLiteral("LED：执行状态未知"));
            if (words.startsWith("BEEP"))
                beepState->setText(QStringLiteral("蜂鸣器：执行状态未知"));
        }
    });
    expiry.start();
    resetDeviceState();
    setReady(board, console ? QStringLiteral("ARM 界面准备中") : QStringLiteral("串口未打开"));
    if (board) {
        Command c;
        c.id = "initial";
        c.words = QStringList{"STATUS", "GET"};
        applyMessage(hardware.execute(c).trimmed());
        if (!hardware.watchKey(keyPath))
            append("WARN", QStringLiteral("未能监听用户按键：") + keyPath);
    }
    if (console) {
        openButton->setEnabled(false);
        for (auto w : {port, baud, bits, parity, stops})
            w->setEnabled(false);
    }
    QDir dir(QCoreApplication::applicationDirPath() + "/logs");
    if (QDir().mkpath(dir.path()))
        setSessionLog(dir.filePath(
            "session-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz") + ".txt"));
    updateCounts();
}

MainWindow::~MainWindow() {
    repeat.stop();
    expiry.stop();
    disconnect(&link, nullptr, this, nullptr);
    disconnect(&hardware, nullptr, this, nullptr);
    disconnect(&network, nullptr, this, nullptr);
    hardware.stop();
    link.close();
    network.close();
    sessionLog.close();
}
void MainWindow::resetDeviceState() {
    ledState->setText(QStringLiteral("LED：未知"));
    beepState->setText(QStringLiteral("蜂鸣器：未知"));
    keyState->setText(QStringLiteral("按键：等待事件 · %1 次").arg(keyCount));
    touchState->setText(QStringLiteral("触摸：等待 ARM 屏幕操作"));
}
void MainWindow::setReady(bool ready, const QString &reason) {
    deviceReady = ready;
    const QString text =
        !reason.isEmpty()
            ? reason
            : (board
                   ? QStringLiteral("ARM 设备端就绪 · 串口/网络")
                   : (tabs->currentIndex() == 1
                          ? QStringLiteral("设备在线 · ") + network.description()
                          : QStringLiteral("设备在线 · %1 · %2 %3%4%5")
                                .arg(port->currentText(), baud->currentText(), bits->currentText(),
                                     parity->currentText(), stops->currentText())));
    state->setText(text);
    state->setStyleSheet(ready ? "color:#15683c;font-weight:bold;padding:3px;"
                               : "color:#8b5700;padding:3px;");
    for (auto b : hardwareButtons)
        b->setEnabled(board ||
                      (transportOpen() && (deviceReady || b->objectName() == "probeButton")));
    sendButton->setEnabled(transportOpen());
    periodic->setEnabled(transportOpen());
}
bool MainWindow::connectPort(const QString &name) {
    tabs->setCurrentIndex(0);
    if (link.isOpen())
        return true;
    port->setCurrentText(name);
    decoder.reset();
    pending.clear();
    pressedKeys.clear();
    textDecoder.reset(QTextCodec::codecForName("UTF-8")->makeDecoder());
    resetDeviceState();
    if (!link.open(name, baud->currentText().toInt(), bits->currentText().toInt(),
                   parity->currentText(), stops->currentText().toInt())) {
        append("ERROR", link.errorString());
        setReady(false, QStringLiteral("打开失败：") + link.errorString());
        return false;
    }
    openButton->setText(QStringLiteral("关闭串口"));
    for (auto w : {port, baud, bits, parity, stops})
        w->setEnabled(false);
    setReady(false, QStringLiteral("串口已打开 · 正在探测设备程序…"));
    command("PING");
    return true;
}
bool MainWindow::startConsole() {
    if (!link.openConsole()) {
        append("ERROR", link.errorString());
        return false;
    }
    setReady(true, QStringLiteral("ARM 界面就绪 · 控制台串口 115200 8N1 · 等待 PC 指令"));
    transmit("@EVT READY TTM_GUI_V2\n");
    publishState();
    return true;
}
bool MainWindow::saveLog(const QString &path, QString *error) const {
    QSaveFile file(path);
    const auto data = log->toPlainText().toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
        if (error)
            *error = file.errorString();
        return false;
    }
    return true;
}
bool MainWindow::setSessionLog(const QString &path) {
    sessionLog.close();
    QDir().mkpath(QFileInfo(path).absolutePath());
    sessionLog.setFileName(path);
    return sessionLog.open(QIODevice::WriteOnly | QIODevice::Append);
}
void MainWindow::append(const QString &kind, const QString &raw) {
    QString text = raw;
    while (text.endsWith('\r') || text.endsWith('\n'))
        text.chop(1);
    if (text.isEmpty())
        return;
    const QString stamp =
        timestamps->isChecked() ? QTime::currentTime().toString("HH:mm:ss.zzz") + " " : QString();
    const QString line = stamp + "[" + kind + "] " + text;
    const int previous = log->verticalScrollBar()->value();
    log->appendPlainText(line);
    if (autoScroll->isChecked())
        log->verticalScrollBar()->setValue(log->verticalScrollBar()->maximum());
    else
        log->verticalScrollBar()->setValue(previous);
    if (sessionLog.isOpen()) {
        const auto bytes = (line + "\n").toUtf8();
        sessionLog.write(bytes);
        sessionLog.flush();
    }
}
void MainWindow::updateCounts() {
    counts->setText(QString("TX %1 B   RX %2 B").arg(tx).arg(rx));
}
QString MainWindow::activeRoute() const {
    return tabs->currentIndex() == 0 ? "serial" : network.kind();
}
bool MainWindow::transportOpen() const {
    return tabs->currentIndex() == 0 ? link.isOpen() : network.canSend();
}
bool MainWindow::startNetwork(NetworkLink::Mode mode, const QString &local, quint16 portNumber,
                              const QString &remote, quint16 target) {
    tabs->setCurrentIndex(1);
    netMode->setCurrentIndex(int(mode));
    localAddress->setText(local);
    localPort->setValue(portNumber);
    remoteAddress->setText(remote);
    remotePort->setValue(target ? target : 8888);
    if (!network.open(mode, local, portNumber, remote, target)) {
        append("NET_ERROR", network.errorString());
        setReady(false, network.errorString());
        return false;
    }
    return true;
}
void MainWindow::receive(const QByteArray &data, const QString &via) {
    rx += data.size();
    updateCounts();
    const QString text = via == "serial" ? textDecoder->toUnicode(data) : QString::fromUtf8(data);
    append("RX/" + via.toUpper(),
           hexRx->isChecked() ? QString::fromLatin1(data.toHex(' ').toUpper()) : text);
    const QString old = processingRoute;
    processingRoute = via;
    if (via == "serial")
        decoder.feed(data);
    else if (via == "tcp")
        tcpDecoder.feed(data);
    else {
        udpDecoder.reset();
        udpDecoder.feed(data);
        udpDecoder.reset();
    }
    processingRoute = old;
}
bool MainWindow::transmit(const QByteArray &data, const QString &via) {
    const QString route = via.isEmpty() ? activeRoute() : via;
    if (!(route == "serial" ? link.send(data) : network.send(data, route))) {
        append("ERROR", route == "serial" ? link.errorString() : network.errorString());
        repeat.stop();
        periodic->setChecked(false);
        return false;
    }
    append("TX/" + route.toUpper(),
           data.startsWith("@") ? QString::fromUtf8(data) : QString::fromLatin1(data.toHex(' ')));
    return true;
}
void MainWindow::broadcast(const QByteArray &data) {
    if (link.isOpen())
        transmit(data, "serial");
    if (network.canSend("tcp"))
        transmit(data, "tcp");
    if (network.canSend("udp"))
        transmit(data, "udp");
}
void MainWindow::sendManual() {
    if (sendBox->toPlainText().trimmed().isEmpty()) {
        append("ERROR", QStringLiteral("发送内容为空"));
        periodic->setChecked(false);
        return;
    }
    QByteArray data;
    QString error;
    if (hexTx->isChecked()) {
        if (!decodeHex(sendBox->toPlainText(), data, error)) {
            append("ERROR", error);
            periodic->setChecked(false);
            return;
        }
    } else
        data = sendBox->toPlainText().toUtf8();
    if (newline->isChecked())
        data += '\n';
    if (transmit(data))
        append("SEND", hexTx->isChecked() ? QStringLiteral("HEX：") +
                                                QString::fromLatin1(data.toHex(' ').toUpper())
                                          : QString::fromUtf8(data));
}
void MainWindow::publishState() {
    Command c;
    c.id = "state";
    c.words = QStringList{"STATUS", "GET"};
    const auto response = hardware.execute(c).trimmed();
    applyMessage(response);
    const auto parts = response.split(' ');
    if (parts.size() >= 4 && parts[2] == "OK")
        broadcast("@EVT STATE " + parts.mid(3).join(' ') + "\n");
}
void MainWindow::command(const QString &words, const QString &via) {
    Command c;
    c.id = QString::number(++sequence);
    c.words = words.split(' ');
    if (board) {
        const auto result = hardware.execute(c);
        append("LOCAL", QString::fromLatin1(result));
        applyMessage(result.trimmed());
        if (result.contains(" OK ") && (words.startsWith("LED ") || words.startsWith("BEEP "))) {
            const QByteArray event = "@EVT TOUCH " + words.toLatin1() + "\n";
            applyMessage(event.trimmed());
            broadcast(event);
            publishState();
        }
        return;
    }
    if (transmit("@CMD " + c.id.toLatin1() + " " + words.toLatin1() + "\n", via)) {
        pending.insert(c.id, {clock.elapsed(), words});
        append("CMD", words);
    }
}
void MainWindow::applyValues(const QStringList &words) {
    for (int i = 0; i + 1 < words.size(); ++i) {
        if (words[i] == "LED") {
            bool ok = false;
            int n = words[i + 1].toInt(&ok);
            ledState->setText(!ok ? QStringLiteral("LED：不可用")
                              : n ? QStringLiteral("LED：亮")
                                  : QStringLiteral("LED：灭"));
        }
        if (words[i] == "BEEP") {
            if (words[i + 1] == "PULSE")
                beepState->setText(QStringLiteral("蜂鸣器：短鸣中"));
            else {
                bool ok = false;
                int n = words[i + 1].toInt(&ok);
                beepState->setText(!ok ? QStringLiteral("蜂鸣器：不可用")
                                   : n ? QStringLiteral("蜂鸣器：鸣叫中")
                                       : QStringLiteral("蜂鸣器：关闭"));
            }
        }
    }
}
void MainWindow::applyMessage(const QByteArray &line) {
    const auto words = QString::fromLatin1(line).split(' ', QString::SkipEmptyParts);
    if (words.size() < 2)
        return;
    if (words[0] == "@RSP" && words.size() >= 4) {
        const bool wasReady = deviceReady;
        if (!board)
            setReady(true);
        if (words[2] == "OK") {
            applyValues(words.mid(3));
            if (!board && !wasReady && words[3] == "PONG")
                command("STATUS GET", processingRoute);
        } else if (words[2] == "ERR") {
            append("DEVICE_ERROR", words.mid(3).join(' '));
            if (words[3] == "NO_DEVICE" || words[3] == "READBACK")
                command("STATUS GET", processingRoute);
        }
        return;
    }
    if (words[0] != "@EVT")
        return;
    if (words[1] == "READY" && !board) {
        setReady(true);
        command("STATUS GET", processingRoute);
    } else if (words[1] == "STATE")
        applyValues(words.mid(2));
    else if (words[1] == "BEEP")
        applyValues(words.mid(1));
    else if (words[1] == "KEY" && words.size() == 4) {
        bool ok = false;
        int code = words[2].toInt(&ok);
        if (!ok)
            return;
        const bool down = words[3] == "DOWN";
        if (!down && words[3] != "UP")
            return;
        if (down && !pressedKeys.value(code))
            ++keyCount;
        pressedKeys[code] = down;
        keyState->setText(QStringLiteral("按键 %1：%2 · %3 次")
                              .arg(code)
                              .arg(down ? QStringLiteral("按下") : QStringLiteral("松开"))
                              .arg(keyCount));
    } else if (words[1] == "TOUCH") {
        QString action = words.mid(2).join(' ');
        if (action == "LED SET 1")
            action = QStringLiteral("LED 开");
        else if (action == "LED SET 0")
            action = QStringLiteral("LED 关");
        else if (action.startsWith("BEEP PULSE"))
            action = QStringLiteral("蜂鸣器短鸣");
        else if (action == "BEEP SET 0")
            action = QStringLiteral("蜂鸣器关闭");
        touchState->setText(
            QStringLiteral("触摸：%1 · %2").arg(action, QTime::currentTime().toString("HH:mm:ss")));
    } else if (words[1] == "ERROR")
        append("DEVICE_ERROR", words.mid(2).join(' '));
}
void MainWindow::handleLine(const QByteArray &line) {
    if (board) {
        Command c;
        if (!Command::parse(line, c))
            return;
        if (c.words == QStringList{"SESSION", "CLOSE"}) {
            transmit("@RSP " + c.id.toLatin1() + " OK BYE\n", processingRoute);
            QTimer::singleShot(200, qApp, &QCoreApplication::quit);
        } else {
            const auto response = hardware.execute(c);
            applyMessage(response.trimmed());
            transmit(response, processingRoute);
        }
        return;
    }
    const auto words = line.split(' ');
    if (words.size() >= 3 && words[0] == "@RSP")
        pending.remove(QString::fromLatin1(words[1]));
    applyMessage(line);
    if (line.contains("command not found") || line.startsWith("root@"))
        setReady(false, QStringLiteral(
                            "开发板处于 Linux 终端，接收程序未运行；请通过 start-ttm.cmd 启动"));
}
