#pragma once
#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QUdpSocket>
#include <QTimer>
class NetworkLink : public QObject {
    Q_OBJECT
  public:
    enum Mode { TcpClient = 0, TcpServer = 1, Udp = 2, Dual = 3 };
    explicit NetworkLink(QObject *parent = nullptr);
    ~NetworkLink();
    bool open(Mode mode, const QString &local, quint16 port, const QString &remote,
              quint16 remotePort);
    void close();
    bool isOpen() const {
        return active;
    }
    bool canSend(const QString &kind = QString()) const;
    bool send(const QByteArray &data, const QString &kind = QString());
    QString kind() const {
        return mode == Udp ? "udp" : "tcp";
    }
    QString description() const;
    QString errorString() const {
        return error;
    }
    quint16 localPort() const {
        return mode == Udp ? udp.localPort() : server.serverPort();
    }
  signals:
    void received(const QByteArray &data, const QString &kind);
    void transmitted(qint64 bytes);
    void changed();
    void reset(const QString &kind);
    void failed(const QString &error);

  private:
    Mode mode = TcpClient;
    bool active = false;
    QString error;
    QTcpServer server;
    QTcpSocket *peer = nullptr;
    QUdpSocket udp;
    QHostAddress destination;
    quint16 destinationPort = 0;
    QTimer timeout;
    void attach(QTcpSocket *socket);
};
