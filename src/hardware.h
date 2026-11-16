#pragma once
#include <QObject>
#include <QMap>
#include <QTimer>
#include "protocol.h"
class QSocketNotifier;
class Hardware : public QObject {
    Q_OBJECT
  public:
    explicit Hardware(bool enabled, const QString &root = "/sys/class/leds",
                      QObject *parent = nullptr);
    ~Hardware();
    QByteArray execute(const Command &cmd);
    bool watchKey(const QString &path);
    void stop();
  signals:
    void deviceEvent(const QByteArray &line);

  private:
    bool enabled;
    QString root;
    struct Saved {
        QByteArray trigger, brightness;
    };
    QMap<QString, Saved> saved;
    QTimer pulse;
    int keyFd = -1;
    QSocketNotifier *keyNotifier = nullptr;
    QByteArray keyBytes;
    QByteArray read(const QString &device, const QString &file) const;
    bool set(const QString &device, bool value, QString &error);
};
