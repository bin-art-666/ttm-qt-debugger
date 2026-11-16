#pragma once
#include <QMainWindow>
#include <QElapsedTimer>
#include <QMap>
#include <QFile>
#include <QTextCodec>
#include <memory>
#include "seriallink.h"
#include "protocol.h"
#include "hardware.h"
#include "networklink.h"
class QTabWidget;
class QLineEdit;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QPushButton;
class QPlainTextEdit;
class QLabel;
class MainWindow : public QMainWindow {
    Q_OBJECT
  public:
    MainWindow(bool board, bool console, const QString &keyPath);
    ~MainWindow() override;
    bool startConsole();
    bool connectPort(const QString &name);
    bool startNetwork(NetworkLink::Mode mode, const QString &local, quint16 port,
                      const QString &remote, quint16 remotePort);
    bool saveLog(const QString &path, QString *error = nullptr) const;
    bool setSessionLog(const QString &path);
  private slots:
    void handleLine(const QByteArray &line);

  private:
    bool board, consoleMode, deviceReady = false;
    SerialLink link;
    NetworkLink network;
    LineDecoder tcpDecoder, udpDecoder;
    QTabWidget *tabs;
    QComboBox *netMode;
    QLineEdit *localAddress, *remoteAddress;
    QSpinBox *localPort, *remotePort;
    QPushButton *netOpen;
    QString processingRoute = "serial";
    Hardware hardware;
    LineDecoder decoder;
    std::unique_ptr<QTextDecoder> textDecoder;
    QComboBox *port, *baud, *bits, *parity, *stops;
    QPlainTextEdit *log, *sendBox;
    QCheckBox *hexTx, *hexRx, *newline, *periodic, *autoScroll, *timestamps;
    QSpinBox *interval;
    QPushButton *openButton, *sendButton;
    QList<QPushButton *> hardwareButtons;
    QLabel *state, *counts, *ledState, *beepState, *keyState, *touchState;
    QTimer repeat, expiry;
    QElapsedTimer clock;
    struct Pending {
        qint64 time;
        QString words;
    };
    QMap<QString, Pending> pending;
    QMap<int, bool> pressedKeys;
    QFile sessionLog;
    quint64 tx = 0, rx = 0, sequence = 0, keyCount = 0;
    void append(const QString &kind, const QString &text);
    bool transmit(const QByteArray &bytes, const QString &via = QString());
    void broadcast(const QByteArray &bytes);
    bool transportOpen() const;
    QString activeRoute() const;
    void receive(const QByteArray &bytes, const QString &via);
    void sendManual();
    void command(const QString &words, const QString &via = QString());
    void applyMessage(const QByteArray &line);
    void applyValues(const QStringList &words);
    void setReady(bool ready, const QString &reason = QString());
    void updateCounts();
    void resetDeviceState();
    void publishState();
};
