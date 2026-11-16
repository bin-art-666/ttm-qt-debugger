#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QTimer>
#include <cstdio>
#include <csignal>
namespace {
volatile std::sig_atomic_t stopRequested = 0;
void requestStop(int) {
    stopRequested = 1;
}
} // namespace
#include "mainwindow.h"
int main(int argc, char **argv) {
    bool headless = false, board = false, console = false;
    QString snapshot, logFile, netHost;
    int listenPort = 0;
    quint16 netPort = 8888;
    NetworkLink::Mode netMode = NetworkLink::TcpClient;
    int exitAfter = 0;
    QString serialPath, keyPath = "/dev/input/event2";
    for (int i = 1; i < argc; ++i) {
        const QString a = QString::fromLocal8Bit(argv[i]);
        if (a == "--headless")
            headless = true;
        else if (a == "--board")
            board = true;
        else if (a == "--stdio")
            console = true;
        else if (a == "--serial" && i + 1 < argc)
            serialPath = QString::fromLocal8Bit(argv[++i]);
        else if (a == "--key" && i + 1 < argc)
            keyPath = QString::fromLocal8Bit(argv[++i]);
        else if (a == "--snapshot" && i + 1 < argc)
            snapshot = QString::fromLocal8Bit(argv[++i]);
        else if (a == "--log-file" && i + 1 < argc)
            logFile = QString::fromLocal8Bit(argv[++i]);
        else if (a == "--exit-after" && i + 1 < argc)
            exitAfter = QString::fromLocal8Bit(argv[++i]).toInt();
        else if (a == "--listen" && i + 1 < argc) {
            listenPort = QString::fromLocal8Bit(argv[++i]).toInt();
            if (listenPort < 1 || listenPort > 65535)
                return 2;
        } else if (a == "--tcp" && i + 1 < argc) {
            netHost = QString::fromLocal8Bit(argv[++i]);
            netMode = NetworkLink::TcpClient;
        } else if (a == "--udp" && i + 1 < argc) {
            netHost = QString::fromLocal8Bit(argv[++i]);
            netMode = NetworkLink::Udp;
        } else if (a == "--net-port" && i + 1 < argc) {
            bool ok = false;
            netPort = QString::fromLocal8Bit(argv[++i]).toUShort(&ok);
            if (!ok || netPort == 0)
                return 2;
        } else if (a == "--help") {
            puts("TTM [--board] [--stdio] [--headless] [--serial DEVICE] [--key "
                 "INPUT_DEVICE]\n--stdio takes over the current Linux console; @CMD id SESSION "
                 "CLOSE restores it.\n--headless requires --board and --stdio or --serial.");
            return 0;
        } else {
            fprintf(stderr, "Unknown or incomplete argument: %s\n", argv[i]);
            return 2;
        }
    }
    std::signal(SIGINT, requestStop);
    std::signal(SIGTERM, requestStop);
    if (headless) {
        QCoreApplication app(argc, argv);
        if (!board || (!console && serialPath.isEmpty() && !listenPort && netHost.isEmpty())) {
            fprintf(stderr, "headless requires --board and --stdio or --serial\n");
            return 2;
        }
        SerialLink link;
        NetworkLink net;
        LineDecoder tcp, udp;
        LineDecoder decoder;
        Hardware hardware(true);
        QTimer signalTimer;
        signalTimer.setInterval(50);
        QObject::connect(&signalTimer, &QTimer::timeout, &app, [&] {
            if (stopRequested)
                app.quit();
        });
        signalTimer.start();
        QObject::connect(&link, &SerialLink::received, &decoder, &LineDecoder::feed);
        QObject::connect(&link, &SerialLink::failed, &app, [&](const QString &s) {
            fprintf(stderr, "%s\n", s.toLocal8Bit().constData());
            app.exit(3);
        });
        QObject::connect(&link, &SerialLink::closed, &app, [&] {
            if (!net.isOpen())
                app.quit();
        });
        QObject::connect(&decoder, &LineDecoder::lineReady, &app, [&](const QByteArray &line) {
            Command c;
            if (!Command::parse(line, c))
                return;
            if (c.words == QStringList{"SESSION", "CLOSE"}) {
                link.send("@RSP " + c.id.toLatin1() + " OK BYE\n");
                QTimer::singleShot(200, &app, &QCoreApplication::quit);
            } else
                link.send(hardware.execute(c));
        });
        QObject::connect(&hardware, &Hardware::deviceEvent, &link, [&](const QByteArray &b) {
            if (link.isOpen())
                link.send(b);
            if (net.canSend("tcp"))
                net.send(b, "tcp");
            if (net.canSend("udp"))
                net.send(b, "udp");
        });
        QString via = "tcp";
        auto reply = [&](const QByteArray &line) {
            Command c;
            if (!Command::parse(line, c))
                return;
            if (c.words == QStringList{"SESSION", "CLOSE"}) {
                net.send("@RSP " + c.id.toLatin1() + " OK BYE\n", via);
                QTimer::singleShot(200, &app, &QCoreApplication::quit);
            } else
                net.send(hardware.execute(c), via);
        };
        QObject::connect(&tcp, &LineDecoder::lineReady, &app, reply);
        QObject::connect(&udp, &LineDecoder::lineReady, &app, reply);
        QObject::connect(&net, &NetworkLink::received, &app,
                         [&](const QByteArray &data, const QString &kind) {
                             via = kind;
                             if (kind == "tcp")
                                 tcp.feed(data);
                             else {
                                 udp.reset();
                                 udp.feed(data);
                                 udp.reset();
                             }
                         });
        QObject::connect(&net, &NetworkLink::reset, &app, [&](const QString &kind) {
            if (kind == "tcp")
                tcp.reset();
            else
                udp.reset();
        });
        hardware.watchKey(keyPath);
        const bool ok = console                ? link.openConsole()
                        : serialPath.isEmpty() ? true
                                               : link.open(serialPath, 115200, 8, "N", 1);
        if (!ok) {
            fprintf(stderr, "%s\n", link.errorString().toLocal8Bit().constData());
            return 3;
        }
        if (listenPort && !net.open(NetworkLink::Dual, "0.0.0.0", quint16(listenPort), "", 0)) {
            fprintf(stderr, "%s\n", net.errorString().toLocal8Bit().constData());
            return 3;
        }
        if (!netHost.isEmpty() && !net.open(netMode, "0.0.0.0", 0, netHost, netPort)) {
            fprintf(stderr, "%s\n", net.errorString().toLocal8Bit().constData());
            return 3;
        }
        if (link.isOpen())
            link.send("@EVT READY TTM_SERIAL_V1\n");
        const int rc = app.exec();
        hardware.stop();
        link.close();
        return rc;
    }
    QApplication app(argc, argv);
    QFont font = app.font();
    font.setPointSize(board ? 10 : 11);
#ifdef Q_OS_WIN
    font.setFamily(QStringLiteral("Microsoft YaHei UI"));
#endif
    app.setFont(font);
    MainWindow window(board, console, keyPath);
    if (!logFile.isEmpty() && !window.setSessionLog(logFile))
        fprintf(stderr, "Session log open failed\n");
    if (board)
        window.showFullScreen();
    else
        window.show();
    QTimer signalTimer;
    signalTimer.setInterval(50);
    QObject::connect(&signalTimer, &QTimer::timeout, &app, [&] {
        if (stopRequested)
            app.quit();
    });
    signalTimer.start();
    QTimer snapshots;
    if (!snapshot.isEmpty()) {
        auto capture = [&] { window.grab().save(snapshot); };
        QTimer::singleShot(400, &window, capture);
        snapshots.setInterval(2000);
        QObject::connect(&snapshots, &QTimer::timeout, &window, capture);
        snapshots.start();
        QObject::connect(&app, &QCoreApplication::aboutToQuit, &window, capture);
    }
    if (!board && !serialPath.isEmpty())
        QTimer::singleShot(0, &window, [&] { window.connectPort(serialPath); });
    if (exitAfter > 0)
        QTimer::singleShot(exitAfter, &app, &QCoreApplication::quit);
    if (console && !window.startConsole())
        return 3;
    if (listenPort &&
        !window.startNetwork(NetworkLink::Dual, "0.0.0.0", quint16(listenPort), "", 0))
        return 3;
    if (!netHost.isEmpty())
        QTimer::singleShot(0, &window,
                           [&] { window.startNetwork(netMode, "0.0.0.0", 0, netHost, netPort); });
    return app.exec();
}
