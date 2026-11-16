#include "seriallink.h"
#include <QDir>
#ifdef Q_OS_WIN
#include <QSerialPortInfo>
SerialLink::SerialLink(QObject *parent) : QObject(parent) {
    connect(&port, &QSerialPort::readyRead, this, [this] { emit received(port.readAll()); });
    connect(&port, &QSerialPort::bytesWritten, this, &SerialLink::transmitted);
    connect(&port, &QSerialPort::errorOccurred, this, [this](QSerialPort::SerialPortError e) {
        if (e == QSerialPort::ResourceError || e == QSerialPort::ReadError ||
            e == QSerialPort::WriteError) {
            lastError = port.errorString();
            emit failed(lastError);
            close();
        }
    });
}
SerialLink::~SerialLink() {
    close();
}
QStringList SerialLink::ports() {
    QStringList r;
    for (const auto &p : QSerialPortInfo::availablePorts())
        r << p.portName();
    return r;
}
bool SerialLink::open(const QString &name, int baud, int bits, const QString &parity, int stops) {
    close();
    port.setPortName(name);
    bool ok = port.setBaudRate(baud) &&
              port.setDataBits(static_cast<QSerialPort::DataBits>(bits)) &&
              port.setParity(parity == "E"   ? QSerialPort::EvenParity
                             : parity == "O" ? QSerialPort::OddParity
                                             : QSerialPort::NoParity) &&
              port.setStopBits(stops == 2 ? QSerialPort::TwoStop : QSerialPort::OneStop) &&
              port.setFlowControl(QSerialPort::NoFlowControl);
    if (!ok || !port.open(QIODevice::ReadWrite)) {
        lastError = port.errorString();
        return false;
    }
    return true;
}
bool SerialLink::openConsole() {
    lastError = QStringLiteral("Windows 不支持板端控制台模式");
    return false;
}
void SerialLink::close() {
    if (port.isOpen()) {
        port.close();
        emit closed();
    }
}
bool SerialLink::isOpen() const {
    return port.isOpen();
}
bool SerialLink::send(const QByteArray &data) {
    if (!isOpen()) {
        lastError = QStringLiteral("串口未打开");
        return false;
    }
    if (port.bytesToWrite() + data.size() > 1024 * 1024) {
        lastError = QStringLiteral("发送队列已满");
        return false;
    }
    if (port.write(data) != data.size()) {
        lastError = port.errorString();
        return false;
    }
    return true;
}
#else
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <cstring>
SerialLink::SerialLink(QObject *parent) : QObject(parent) {
    writer.setInterval(5);
    connect(&writer, &QTimer::timeout, this, &SerialLink::flushOutput);
}
SerialLink::~SerialLink() {
    close();
}
QStringList SerialLink::ports() {
    QStringList r;
    const auto names = QDir("/dev").entryList({"ttyUSB*", "ttyACM*", "ttymxc*", "ttyS*"},
                                              QDir::System | QDir::Files);
    for (const auto &n : names) {
        r << "/dev/" + n;
    }
    return r;
}
bool SerialLink::configure(int baud, int bits, const QString &parity, int stops) {
    if (tcgetattr(fd, &savedTerm) != 0) {
        lastError = QString::fromLocal8Bit(strerror(errno));
        return false;
    }
    termSaved = true;
    auto cfg = savedTerm;
    cfmakeraw(&cfg);
    speed_t speed = B115200;
    switch (baud) {
    case 1200:
        speed = B1200;
        break;
    case 2400:
        speed = B2400;
        break;
    case 4800:
        speed = B4800;
        break;
    case 9600:
        speed = B9600;
        break;
    case 19200:
        speed = B19200;
        break;
    case 38400:
        speed = B38400;
        break;
    case 57600:
        speed = B57600;
        break;
    case 115200:
        break;
    default:
        lastError = "Unsupported baud";
        return false;
    }
    cfsetispeed(&cfg, speed);
    cfsetospeed(&cfg, speed);
    cfg.c_cflag &= ~(CSIZE | PARENB | PARODD | CSTOPB | CRTSCTS);
    cfg.c_cflag |= CLOCAL | CREAD | (bits == 7 ? CS7 : CS8);
    if (parity != "N") {
        cfg.c_cflag |= PARENB;
        if (parity == "O")
            cfg.c_cflag |= PARODD;
    }
    if (stops == 2)
        cfg.c_cflag |= CSTOPB;
    cfg.c_cc[VMIN] = 1;
    cfg.c_cc[VTIME] = 0;
    if (tcsetattr(fd, TCSANOW, &cfg) != 0) {
        lastError = QString::fromLocal8Bit(strerror(errno));
        return false;
    }
    return true;
}
bool SerialLink::open(const QString &name, int baud, int bits, const QString &parity, int stops) {
    close();
    fd = ::open(name.toLocal8Bit().constData(), O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        lastError = QString::fromLocal8Bit(strerror(errno));
        return false;
    }
    ownFd = true;
    outputFd = fd;
    savedFlags = fcntl(fd, F_GETFL);
    savedOutputFlags = savedFlags;
    if (!configure(baud, bits, parity, stops)) {
        close();
        return false;
    }
    attach();
    return true;
}
bool SerialLink::openConsole() {
    close();
    if (!isatty(STDIN_FILENO)) {
        lastError = "stdin must be a terminal";
        return false;
    }
    fd = STDIN_FILENO;
    outputFd = STDOUT_FILENO;
    ownFd = false;
    savedFlags = fcntl(fd, F_GETFL);
    savedOutputFlags = fcntl(outputFd, F_GETFL);
    if (!configure(115200, 8, "N", 1)) {
        close();
        return false;
    }
    fcntl(fd, F_SETFL, savedFlags | O_NONBLOCK);
    fcntl(outputFd, F_SETFL, savedOutputFlags | O_NONBLOCK);
    attach();
    return true;
}
void SerialLink::attach() {
    reader = new QSocketNotifier(fd, QSocketNotifier::Read, this);
    connect(reader, &QSocketNotifier::activated, this, [this](int) { readAvailable(); });
}
void SerialLink::close() {
    writer.stop();
    pending.clear();
    delete reader;
    reader = nullptr;
    if (fd >= 0) {
        if (termSaved)
            tcsetattr(fd, TCSANOW, &savedTerm);
        if (ownFd)
            ::close(fd);
        else {
            fcntl(fd, F_SETFL, savedFlags);
            fcntl(outputFd, F_SETFL, savedOutputFlags);
        }
        fd = -1;
        outputFd = -1;
        termSaved = false;
        emit closed();
    }
}
bool SerialLink::isOpen() const {
    return fd >= 0;
}
bool SerialLink::send(const QByteArray &data) {
    if (fd < 0) {
        lastError = QStringLiteral("串口未打开");
        return false;
    }
    if (pending.size() + data.size() > 1024 * 1024) {
        lastError = QStringLiteral("发送队列已满");
        return false;
    }
    pending += data;
    writer.start();
    return true;
}
void SerialLink::flushOutput() {
    if (pending.isEmpty()) {
        writer.stop();
        return;
    }
    const auto n = ::write(outputFd, pending.constData(), static_cast<size_t>(pending.size()));
    if (n > 0) {
        pending.remove(0, static_cast<int>(n));
        emit transmitted(n);
    } else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
        lastError = QString::fromLocal8Bit(strerror(errno));
        emit failed(lastError);
        close();
    }
}
void SerialLink::readAvailable() {
    char b[4096];
    for (int i = 0; i < 16; ++i) {
        const auto n = ::read(fd, b, sizeof b);
        if (n > 0) {
            emit received(QByteArray(b, static_cast<int>(n)));
            if (fd < 0)
                return;
        } else if (n == 0) {
            close();
            return;
        } else {
            if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                lastError = QString::fromLocal8Bit(strerror(errno));
                emit failed(lastError);
                close();
            }
            return;
        }
    }
}
#endif
