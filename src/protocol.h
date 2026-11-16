#pragma once
#include <QObject>
#include <QByteArray>
#include <QStringList>

// Streams can split or combine commands. Drop an oversized line through its newline.
class LineDecoder : public QObject {
    Q_OBJECT
  public:
    explicit LineDecoder(QObject *parent = nullptr) : QObject(parent) {}
    void feed(const QByteArray &data);
    void reset() {
        buffer.clear();
        dropping = false;
    }
  signals:
    void lineReady(const QByteArray &line);
    void malformed(const QString &message);

  private:
    QByteArray buffer;
    bool dropping = false;
};
struct Command {
    QString id;
    QStringList words;
    static bool parse(const QByteArray &line, Command &out);
};
bool decodeHex(const QString &text, QByteArray &out, QString &error);
