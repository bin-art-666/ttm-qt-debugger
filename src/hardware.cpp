#include "hardware.h"
#include <QFile>
#include <QSocketNotifier>
#include <QRegularExpression>
#ifdef Q_OS_LINUX
#include <linux/input.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#endif
Hardware::Hardware(bool active, const QString &path, QObject *parent)
    : QObject(parent), enabled(active), root(path) {
    pulse.setSingleShot(true);
    connect(&pulse, &QTimer::timeout, this, [this] {
        QString error;
        if (set("beep", false, error))
            emit deviceEvent("@EVT BEEP 0\n");
        else
            emit deviceEvent("@EVT ERROR BEEP_OFF\n");
    });
}
Hardware::~Hardware() {
    stop();
}
QByteArray Hardware::read(const QString &device, const QString &file) const {
    QFile f(root + "/" + device + "/" + file);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.readAll().trimmed();
}
bool Hardware::set(const QString &device, bool value, QString &error) {
    if (!enabled) {
        error = "NOT_BOARD";
        return false;
    }
    const QString base = root + "/" + device + "/";
    if (read(device, "brightness").isEmpty()) {
        error = "NO_DEVICE";
        return false;
    }
    if (!saved.contains(device)) {
        const auto t = read(device, "trigger");
        const auto m = QRegularExpression("\\[([^]]+)\\]").match(QString::fromLatin1(t));
        Saved s;
        s.brightness = read(device, "brightness");
        if (m.hasMatch())
            s.trigger = m.captured(1).toLatin1();
        saved.insert(device, s);
    }
    if (QFile::exists(base + "trigger")) {
        QFile t(base + "trigger");
        if (!t.open(QIODevice::WriteOnly) || t.write("none") != 4) {
            error = "TRIGGER_WRITE";
            return false;
        }
    }
    const auto bytes = value ? QByteArray("1") : QByteArray("0");
    QFile f(base + "brightness");
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size()) {
        error = "DEVICE_WRITE";
        return false;
    }
    f.close();
    if (read(device, "brightness") != bytes) {
        error = "READBACK";
        return false;
    }
    return true;
}
QByteArray Hardware::execute(const Command &c) {
    const QByteArray prefix = "@RSP " + c.id.toLatin1() + " ";
    const auto w = c.words;
    if (w == QStringList{"PING"})
        return prefix + "OK PONG\n";
    if (!enabled)
        return prefix + "ERR NOT_BOARD\n";
    if (w == QStringList{"STATUS", "GET"}) {
        auto led = read("sys-led", "brightness"), beep = read("beep", "brightness");
        return prefix + "OK LED " + (led.isEmpty() ? QByteArray("NA") : led) + " BEEP " +
               (beep.isEmpty() ? QByteArray("NA") : beep) + "\n";
    }
    if (w.size() == 3 && (w[0] == "LED" || w[0] == "BEEP") && w[1] == "SET" &&
        (w[2] == "0" || w[2] == "1")) {
        QString err;
        if (w[0] == "BEEP")
            pulse.stop();
        if (!set(w[0] == "LED" ? "sys-led" : "beep", w[2] == "1", err))
            return prefix + "ERR " + err.toLatin1() + "\n";
        return prefix + "OK " + w[0].toLatin1() + " " + w[2].toLatin1() + "\n";
    }
    if (w.size() == 3 && w[0] == "BEEP" && w[1] == "PULSE") {
        bool ok = false;
        int ms = w[2].toInt(&ok);
        if (!ok || ms < 20 || ms > 3000)
            return prefix + "ERR RANGE\n";
        QString err;
        if (!set("beep", true, err))
            return prefix + "ERR " + err.toLatin1() + "\n";
        pulse.start(ms);
        return prefix + "OK BEEP PULSE " + QByteArray::number(ms) + "\n";
    }
    return prefix + "ERR BAD_COMMAND\n";
}
bool Hardware::watchKey(const QString &path) {
#ifdef Q_OS_LINUX
    if (!enabled || keyFd >= 0)
        return false;
    keyFd = ::open(path.toLocal8Bit().constData(), O_RDONLY | O_NONBLOCK);
    if (keyFd < 0)
        return false;
    keyNotifier = new QSocketNotifier(keyFd, QSocketNotifier::Read, this);
    connect(keyNotifier, &QSocketNotifier::activated, this, [this](int) {
        char bytes[sizeof(input_event) * 16];
        const auto n = ::read(keyFd, bytes, sizeof bytes);
        if (n == 0) {
            keyNotifier->setEnabled(false);
            return;
        }
        if (n < 0)
            return;
        keyBytes.append(bytes, static_cast<int>(n));
        while (keyBytes.size() >= int(sizeof(input_event))) {
            input_event e;
            memcpy(&e, keyBytes.constData(), sizeof e);
            keyBytes.remove(0, sizeof e);
            if (e.type == EV_KEY && (e.value == 0 || e.value == 1))
                emit deviceEvent("@EVT KEY " + QByteArray::number(e.code) +
                                 (e.value ? " DOWN\n" : " UP\n"));
        }
    });
    return true;
#else
    Q_UNUSED(path);
    return false;
#endif
}
void Hardware::stop() {
    pulse.stop();
    delete keyNotifier;
    keyNotifier = nullptr;
#ifdef Q_OS_LINUX
    if (keyFd >= 0)
        ::close(keyFd);
#endif
    keyFd = -1;
    for (auto it = saved.constBegin(); it != saved.constEnd(); ++it) {
        const QString base = root + "/" + it.key() + "/";
        QFile b(base + "brightness");
        if (b.open(QIODevice::WriteOnly))
            b.write(it.value().brightness);
        b.close();
        if (!it.value().trigger.isEmpty()) {
            QFile t(base + "trigger");
            if (t.open(QIODevice::WriteOnly))
                t.write(it.value().trigger);
        }
    }
    saved.clear();
}
