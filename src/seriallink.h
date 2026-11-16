#pragma once
#include <QObject>
#include <QStringList>
#include <QByteArray>
#include <QTimer>
#ifdef Q_OS_WIN
#include <QSerialPort>
#else
#include <termios.h>
#include <QSocketNotifier>
#endif
class SerialLink : public QObject {
    Q_OBJECT
  public:
    explicit SerialLink(QObject *parent = nullptr);
    ~SerialLink();
    static QStringList ports();
    bool open(const QString &name, int baud, int bits, const QString &parity, int stops);
    bool openConsole();
    void close();
    bool isOpen() const;
    bool send(const QByteArray &data);
    QString errorString() const {
        return lastError;
    }
  signals:
    void received(const QByteArray &data);
    void transmitted(qint64 count);
    void failed(const QString &error);
    void closed();

  private:
    QString lastError;
#ifdef Q_OS_WIN
    QSerialPort port;
#else
    int fd = -1, outputFd = -1, savedFlags = 0, savedOutputFlags = 0;
    bool ownFd = false, termSaved = false;
    struct termios savedTerm;
    QSocketNotifier *reader = nullptr;
    QTimer writer;
    QByteArray pending;
    bool configure(int baud, int bits, const QString &parity, int stops);
    void attach();
    void readAvailable();
    void flushOutput();
#endif
};
