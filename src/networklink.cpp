#include "networklink.h"
#include <QNetworkProxy>
NetworkLink::NetworkLink(QObject *parent) : QObject(parent) {
    server.setProxy(QNetworkProxy::NoProxy);
    udp.setProxy(QNetworkProxy::NoProxy);
    timeout.setSingleShot(true);
    timeout.setInterval(5000);
    connect(&timeout, &QTimer::timeout, this, [this] {
        close();
        error = QStringLiteral("TCP 连接超时");
        emit failed(error);
    });
    connect(&server, &QTcpServer::newConnection, this, [this] {
        while (server.hasPendingConnections()) {
            auto incoming = server.nextPendingConnection();
            if (peer) {
                incoming->abort();
                incoming->deleteLater();
                continue;
            }
            attach(incoming);
            emit changed();
        }
    });
    connect(&udp, &QUdpSocket::readyRead, this, [this] {
        while (udp.hasPendingDatagrams()) {
            QByteArray data;
            data.resize(int(udp.pendingDatagramSize()));
            QHostAddress sender;
            quint16 port = 0;
            auto n = udp.readDatagram(data.data(), data.size(), &sender, &port);
            if (n < 0) {
                error = udp.errorString();
                emit failed(error);
                return;
            }
            data.resize(int(n));
            if (mode == Dual) {
                const bool first = destinationPort == 0;
                destination = sender;
                destinationPort = port;
                if (first)
                    emit changed();
            }
            emit received(data, "udp");
        }
    });
}
NetworkLink::~NetworkLink() {
    close();
}
void NetworkLink::attach(QTcpSocket *socket) {
    socket->setProxy(QNetworkProxy::NoProxy);
    peer = socket;
    socket->setParent(this);
    connect(socket, &QTcpSocket::connected, this, [this] {
        timeout.stop();
        emit changed();
    });
    connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
        if (peer == socket)
            emit received(socket->readAll(), "tcp");
    });
    connect(socket, &QTcpSocket::bytesWritten, this, &NetworkLink::transmitted);
    connect(socket, &QTcpSocket::disconnected, this, [this, socket] {
        if (peer != socket)
            return;
        peer = nullptr;
        socket->deleteLater();
        timeout.stop();
        if (mode == TcpClient)
            active = false;
        emit reset("tcp");
        emit changed();
    });
    connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error), this,
            [this, socket](QAbstractSocket::SocketError e) {
                if (peer != socket) return;
                if (e == QAbstractSocket::RemoteHostClosedError)
                    return;
                error = socket->errorString();
                if (mode == TcpClient)
                    close();
                emit failed(error);
            });
}
bool NetworkLink::open(Mode requested, const QString &local, quint16 port, const QString &remote,
                       quint16 remotePort) {
    close();
    mode = requested;
    QHostAddress bind;
    if (!bind.setAddress(local)) {
        error = QStringLiteral("本地地址必须是有效 IP");
        return false;
    }
    if ((mode == TcpClient || mode == Udp) &&
        (!destination.setAddress(remote) || remotePort == 0)) {
        error = QStringLiteral("目标 IP 或端口无效");
        return false;
    }
    destinationPort = (mode == TcpClient || mode == Udp) ? remotePort : 0;
    if (mode == TcpServer || mode == Dual) {
        if (!server.listen(bind, port)) {
            error = server.errorString();
            return false;
        }
    }
    if (mode == Udp || mode == Dual) {
        if (!udp.bind(bind, mode == Dual ? server.serverPort() : port)) {
            error = udp.errorString();
            server.close();
            return false;
        }
    }
    active = true;
    if (mode == TcpClient) {
        attach(new QTcpSocket);
        auto socket = peer;
        if (!socket->bind(bind, port)) {
            error = socket->errorString();
            close();
            return false;
        }
        timeout.start();
        socket->connectToHost(destination, remotePort);
    }
    emit changed();
    return true;
}
void NetworkLink::close() {
    timeout.stop();
    active = false;
    server.close();
    udp.close();
    destinationPort = 0;
    if (peer) {
        disconnect(peer, nullptr, this, nullptr);
        peer->abort();
        peer->deleteLater();
        peer = nullptr;
    }
    emit reset("tcp");
    emit reset("udp");
    emit changed();
}
bool NetworkLink::canSend(const QString &requested) const {
    const auto k = requested.isEmpty() ? kind() : requested;
    return active && (k == "udp" ? udp.state() == QAbstractSocket::BoundState && destinationPort > 0
                                 : peer && peer->state() == QAbstractSocket::ConnectedState);
}
bool NetworkLink::send(const QByteArray &data, const QString &requested) {
    const auto k = requested.isEmpty() ? kind() : requested;
    if (!canSend(k)) {
        error = QStringLiteral("尚无可用对端");
        return false;
    }
    if (k == "udp") {
        if (data.size() > 65507) {
            error = QStringLiteral("UDP 数据不能超过65507字节");
            return false;
        }
        if (udp.writeDatagram(data, destination, destinationPort) != data.size()) {
            error = udp.errorString();
            return false;
        }
        emit transmitted(data.size());
        return true;
    }
    if (peer->bytesToWrite() + data.size() > 1024 * 1024) {
        error = QStringLiteral("TCP 发送队列已满");
        return false;
    }
    if (peer->write(data) != data.size()) {
        error = peer->errorString();
        return false;
    }
    return true;
}
QString NetworkLink::description() const {
    if (!active)
        return QStringLiteral("网络未打开");
    if (mode == Udp)
        return QStringLiteral("UDP %1:%2 → %3:%4")
            .arg(udp.localAddress().toString())
            .arg(udp.localPort())
            .arg(destination.toString())
            .arg(destinationPort);
    if (peer && peer->state() == QAbstractSocket::ConnectedState)
        return QStringLiteral("TCP 已连接 %1:%2")
            .arg(peer->peerAddress().toString())
            .arg(peer->peerPort());
    if (mode == TcpClient)
        return QStringLiteral("TCP 正在连接…");
    return QStringLiteral("%1 监听 %2:%3 · 等待客户端")
        .arg(mode == Dual ? "TCP/UDP" : "TCP")
        .arg(server.serverAddress().toString())
        .arg(server.serverPort());
}
